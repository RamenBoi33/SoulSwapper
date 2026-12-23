// The hook on a stand-in for the dress routine, and the real .asi loaded, ticked and unloaded in a made-up host.
#include <vise.hpp>
#include <vise_game.hpp>
#include <windows.h>
#include <tlhelp32.h>
#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <string>
#include <thread>
#include <atomic>
#include "../src/rule.hpp"
#include "../src/extended_compat.hpp"
#include "../src/sites.hpp"
namespace {
#include "../src/game.hpp"
#include "../src/hook.hpp"
int g_bad = 0, g_n = 0;
#define OK(c) do { ++g_n; if (!(c)) { ++g_bad; printf("FAILED line %d: %s\n", __LINE__, #c); } } while (0)
uint64_t g_seen[6];
uint8_t g_other[16];
volatile bool g_swap = false;
void cb(HookRegs* r)
{
    g_seen[0] = r->rcx, g_seen[1] = r->rdx, g_seen[2] = r->r8, g_seen[3] = r->r9;
    rd(reinterpret_cast<uintptr_t>(r) + sizeof(HookRegs) + 0x28, g_seen[4]);  // the fifth argument, as on_dress reads the token
    rd(reinterpret_cast<uintptr_t>(r) + sizeof(HookRegs), g_seen[5]);         // who asked, as on_dress reads it
    if (g_swap)
        r->rdx = reinterpret_cast<uint64_t>(g_other);
}
uint32_t g_ticks = 0, g_natives = 0;
vise_tick_fn g_fn = nullptr;
}  // namespace
int main(int c, char** a)
{
    if (c < 3) return 2;
    // the routine's true first 19 bytes, then: rax = rdx + 1000*r9 + the fifth argument
    auto* code = static_cast<uint8_t*>(VirtualAlloc(nullptr, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    uint8_t* p = code;
    for (uint8_t b : S_APPLY_OUTFIT.bytes) *p++ = b;
    // entry rsp = rsp + 0x108 + 0x40; the fifth argument lies at entry + 0x28 = rsp + 0x170
    for (uint8_t b : {0x4D, 0x69, 0xC9, 0xE8, 0x03, 0, 0, 0x4A, 0x8D, 0x04, 0x0A, 0x48, 0x03, 0x84, 0x24, 0x70, 0x01, 0, 0, 0x48, 0x81, 0xC4, 0x08, 0x01, 0, 0, 0x5B, 0x5D, 0x5F, 0x5E, 0x41, 0x5C, 0x41, 0x5D, 0x41, 0x5E, 0x41, 0x5F, 0xC3}) *p++ = static_cast<uint8_t>(b);
    g_base = reinterpret_cast<uintptr_t>(code) - S_APPLY_OUTFIT.rva;
    auto f = reinterpret_cast<uint64_t (*)(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t)>(code);
    OK(S_APPLY_OUTFIT.bytes.size() == PATCH_LEN && f(1, 2, 3, 4, 5) == 4007);
    OK(hook_install().empty() && code[0] == 0xFF && code[1] == 0x25);
    OK(f(1, 2, 3, 4, 5) == 4007);  // in, nothing attached
    hook_attach(&cb);
    OK(f(11, 22, 33, 44, 55) == 22 + 44000 + 55);
    OK(g_seen[0] == 11 && g_seen[1] == 22 && g_seen[2] == 33 && g_seen[3] == 44 && g_seen[4] == 55);
    HMODULE from = nullptr;
    OK(GetModuleHandleExW(6, reinterpret_cast<LPCWSTR>(g_seen[5]), &from) && from == GetModuleHandleW(nullptr));  // the caller: this program
    g_swap = true;
    OK(f(11, 22, 33, 44, 55) == reinterpret_cast<uint64_t>(g_other) + 44000 + 55);  // another outfit handed over
    {
        std::atomic<bool> stop{false}, wrong{false};
        std::vector<std::thread> t;
        for (int i = 0; i < 4; ++i)
            t.emplace_back([&] { while (!stop) { const uint64_t r = f(1, 2, 3, 4, 5); if (r != 4007 && r != reinterpret_cast<uint64_t>(g_other) + 4005) wrong = true; } });
        for (int i = 0; i < 200; ++i) hook_detach(), hook_attach(&cb);
        stop = true;
        for (auto& x : t) x.join();
        OK(!wrong && g_hook->busy == 0);
    }
    hook_detach();
    OK(f(1, 2, 3, 4, 5) == 4007);
    OK(hook_find(S_APPLY_OUTFIT, HOOK_ENV) == g_hook && hook_install().empty());  // a second load finds the first one's hook
    SetEnvironmentVariableA(HOOK_ENV, nullptr);
    OK(!hook_install().empty());                          // changed by someone else: refused

    {   // the skin routines' shorter start: 17 bytes that end in mov eax,1748h; then rax += r8 + the sixth argument
        const Site tex{0x100, {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0xb8, 0x48, 0x17, 0x00, 0x00}};
        uint8_t* q = code + 0x800;
        for (uint8_t b : tex.bytes) *q++ = b;
        for (uint8_t b : {0x4C, 0x01, 0xC0, 0x48, 0x03, 0x44, 0x24, 0x70, 0x5B, 0x5D, 0x5F, 0x5E, 0x41, 0x5C, 0x41, 0x5D, 0x41, 0x5E, 0x41, 0x5F, 0xC3}) *q++ = static_cast<uint8_t>(b);
        const uintptr_t was = g_base;
        g_base = reinterpret_cast<uintptr_t>(code) + 0x700;
        auto f6 = reinterpret_cast<uint64_t (*)(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t)>(code + 0x800);
        OK(f6(1, 2, 3, 4, 5, 6) == 0x1748 + 9);
        Hook* h = nullptr;
        OK(hook_put(h, tex, "SOULSWAPPER_TEST").empty() && f6(1, 2, 3, 4, 5, 6) == 0x1748 + 9);
        InterlockedExchangePointer(&h->cb, reinterpret_cast<void*>(+[](HookRegs* r) { uint64_t six = 0; rd(reinterpret_cast<uintptr_t>(r) + sizeof(HookRegs) + 0x30, six); r->r8 = six * 100; }));
        OK(f6(1, 2, 3, 4, 5, 6) == 0x1748 + 606);
        hook_let_go(h);
        Hook* again = nullptr;
        OK(f6(1, 2, 3, 4, 5, 6) == 0x1748 + 9 && hook_put(again, tex, "SOULSWAPPER_TEST").empty() && again == h);
        // the load routine's start: just the fourteen bytes the jump needs, the last three of them mov rdi,rcx; then rax = rdi + rdx
        const Site load{0x200, {0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83, 0xec, 0x20, 0x48, 0x89, 0xcf}};
        uint8_t* z = code + 0x900;
        for (uint8_t b : load.bytes) *z++ = b;
        for (uint8_t b : {0x48, 0x8D, 0x04, 0x17, 0x48, 0x83, 0xC4, 0x20, 0x5B, 0x5F, 0x5E, 0x41, 0x5E, 0x41, 0x5F, 0xC3}) *z++ = static_cast<uint8_t>(b);
        auto f2 = reinterpret_cast<uint64_t (*)(uint64_t, uint64_t)>(code + 0x900);
        Hook* l = nullptr;
        static int calls = 0;
        OK(f2(40, 8) == 48 && hook_put(l, load, "SOULSWAPPER_TEST2").empty() && f2(40, 8) == 48);
        InterlockedExchangePointer(&l->cb, reinterpret_cast<void*>(+[](HookRegs* r) { calls += r->rcx == 40 && r->rdx == 8; }));
        OK(f2(40, 8) == 48 && calls == 1);
        hook_let_go(l);
        OK(f2(40, 8) == 48 && calls == 1);
        g_base = was;
    }

    // the plugin itself
    namespace fs = std::filesystem;
    const fs::path dir = fs::path(a[1]).parent_path() / "plugins";
    std::error_code ec;
    fs::remove_all(dir, ec);
    // The data is laid out as up to 0.7.16 (a folder and a settings file named modelswap): the mod has to take it over.
    fs::create_directories(dir / "modelswap");
    fs::copy(a[2], dir / "modelswap", fs::copy_options::recursive);
    fs::rename(dir / "modelswap" / "soulswapper.ini", dir / "modelswap" / "modelswap.ini", ec);
    fs::copy_file(a[1], dir / "soulswapper.asi");
    HMODULE m = LoadLibraryW((dir / "soulswapper.asi").c_str());
    OK(m != nullptr);
    if (!m) return 1;
    vise_host_api_v1 host{};
    host.size = sizeof host, host.abi_major = 1, host.abi_minor = VISE_ABI_MINOR;
    host.log = [](void*, vise_log_level_t, auto) {};
    host.query_capability = [](void*, auto, int32_t* out) -> vise_status_t { *out = 1; return VISE_OK; };
    host.register_tick = [](void*, vise_tick_fn fn, void*, vise_handle_t* h) -> vise_status_t { g_fn = fn; h->id = 7; return VISE_OK; };
    host.unregister_tick = [](void*, vise_handle_t) -> vise_status_t { g_fn = nullptr; return VISE_OK; };
    host.invoke_native = [](void*, auto...) -> vise_status_t { ++g_natives; return VISE_ERR_NOT_SUPPORTED; };
    static int hud = 0, key = 0;  // the menu's callbacks: taken, called, given back
    static vise_hud_fn hud_fn = nullptr;
    static vise_key_fn key_fn = nullptr;
    host.register_hud = [](void*, vise_hud_fn f, void*, vise_handle_t* h) -> vise_status_t { ++hud, hud_fn = f, h->id = 8; return VISE_OK; };
    host.unregister_hud = [](void*, vise_handle_t) -> vise_status_t { --hud; return VISE_OK; };
    host.register_key = [](void*, vise_key_fn f, void*, vise_handle_t* h) -> vise_status_t { ++key, key_fn = f, h->id = 9; return VISE_OK; };
    host.unregister_key = [](void*, vise_handle_t) -> vise_status_t { --key; return VISE_OK; };
    const auto init = reinterpret_cast<vise_status_t(VISE_CALL*)(const vise_host_api_v1*, vise_plugin_info_v1*)>(GetProcAddress(m, "vise_plugin_init"));
    const auto done = reinterpret_cast<void(VISE_CALL*)(const vise_host_api_v1*)>(GetProcAddress(m, "vise_plugin_shutdown"));
    vise_plugin_info_v1 info{};
    OK(init && done);
    const auto st = init(&host, &info);
    OK(st == VISE_OK && g_fn);
    OK(init(&host, &info) != VISE_OK);  // not twice
    for (int i = 0; i < 100 && g_fn; ++i) g_fn(nullptr, 0.016), Sleep(1);
    OK(hud == 1 && key == 1);
    vise_draw_api_v1 draw{};
    if (hud_fn && key_fn) key_fn(nullptr, 0x74, 1, 0), g_fn(nullptr, 0.016), hud_fn(nullptr, &draw);
    done(&host);
    OK(!g_fn && !hud && !key);
    FreeLibrary(m);
    OK(!fs::exists(dir / "modelswap") && fs::exists(dir / "soulswapper" / "donor.txt") && fs::exists(dir / "soulswapper" / "soulswapper.ini") && !fs::exists(dir / "soulswapper" / "modelswap.ini"));
    std::ifstream log(dir / "soulswapper" / "soulswapper.log");
    for (std::string l; std::getline(log, l);) printf("  log| %s\n", l.c_str());
    printf("%d hook and load checks, %d failed\n", g_n, g_bad);
    return g_bad ? 1 : 0;
}
