// The jump at the start of the game's one dress routine (0x2778520: rcx the ped, rdx the outfit it asks for). A small
// stub calls us first; we may give it another outfit. From Modmee's dressgate.inc. Included inside soulswapper.cpp.
constexpr size_t PATCH_LEN = 19, PATCH_MAX = 24;  // 8 pushes + sub rsp,108h: whole instructions, nothing position-dependent
constexpr uint64_t HOOK_MAGIC = 0x314B4F4F48534D4CULL;  // "LMSHOOK1"
constexpr const char* HOOK_ENV = "SOULSWAPPER_HOOK";
// (skin.hpp puts the same jump at two more routines: a Hook, its site, and the name it is found by after a reload)

struct HookRegs {
    uint64_t r9, r8, rdx, rcx;
};
struct Hook {
    uint64_t magic;
    uint64_t target;
    void* volatile cb;   // void (*)(HookRegs*), or null
    volatile LONG busy;  // threads inside the callback
    uint32_t installed;
    uint8_t saved[24];
    uint64_t tramp;
    RUNTIME_FUNCTION rf;
    uint8_t unwind[16];
    uint8_t stub[0x60];
    uint8_t tramp_code[0x40];
};
Hook* g_hook = nullptr;
void emit(uint8_t*& p, std::initializer_list<uint8_t> b)
{
    for (uint8_t x : b)
        *p++ = x;
}
void rel32(uint8_t*& p, const volatile void* target)
{
    const int32_t rel = static_cast<int32_t>(reinterpret_cast<intptr_t>(const_cast<void*>(target)) - reinterpret_cast<intptr_t>(p + 4));
    memcpy(p, &rel, 4);
    p += 4;
}
void hook_build(Hook* h, uintptr_t target, size_t length = PATCH_LEN)
{
    memset(h, 0, sizeof *h);
    h->magic = HOOK_MAGIC;
    h->target = target;
    memcpy(h->saved, reinterpret_cast<const void*>(target), length);
    uint8_t* t = h->tramp_code;
    memcpy(t, h->saved, length);
    t += length;
    emit(t, {0xFF, 0x25, 0, 0, 0, 0});
    const uint64_t back = target + length;
    memcpy(t, &back, 8);
    h->tramp = reinterpret_cast<uint64_t>(h->tramp_code);
    uint8_t* p = h->stub;
    emit(p, {0x51, 0x52, 0x41, 0x50, 0x41, 0x51, 0x48, 0x83, 0xEC, 0x28});  // push rcx; push rdx; push r8; push r9; sub rsp,28h
    emit(p, {0xF0, 0xFF, 0x05});                                          // lock inc [busy]
    rel32(p, &h->busy);
    emit(p, {0x48, 0x8B, 0x05});  // mov rax,[cb]
    rel32(p, &h->cb);
    emit(p, {0x48, 0x85, 0xC0, 0x74, 0x07, 0x48, 0x8D, 0x4C, 0x24, 0x28, 0xFF, 0xD0});  // test rax,rax; jz +7; lea rcx,[rsp+28h]; call rax
    emit(p, {0xF0, 0xFF, 0x0D});                                                      // lock dec [busy]
    rel32(p, &h->busy);
    emit(p, {0x48, 0x83, 0xC4, 0x28, 0x41, 0x59, 0x41, 0x58, 0x5A, 0x59});  // add rsp,28h; pop r9; pop r8; pop rdx; pop rcx
    emit(p, {0xFF, 0x25});                                                  // jmp [tramp]
    rel32(p, &h->tramp);
    // unwind data for the stub's frame: push rcx, rdx, r8, r9, then 28h
    const uint8_t uw[16] = {0x01, 10, 5, 0x00, 10, 0x42, 6, 0x90, 4, 0x80, 2, 0x20, 1, 0x10, 0, 0};
    memcpy(h->unwind, uw, sizeof uw);
    const auto base = reinterpret_cast<uintptr_t>(h);
    h->rf.BeginAddress = static_cast<DWORD>(reinterpret_cast<uintptr_t>(h->stub) - base);
    h->rf.EndAddress = static_cast<DWORD>(reinterpret_cast<uintptr_t>(p) - base);
    h->rf.UnwindData = static_cast<DWORD>(reinterpret_cast<uintptr_t>(h->unwind) - base);
}
// Writes over code while every other thread is held, and only if none of them is inside those bytes.
int patch_code(uintptr_t target, const uint8_t* bytes, size_t n, size_t guard)
{
    std::vector<HANDLE> th;
    th.reserve(1024);
    const DWORD pid = GetCurrentProcessId(), me = GetCurrentThreadId();
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (snap == INVALID_HANDLE_VALUE)
        return -1;
    THREADENTRY32 te{};
    te.dwSize = sizeof te;
    if (Thread32First(snap, &te))
        do {
            if (te.th32OwnerProcessID == pid && te.th32ThreadID != me && th.size() < 1024)
                if (HANDLE h = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT, FALSE, te.th32ThreadID))
                    th.push_back(h);
        } while (Thread32Next(snap, &te));
    CloseHandle(snap);
    std::vector<char> held(th.size(), 0);
    int result = 0;
    for (size_t i = 0; i < th.size(); ++i)
        held[i] = SuspendThread(th[i]) != static_cast<DWORD>(-1);
    for (size_t i = 0; i < th.size() && result == 0; ++i) {
        if (!held[i])
            continue;
        CONTEXT c;
        c.ContextFlags = CONTEXT_CONTROL;
        if (GetThreadContext(th[i], &c) && c.Rip >= target && c.Rip < target + guard)
            result = -2;  // a thread is inside those bytes right now: try again later
    }
    if (result == 0) {
        DWORD old = 0;
        if (VirtualProtect(reinterpret_cast<void*>(target), n, PAGE_EXECUTE_READWRITE, &old)) {
            memcpy(reinterpret_cast<void*>(target), bytes, n);
            VirtualProtect(reinterpret_cast<void*>(target), n, old, &old);
            FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void*>(target), n);
            result = 1;
        } else
            result = -3;
    }
    for (size_t i = 0; i < th.size(); ++i)
        if (held[i])
            ResumeThread(th[i]);
    for (HANDLE h : th)
        CloseHandle(h);
    return result == 1 ? static_cast<int>(th.size()) : result;
}
Hook* hook_find(const Site& site, const char* env)  // an earlier load of this mod in the same game run
{
    char v[40] = {};
    Hook probe{};
    if (!GetEnvironmentVariableA(env, v, sizeof v))
        return nullptr;
    const auto a = static_cast<uintptr_t>(_strtoui64(v, nullptr, 16));
    return rd(a, probe) && probe.magic == HOOK_MAGIC && probe.target == g_base + site.rva ? reinterpret_cast<Hook*>(a) : nullptr;
}
std::string hook_put(Hook*& hook, const Site& site, const char* env, void (*build)(Hook*, uintptr_t, size_t) = &hook_build)
{
    const uintptr_t target = g_base + site.rva;
    const size_t length = site.bytes.size();  // whole instructions, nothing position-dependent
    if (length < 14 || length > PATCH_MAX)
        return "not a place for a hook";
    hook = hook_find(site, env);
    if (hook && hook->installed) {
        uint8_t now[14] = {};
        uint64_t to = 0;
        if (!safe_read(target, now, sizeof now) || now[0] != 0xFF || now[1] != 0x25 || (memcpy(&to, now + 6, 8), to != reinterpret_cast<uint64_t>(hook->stub)))
            return "the game routine's jump to this mod is gone";
        return "";
    }
    if (!site_ok(site)) {  // this one the mod has to change itself: two mods cannot both
        char at[16];
        snprintf(at, sizeof at, "%08x", site.rva);
        const std::string who = detour_of(target);
        return "the game's routine at " + std::string(at) + " is changed already, " + (who.empty() ? "by a game update or another mod" : "by another mod (" + who + ")");
    }
    if (!hook) {
        auto* h = static_cast<Hook*>(VirtualAlloc(nullptr, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
        if (!h)
            return "no memory for the hook";
        build(h, target, length);
        FlushInstructionCache(GetCurrentProcess(), h, 0x1000);
        RtlAddFunctionTable(&h->rf, 1, reinterpret_cast<DWORD64>(h));
        char v[40];
        snprintf(v, sizeof v, "%llx", static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(h)));
        SetEnvironmentVariableA(env, v);
        hook = h;
    }
    uint8_t jmp[PATCH_MAX];
    memset(jmp, 0x90, sizeof jmp);
    jmp[0] = 0xFF, jmp[1] = 0x25;
    jmp[2] = jmp[3] = jmp[4] = jmp[5] = 0;
    const uint64_t to = reinterpret_cast<uint64_t>(hook->stub);
    memcpy(jmp + 6, &to, 8);
    int r = -2;
    for (int tries = 0; tries < 20 && r == -2; ++tries)
        r = patch_code(target, jmp, length, length);
    if (r < 0)
        return "the hook could not be put in";
    hook->installed = 1;
    return "";
}
std::string hook_install() { return hook_put(g_hook, S_APPLY_OUTFIT, HOOK_ENV); }
void hook_let_go(Hook* h)  // and waits until no thread is inside the callback
{
    if (!h)
        return;
    InterlockedExchangePointer(&h->cb, nullptr);
    for (int i = 0; i < 2000 && h->busy > 0; ++i)
        Sleep(1);
}
void hook_attach(void (*cb)(HookRegs*))
{
    InterlockedExchangePointer(&g_hook->cb, reinterpret_cast<void*>(cb));
}
void hook_detach() { hook_let_go(g_hook); }
