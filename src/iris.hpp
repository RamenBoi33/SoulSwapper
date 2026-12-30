// Lucia's eye colour. The engine half (texture pools, bindings, the eye's material) is Modmee 0.41.1's iris_live.inc and
// iris_surface.inc, unchanged where possible; the life cycle at the end is this mod's: the played Lucia, and the other Lucias after her.
// Jason has the same, apart (0.10.0): the state from Tint to follow_next is one person's, swapped in both.hpp. The pool table is
// the game's, one for both: a place is only given back while neither holds a colour of ours.
// The game's own eye texture is never written: a recoloured copy goes into a file of ours and only her material is pointed at it.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#define IRIS_AT(rva) (g_base + (rva))
namespace iris {
template <class Visit>
void visit_ped_pool(Visit visit)
{
    uintptr_t pp = 0;
    RawPool raw{};
    if (!rd(g_base + RVA_PED_POOL, pp) || pp < 0x10000 || !rd(pp, raw) || raw.storage < 0x10000 || raw.slots < 0x10000 || raw.stride < 0x40 || raw.stride > 0x4000 ||
        !raw.capacity || raw.capacity > 16384 || !raw.mask)
        return;
    std::vector<uint32_t> st(raw.capacity);
    if (!safe_read(raw.slots, st.data(), st.size() * 4))
        return;
    for (size_t i = 0; i < st.size(); ++i)
        if ((st[i] & raw.mask) == raw.mask)
            visit(raw, i, st[i], raw.storage + i * raw.stride, uint64_t(0));
}
constexpr uint32_t FACE_PLACE = 0xea24b45e;
namespace face_display {  // (its one function used here)
bool local(uintptr_t a, size_t n, bool code)
{
    MEMORY_BASIC_INFORMATION m{};
    if (!VirtualQuery(reinterpret_cast<void*>(a), &m, sizeof m) || m.AllocationBase != GetModuleHandleW(nullptr) ||
        m.State != MEM_COMMIT || m.Type != MEM_IMAGE || (m.Protect & (PAGE_NOACCESS | PAGE_GUARD))) return false;
    const DWORD access = m.Protect & 0xff;
    const bool executable = access == PAGE_EXECUTE_READ || access == PAGE_EXECUTE || access == PAGE_EXECUTE_WRITECOPY || access == PAGE_EXECUTE_READWRITE;
    return executable == code && n <= m.RegionSize && a - reinterpret_cast<uintptr_t>(m.BaseAddress) <= m.RegionSize - n;
}
}
// Read the story eye catalogue under the game lock.
namespace cat {
constexpr uintptr_t RVA_CATS = 0x0AB566C0u, RVA_LOCK = 0x098D4618u, RVA_LOCK_FN = 0x00004B40u, RVA_UNLOCK_FN = 0x04D9DAB0u;
constexpr size_t GROUP = 0xD0u;
bool seh_lock(uintptr_t lock_at, bool on)
{
    auto f = reinterpret_cast<void (*)(void*)>(IRIS_AT(on ? RVA_LOCK_FN : RVA_UNLOCK_FN));
    __try {
        f(reinterpret_cast<void*>(lock_at));
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
struct Lock {
    uintptr_t at;
    bool held = false;
    explicit Lock(uintptr_t a) : at(a) { held = seh_lock(at, true); }
    ~Lock()
    {
        if (held)
            seh_lock(at, false);
    }
    Lock(const Lock&) = delete;
    Lock& operator=(const Lock&) = delete;
};
struct Cat {
    uintptr_t dense = 0, groups = 0;
    uint32_t cnt = 0, ngroups = 0;
};
bool read(Cat& c)
{
    uintptr_t cats = 0;
    uint8_t ready = 0;
    return rd(IRIS_AT(RVA_CATS), cats) && cats && rd(cats + 0x0C, c.cnt) && rd(cats + 0x10, c.dense) && rd(cats + 0x18, c.ngroups) &&
           rd(cats + 0x20, c.groups) && rd(cats + 0x28, ready) && ready == 1 && c.dense && c.groups && c.ngroups && c.ngroups <= 200000 &&
           (c.ngroups & (c.ngroups - 1)) == 0 && c.cnt && c.cnt <= 1000000;
}
// the dense entry of h (0: none; *bad: the table could not be read). The game's own probe (trial_add.inc cat_find).
uintptr_t find(const Cat& c, uint32_t h, uint16_t* ref = nullptr, bool* bad = nullptr)
{
    uint8_t g[GROUP];
    const uint32_t start = (h >> 7) & (c.ngroups - 1);
    const uint8_t ctl = uint8_t(h & 0x7f);
    for (uint32_t i = 0; i < c.ngroups; ++i) {
        const uint32_t gi = (start + i) & (c.ngroups - 1);
        if (!safe_read(c.groups + size_t(gi) * GROUP, g, sizeof g)) {
            if (bad)
                *bad = true;
            return 0;
        }
        bool free_place = false;
        for (int k = 0; k < 16; ++k) {
            if (g[k] >= 0x80) {
                free_place = true;
                continue;
            }
            if (g[k] != ctl)
                continue;
            uint32_t eh = 0, idx = 0;
            uint16_t rc = 0;
            memcpy(&eh, g + 0x10 + k * 12, 4);
            if (eh != h)
                continue;
            memcpy(&idx, g + 0x10 + k * 12 + 4, 4);
            memcpy(&rc, g + 0x10 + k * 12 + 8, 2);
            if (idx >= c.cnt) {
                if (bad)
                    *bad = true;
                return 0;
            }
            if (ref)
                *ref = rc;
            return c.dense + size_t(idx) * iris_any::ITEM;
        }
        if (free_place)
            return 0;
    }
    return 0;
}
}  // namespace cat

// ---- engine: one pool file of ours through the engine's own loader (as characters/pool.inc; 1.0.2.1)
namespace pool {
constexpr uintptr_t RVA_LOAD = 0x3bdd340, RVA_FIND = 0x4f66ac0, RVA_CHANGE_LOCK = 0x98cc238, RVA_DEVICE = 0x9c3e068,
                    RVA_DSTORAGE = 0x78f5e80, RVA_COUNT = 0x929cf18, RVA_RECORDS = 0x929cf20;
constexpr int OURS = 120, RESERVE = 24;  // our pools at most, and places of the table that stay the game's  // our pools at most, and places of the table that stay the game's
int g_mounts = 0;                // our pools that are in now (the game clears them at every load)
std::vector<uint64_t> g_keys;    // their keys
bool g_fault = false;  // the engine faulted once: no more engine calls from this file this session
uintptr_t probe_site=0;
bool sig(uintptr_t off, std::initializer_list<uint8_t> want)
{
    probe_site=off;
    unsigned char b[32]{};
    return want.size() <= sizeof b && safe_read(IRIS_AT(off), b, want.size()) && !memcmp(b, want.begin(), want.size());
}
bool sig_or_jump(uintptr_t off, std::initializer_list<uint8_t> want) { return sig(off, want) || !detour_of(IRIS_AT(off)).empty(); }  // (another mod's lock)
bool abi()
{
    return sig(RVA_LOAD, {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x81, 0xec, 0x88}) &&
           sig(RVA_FIND, {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x80, 0x3d, 0x45, 0x74}) &&
           sig(0x1acd760, {0x56, 0x53, 0x48, 0x83, 0xec, 0x28, 0x48, 0x89, 0xce, 0x48, 0x8d, 0x0d, 0xc8, 0xea, 0xdf, 0x07}) &&
           sig_or_jump(cat::RVA_LOCK_FN, {0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xec, 0x28, 0x8b, 0x69, 0x1c, 0x48}) &&
           sig_or_jump(cat::RVA_UNLOCK_FN, {0x48, 0x8b, 0x01, 0xff, 0x49, 0x10, 0x75, 0x2a}) &&
           sig(0x3bdd4a0, {0x48, 0x8b, 0x1d, 0xc1, 0x0b, 0x06, 0x06}) &&
           sig(0x4f66acc, {0x80, 0x3d, 0x45, 0x74, 0x33, 0x04, 0x00}) &&
           sig(0x3bdd36a, {0x8b, 0x05, 0x90, 0xfb, 0x6b, 0x05});
}
uintptr_t seh_find(uint64_t k, bool& fault)
{
    auto f = reinterpret_cast<uintptr_t (*)(uint64_t)>(IRIS_AT(RVA_FIND));
    __try {
        return f(k);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        fault = true;
        return 0;
    }
}
int seh_load(const char* p)  // 1 ok, 0 refused by the engine, -1 fault
{
    auto f = reinterpret_cast<uint8_t (*)(const char*)>(IRIS_AT(RVA_LOAD));
    __try {
        return f(p) ? 1 : 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return -1;
    }
}
// Our places in the table given back, the way the game does it itself before a load (game+0x3E43900): under the change
// lock, when nothing is streaming, the table is rolled back (game+0x3BDD9F0; its argument: the pool count to go back to,
// and in the high half the count of a second table, which stays as it is). Only our own pools go, and only from the top.
constexpr uintptr_t RVA_ROLLBACK = 0x3bdd9f0, RVA_UNLOAD = 0x3e43900, RVA_BUSY = 0x3e43960, RVA_MARK = 0x98cc2a0, RVA_MARK_SET = 0x98cc2a4,
                    RVA_COUNT2 = 0x929ff20, RVA_BUSY_A = 0x98d26b8, RVA_BUSY_B = 0x98d26b4;
bool recycle_abi()
{
    return sig(RVA_ROLLBACK, {0x41, 0x57, 0x41, 0x56, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xec, 0x30, 0x8b, 0x1d, 0x14, 0xf5, 0x6b, 0x05}) &&
           sig(RVA_UNLOAD, {0x48, 0x83, 0xec, 0x28, 0x48, 0x8d, 0x0d, 0x2d, 0x89, 0xa8, 0x05, 0xe8, 0x30, 0x12, 0x1c, 0xfc, 0x80, 0x3d, 0x8d, 0x89, 0xa8,
                            0x05, 0x01, 0x75, 0x10, 0xe8, 0x22, 0x00, 0x00, 0x00}) &&  // sig() compares 32 bytes at most
           sig(RVA_UNLOAD + 30, {0x8b, 0x0d, 0x7c, 0x89, 0xa8, 0x05, 0xe8, 0xc7, 0xa0, 0xd9, 0xff}) &&
           sig(RVA_BUSY, {0x0f, 0xb7, 0x05, 0x51, 0xed, 0xa8, 0x05, 0x66, 0x0b, 0x05, 0x46, 0xed, 0xa8, 0x05, 0x0f, 0x95, 0xc0, 0xc3});
}
bool seh_rollback(uint32_t mark)
{
    auto f = reinterpret_cast<void (*)(uint32_t)>(IRIS_AT(RVA_ROLLBACK));
    __try {
        f(mark);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
bool streaming()  // the game's own test before it rolls the table back
{
    uint16_t a = 1, b = 1;
    return !rd(IRIS_AT(RVA_BUSY_A), a) || !rd(IRIS_AT(RVA_BUSY_B), b) || a || b;
}
// 1: our pools are out of the table; 0: not now (`why`); -1: the game faulted
int recycle(std::string& why)
{
    if (g_fault || !abi() || !recycle_abi()) {
        why = "this game version's unloading is not known";
        return 0;
    }
    uint32_t mark = 0, n0 = 0, n2 = 0;
    uint8_t set = 0;
    if (!rd(IRIS_AT(RVA_MARK), mark) || !rd(IRIS_AT(RVA_MARK_SET), set) || !rd(IRIS_AT(RVA_COUNT), n0) || !rd(IRIS_AT(RVA_COUNT2), n2) || !n0 ||
        n0 >= 0xe8 || n2 > 0xffff) {
        why = "the pool table cannot be read";
        return 0;
    }
    uint32_t keep = n0;  // our pools from the top down
    while (keep > 0) {
        uintptr_t rec = 0, kp = 0;
        uint32_t rn = 0;
        uint64_t k0 = 0;
        if (!rd(IRIS_AT(RVA_RECORDS) + 8ull * (keep - 1), rec) || !rec || !rd(rec + 0x20, rn) || rn != 1 || !rd(rec + 0x10, kp) || !kp || !rd(kp, k0) ||
            std::find(g_keys.begin(), g_keys.end(), k0) == g_keys.end())
            break;
        --keep;
    }
    if (keep == n0) {
        why = "none of our pools is at the top of the table";
        return 0;
    }
    if (keep < 8 || (set == 1 && keep < (mark & 0xffff))) {
        why = "our pools reach below the game's own mark (" + std::to_string(keep) + " under " + std::to_string(mark & 0xffff) + ")";
        return 0;
    }
    if (streaming()) {
        why = "the game is streaming";
        return 0;
    }
    bool ok = false, busy = false;
    uint32_t n1 = 0, m2 = 0;
    {
        cat::Lock lk(IRIS_AT(RVA_CHANGE_LOCK));
        if (!lk.held) {
            why = "pool-change lock";
            return 0;
        }
        rd(IRIS_AT(RVA_COUNT), n1), rd(IRIS_AT(RVA_COUNT2), m2);
        busy = streaming() || n1 != n0 || m2 != n2;
        if (!busy)
            ok = seh_rollback(n2 << 16 | keep);
    }
    if (busy) {
        why = "the game began streaming";
        return 0;
    }
    rd(IRIS_AT(RVA_COUNT), n1), rd(IRIS_AT(RVA_COUNT2), m2);
    logf("IRIS: %u of our places given back: pool count %u->%u (second table %u->%u, the game's mark %u, set %u)%s", n0 - keep, n0, n1, n2, m2,
         mark & 0xffff, unsigned(set), ok ? "" : " - FAULT");
    if (!ok) {
        g_fault = true;
        why = "engine fault";
        return -1;
    }
    if (n1 != keep) {
        why = "the table did not go back to " + std::to_string(keep);
        return 0;
    }
    g_keys.clear(), g_mounts = 0;
    return 1;
}
bool resolves(uint64_t key)
{
    bool fault = false;
    const uintptr_t r = seh_find(key, fault);
    if (fault)
        g_fault = true;
    return r != 0;
}
// 1 mounted and the key resolves, 0 refused (why), -1 fault inside the engine
int mount(const std::string& path, uint64_t key, std::string& why)
{
    if (!abi()) {
        why = "pool loader code differs from 1.0.2.1";
        return 0;
    }
    uintptr_t dev = 0;
    uint32_t n0 = 0;
    if (!rd(IRIS_AT(RVA_DEVICE), dev) || dev != IRIS_AT(RVA_DSTORAGE)) {
        why = "the pool device is not DirectStorage now";
        return 0;
    }
    if (!rd(IRIS_AT(RVA_COUNT), n0) || !n0 || n0 >= 0xe8) {
        why = "pool count " + std::to_string(n0);
        return 0;
    }
    std::erase_if(g_keys, [](uint64_t k) { return !resolves(k); });
    g_mounts = static_cast<int>(g_keys.size());
    // A colour is one pool in the game's table (0xe8 places, some 60 of them the game's own). The place of the last one
    // is given back before a new one is taken (recycle(), called where the colour begins), so one of ours is in at a
    // time. Where that is refused they add up until the next load clears them: this is the limit for that case.
    if (g_mounts >= OURS || n0 >= 0xe8 - RESERVE) {
        why = "no room for more eye colours until the next load (" + std::to_string(g_mounts) + " tried since the last one)";
        return 0;
    }
    bool fault = false;
    int load = 0;
    bool before = false, after = false;
    uint32_t n1 = 0;
    {
        cat::Lock lk(IRIS_AT(RVA_CHANGE_LOCK));
        if (!lk.held) {
            why = "pool-change lock";
            return 0;
        }
        before = seh_find(key, fault) != 0;
        if (!fault && !before) {
            load = seh_load(path.c_str());
            rd(IRIS_AT(RVA_COUNT), n1);
            if (load == 1)
                after = seh_find(key, fault) != 0;
        }
    }
    if (fault || load < 0) {
        g_fault = true;
        logf("IRIS: FAULT inside the engine's pool loader (load %d) - no more eye colour calls this session", load);
        why = "engine fault";
        return -1;
    }
    if (before) {
        why = "our key already resolves before the mount (collision)";
        return 0;
    }
    uintptr_t rec = 0, kp = 0;
    uint32_t rn = 0;
    uint8_t live = 0, mask = 0;
    uint64_t k0 = 0;
    if (n1 == n0 + 1 && rd(IRIS_AT(RVA_RECORDS) + 8ull * n0, rec) && rec) {
        rd(rec + 0x20, rn);
        rd(rec + 0x30, live);
        rd(rec + 0x31, mask);
        if (rd(rec + 0x10, kp) && kp)
            rd(kp, k0);
    }
    logf("IRIS: pool load %d count %u->%u record %llx n %u live %u mask %u key0 %016llx resolves %d (%s)", load, n0, n1,
         (unsigned long long)rec, rn, unsigned(live), unsigned(mask), (unsigned long long)k0, int(after), path.c_str());
    if (load == 1 && n1 >= n0 + 1)
        ++g_mounts, g_keys.push_back(key);  // registered, even if a check below fails
    if (load == 1 && n1 == n0 + 1 && rn == 1 && live == 1 && !mask && k0 == key && after) {
        return 1;
    }
    why = load == 1 ? "mounted, but the record or the key lookup does not match" : "the engine refused the pool file";
    return 0;
}
}  // namespace pool

// Streaming and full-resolution texture bindings.
namespace tex {
constexpr uintptr_t RVA_SLOTS = 0x9c3e108, RVA_FIND_LOCKED = 0x4f66960, RVA_ADDREF = 0xe9be0, RVA_RELEASE = 0x108700, RVA_CHECK = 0x4dab9b0;
struct State {
    uintptr_t entry = 0, obj = 0;
    uint32_t fmt = 0;
    uint8_t pool = 0, moves_a = 0, moves_b = 0, mip_c = 0, mip_e = 0;
    uint16_t slot = 0, refs = 0;
    uint8_t flags_d = 0, flags_f = 0;
    bool read = false;  // the slot could be read (or there is none)
    bool known = true;  // false: the texture code differs from 1.0.2.1 - nothing read
    bool ready() const { return entry && slot && obj && mip_c && mip_e; }  // the rule of game+0x4DAB9B0
    bool idle() const { return !moves_a && !moves_b && !mip_c && !mip_e; }  // nothing streaming for it
};
// Recognize the original TLS read and the supported launcher helper.
bool find_locked_ok()
{
    pool::probe_site=RVA_FIND_LOCKED;
    unsigned char b[17]{};
    if (!safe_read(IRIS_AT(RVA_FIND_LOCKED), b, sizeof b))
        return false;
    static const unsigned char head[5] = {0x56, 0x48, 0x83, 0xec, 0x20}, tail[3] = {0x48, 0x89, 0xce};
    static const unsigned char gs[9] = {0x65, 0x48, 0x8b, 0x04, 0x25, 0x58, 0x00, 0x00, 0x00}, nop4[4] = {0x0f, 0x1f, 0x40, 0x00};
    if (memcmp(b, head, 5) || memcmp(b + 14, tail, 3))
        return false;
    return !memcmp(b + 5, gs, 9) || (b[5] == 0xe8 && !memcmp(b + 10, nop4, 4));
}
bool abi()
{
    return pool::sig(RVA_ADDREF, {0x41, 0x57, 0x41, 0x56, 0x41, 0x54, 0x56, 0x57, 0x53, 0x48, 0x83, 0xec, 0x28, 0x48, 0x89, 0xcb}) &&
           pool::sig(RVA_RELEASE, {0x56, 0x57, 0x53, 0x48, 0x83, 0xec, 0x20, 0x48, 0x89, 0xcf, 0x48, 0x8d, 0x0d}) &&
           find_locked_ok() &&
           pool::sig(RVA_CHECK, {0x31, 0xc0, 0x81, 0xf9, 0x00, 0x00, 0x00, 0x20, 0x72, 0x57}) &&
           // the check's slot read: mov rdx,[rip+0x4E92712] (= game+0x9C3E108), movzx eax,[rax+rcx*8+6], ... +0xC, +0xE
           pool::sig(0x4dab9ef, {0x48, 0x8b, 0x15, 0x12, 0x27, 0xe9, 0x04, 0x0f, 0xb7, 0x44, 0xc8, 0x06, 0xc1, 0xe0, 0x04, 0x8b, 0x4c, 0x02, 0x0c, 0x0f, 0xb6,
                                 0x44, 0x02, 0x0e}) &&
           pool::sig(0x513fe6c, {0xe8, 0x6f, 0x9d, 0xfa, 0xfa});  // the binder's call of 0xE9BE0
}
State read(uint64_t key)  // memory reads only (+ the lookup the file already uses)
{
    State s;
    // A first read during startup is not a permanent compatibility verdict.
    // Revalidate before lookup, including after renderer changes.
    if (pool::g_fault || !pool::abi() || !abi()) {
        s.known = false;
        return s;
    }
    bool fault = false;
    s.entry = key ? pool::seh_find(key, fault) : 0;
    if (fault)
        pool::g_fault = true;
    uint64_t e = 0;
    if (!s.entry || !rd(s.entry, e))
        return s;
    s.fmt = uint32_t(e) & 0xfff;
    s.pool = uint8_t(e >> 32);
    s.slot = uint16_t(e >> 48);
    uintptr_t base = 0;
    uint8_t b[16]{};
    if (!s.slot) {
        s.read = true;
        return s;
    }
    if (!rd(IRIS_AT(RVA_SLOTS), base) || !base || !safe_read(base + size_t(s.slot) * 16, b, sizeof b))
        return s;
    memcpy(&s.obj, b, 8);
    memcpy(&s.refs, b + 8, 2);
    s.flags_d = b[0xd], s.flags_f = b[0xf];
    s.moves_a = b[0xa], s.moves_b = b[0xb], s.mip_c = b[0xc], s.mip_e = b[0xe];
    s.read = true;
    return s;
}
std::string text(const State& s)
{
    char b[200];
    if (!s.known)
        snprintf(b, sizeof b, "not read (the texture code differs from 1.0.2.1)");
    else if (!s.entry)
        snprintf(b, sizeof b, "no pool entry (the key does not resolve)");
    else if (!s.read)
        snprintf(b, sizeof b, "entry %llx, slot %u not readable", (unsigned long long)s.entry, unsigned(s.slot));
    else if (!s.slot)
        snprintf(b, sizeof b, "format %03x pool %u, slot 0 (never referenced, no texture object) - NOT resident", s.fmt, unsigned(s.pool));
    else
        snprintf(b, sizeof b, "format %03x pool %u, slot %u, object %llx, refs %u, mips %u/%u, moves %u/%u - %s", s.fmt, unsigned(s.pool), unsigned(s.slot),
                 (unsigned long long)s.obj, unsigned(s.refs), unsigned(s.mip_c), unsigned(s.mip_e), unsigned(s.moves_a), unsigned(s.moves_b),
                 s.ready() ? "resident" : "NOT resident");
    return b;
}
uintptr_t seh_find_locked(uint64_t k, bool& fault)
{
    auto f = reinterpret_cast<uintptr_t (*)(uint64_t)>(IRIS_AT(RVA_FIND_LOCKED));
    __try {
        return f(k);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        fault = true;
        return 0;
    }
}
bool seh_ref(uintptr_t entry, bool add)
{
    auto f = reinterpret_cast<void (*)(uintptr_t, uint32_t)>(IRIS_AT(add ? RVA_ADDREF : RVA_RELEASE));
    __try {
        f(entry, 1);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
// Keep a reference until the matching material is restored or replaced.
// 1 referenced, 0 no entry / other code, -1 fault inside the engine (no more eye colour calls this session)
int warm(uint64_t key, uintptr_t& entry)
{
    entry = 0;
    if (!abi() || pool::g_fault)
        return 0;
    bool fault = false;
    const uintptr_t e = seh_find_locked(key, fault);
    if (fault) {
        pool::g_fault = true;
        return -1;
    }
    if (!e)
        return 0;
    if (!seh_ref(e, true)) {
        pool::g_fault = true;
        return -1;
    }
    entry = e;
    return 1;
}
void unwarm(uintptr_t entry)
{
    if (entry && !pool::g_fault && abi() && !seh_ref(entry, false)) {
        pool::g_fault = true;
        logf("IRIS: FAULT giving our texture reference back (entry %llx) - no more eye colour calls this session", (unsigned long long)entry);
    }
}
// R7: the streamer asks for level + 1 units (build 1.0.2.1, 0x4f9a48a -> 0x4f9a600).
// The four-unit eye uses 3 for full resolution. 4 is the no-user sentinel.
// Release the very same demand counter, even if settings changed during the request.
constexpr uint32_t EYE_FULL_LEVEL = 3;
constexpr uint32_t NO_LEVEL = 4;
constexpr uintptr_t RVA_BIND = 0x7b30, RVA_MOVE = 0x4dac460, RVA_BINDINGS = 0x98cc2d0;
bool bind_abi()
{
    return pool::sig(RVA_BIND, {0x56, 0x53, 0x48, 0x83, 0xec, 0x28, 0x48, 0x89, 0xce, 0x48, 0x89, 0xd1, 0x44, 0x89, 0xca, 0x44, 0x89, 0xc3}) &&
           pool::sig(RVA_MOVE, {0x56, 0x57, 0x53, 0x48, 0x83, 0xec, 0x20, 0x44, 0x38, 0xc2, 0x74, 0x2e}) &&
           pool::sig(0x4f9a600, {0x8d, 0x41, 0x01, 0x31, 0xd2, 0x80, 0xf9, 0x04, 0x0f, 0xb6, 0xc0, 0x0f, 0x44, 0xc2, 0xc3}) &&
           pool::sig(0x4dac072, {0xe8, 0xb9, 0xba, 0x25, 0xfb});  // the binder's call of 0x7B30
}
bool seh_bind(uint64_t key, uint16_t& index)
{
    auto f = reinterpret_cast<void (*)(uint16_t*, uint64_t, uint32_t, uint32_t)>(IRIS_AT(RVA_BIND));
    __try {
        f(&index, key, EYE_FULL_LEVEL, 0);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
bool seh_unbind(uintptr_t binding)
{
    auto f = reinterpret_cast<void (*)(uintptr_t, uint32_t, uint32_t)>(IRIS_AT(RVA_MOVE));
    __try {
        f(binding, EYE_FULL_LEVEL, NO_LEVEL);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
uintptr_t binding_at(uint16_t index)  // the binding a 1-based index names (0: none)
{
    uintptr_t base = 0;
    return index && rd(IRIS_AT(RVA_BINDINGS), base) && base ? base + size_t(index - 1) * 16 : 0;
}
// 1 bound (binding = its address), 0 not (switched off / other code), -1 fault (no more eye colour calls)
int bind(uint64_t key, uintptr_t& binding)
{
    binding = 0;
    if (!bind_abi() || pool::g_fault)
        return 0;
    uint16_t index = 0;
    if (!seh_bind(key, index)) {
        pool::g_fault = true;
        return -1;
    }
    binding = binding_at(index);
    return binding ? 1 : 0;
}
void unbind(uintptr_t binding)
{
    if (binding && !pool::g_fault && bind_abi() && !seh_unbind(binding)) {
        pool::g_fault = true;
        logf("IRIS: FAULT giving our texture binding back (%llx) - no more eye colour calls this session", (unsigned long long)binding);
    }
}
}  // namespace tex

// ---- files: the game's own pools (read only) and ours
// Resolve the game data folder independently of the launcher location.
std::filesystem::path path_utf8(const std::string& s)
{
    if (s.empty())
        return {};
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), int(s.size()), nullptr, 0);
    std::wstring w(size_t(n > 0 ? n : 0), L'\0');
    if (n > 0)
        MultiByteToWideChar(CP_UTF8, 0, s.c_str(), int(s.size()), w.data(), n);
    return std::filesystem::path(w);
}
std::string small_file(const std::filesystem::path& p)
{
    std::error_code ec;
    if (!std::filesystem::is_regular_file(p, ec) || std::filesystem::file_size(p, ec) > 65536 || ec)
        return {};
    std::ifstream f(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
}
std::string json_string(const std::string& text, const char* key)  // the first "key": "value" (\\ and \/ unescaped)
{
    const std::string k = std::string("\"") + key + "\"";
    size_t at = text.find(k);
    if (at == std::string::npos)
        return {};
    at = text.find(':', at + k.size());
    if (at == std::string::npos)
        return {};
    at = text.find_first_not_of(" \t\r\n", at + 1);
    if (at == std::string::npos || text[at] != '"')
        return {};
    std::string out;
    for (size_t i = at + 1; i < text.size(); ++i) {
        const char c = text[i];
        if (c == '"')
            return out;
        if (c == '\\' && i + 1 < text.size()) {
            const char e = text[++i];
            out += e == 'n' ? '\n' : e == 't' ? '\t' : e;
            continue;
        }
        out += c;
    }
    return {};
}
// The launcher passes paths.gameDir to the runner as LARP_GAME_DIR.
// Never use a launcher's save or cache directory as a game root.
std::vector<std::filesystem::path> game_roots()
{
    using Path = std::filesystem::path;
    std::vector<Path> roots;
    auto add = [&](Path p) {
        p = p.lexically_normal();
        if (!p.empty() && p.is_absolute() && p != p.root_path() &&
            std::find(roots.begin(), roots.end(), p) == roots.end())
            roots.push_back(std::move(p));
    };
    if (auto* game = _wgetenv(L"LARP_GAME_DIR"); game && *game) add(Path(game));
    wchar_t p[32768]{};
    const DWORD n = GetModuleFileNameW(nullptr, p, DWORD(std::size(p)));
    if (!n || n >= std::size(p)) return roots;
    const Path exe = Path(p).parent_path();
    auto config = [&](const Path& dir) {
        const auto j = json_string(small_file(dir / L"launcher-config.json"), "gameDir");
        if (!j.empty()) add(path_utf8(j));
    };
    auto text = [&](const Path& file) {
        std::string t = small_file(file);
        if (t.starts_with("\xef\xbb\xbf")) t.erase(0, 3);
        while (!t.empty() && (t.back() == '\n' || t.back() == '\r' || t.back() == ' ')) t.pop_back();
        if (!t.empty()) add(path_utf8(t));
    };
    config(exe);
    text(exe / L"game-dir.txt");
    if (exe != exe.root_path() && exe.parent_path() != exe.root_path()) {
        config(exe.parent_path());
        text(exe.parent_path() / L"game-dir.txt");
    }
    add(exe);
    add(exe.parent_path());
    if (auto* local = _wgetenv(L"LOCALAPPDATA"); local && *local)
        text(Path(local) / L"CNF-Larp" / L"game-dir.txt");
    return roots;
}
std::vector<std::filesystem::path> g_pools;
std::map<uint64_t, std::filesystem::path> g_pool_of;
bool g_pools_done = false, pool_denied = false, pool_folder = false;
double pool_retry = 0;
uint64_t pool_failed_key = 0;
std::string pool_error;
void refresh_pools()
{
    g_pools_done = false;
    g_pool_of.clear();
    g_pools.clear();
    pool_error.clear();
    pool_retry = 0;
}
void find_pools()
{
    if (g_pools_done) return;
    g_pools_done = true;
    pool_denied = pool_folder = false;
    const auto t0 = GetTickCount64();
    using Path = std::filesystem::path;
    using Iter = std::filesystem::directory_iterator;
    auto check = [](const std::error_code& ec) {
        if (ec && ec != std::errc::no_such_file_or_directory && ec != std::errc::not_a_directory)
            pool_denied = true;
    };
    try {
        for (const auto& root : game_roots()) {
            std::vector<Path> dirs{root / L"data" / L"ttdb" / L"peds"}, other;
            std::error_code ec;
            for (Iter it(root / L"pack", ec), end; !ec && it != end; it.increment(ec)) {
                if (dirs.size() >= 512) break;
                dirs.push_back(it->path() / L"data" / L"ttdb" / L"peds");
            }
            check(ec);
            for (const auto& dir : dirs) {
                ec.clear();
                Iter it(dir, ec), end;
                if (!ec) pool_folder = true;
                for (; !ec && it != end; it.increment(ec)) {
                    std::error_code file_ec;
                    if (!it->is_regular_file(file_ec)) { check(file_ec); continue; }
                    auto name = it->path().filename().u8string();
                    for (auto& ch : name)
                        if (ch >= u8'A' && ch <= u8'Z') ch += 32;
                    if (name.ends_with(u8".ttpf"))
                        (name.starts_with(u8"ttdb_peds") ? g_pools : other).push_back(it->path());
                }
                check(ec);
            }
            g_pools.insert(g_pools.end(),other.begin(),other.end());
            if (!g_pools.empty()) break;
        }
    } catch (const std::filesystem::filesystem_error&) {
        pool_denied = true;
    }
    logf("IRIS: %zu ped texture pools, folder=%d access_error=%d (%llu ms)",
         g_pools.size(), int(pool_folder), int(pool_denied), (unsigned long long)(GetTickCount64()-t0));
}

std::string utf8(const std::filesystem::path& p)  // for log lines and notes only (never throws)
{
    const std::wstring w = p.wstring();
    const int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), int(w.size()), nullptr, 0, nullptr, nullptr);
    std::string s(size_t(n > 0 ? n : 0), '\0');
    if (n > 0)
        WideCharToMultiByte(CP_UTF8, 0, w.c_str(), int(w.size()), s.data(), n, nullptr, nullptr);
    return s;
}
// positional reads of a file the game may hold open (shared for read, write and delete)
struct File {
    HANDLE h = INVALID_HANDLE_VALUE;
    explicit File(const std::filesystem::path& p)
    {
        h = CreateFileW(p.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                        FILE_ATTRIBUTE_NORMAL, nullptr);
    }
    ~File()
    {
        if (h != INVALID_HANDLE_VALUE)
            CloseHandle(h);
    }
    File(const File&) = delete;
    File& operator=(const File&) = delete;
    bool ok() const { return h != INVALID_HANDLE_VALUE; }
    iris_any::ReadAt reader()
    {
        return [this](uint64_t off, void* dst, size_t n) {
            uint8_t* d = static_cast<uint8_t*>(dst);
            while (n) {
                OVERLAPPED o{};
                o.Offset = DWORD(off);
                o.OffsetHigh = DWORD(off >> 32);
                const DWORD want = DWORD(std::min<size_t>(n, 1u << 24));
                DWORD got = 0;
                if (!ReadFile(h, d, want, &got, &o) || got != want)
                    return false;
                d += got;
                off += got;
                n -= got;
            }
            return true;
        };
    }
};
bool stock_map(uint64_t key, iris_any::Bytes& data, std::string& why)
{
    if (!pool_error.empty()) {
        if (key == pool_failed_key && g_now < pool_retry) { why = pool_error; return false; }
        refresh_pools();
    }
    auto failed = [&]() {
        pool_failed_key = key;
        pool_error = why;
        pool_retry = g_now + 5.0;
        return false;
    };
    find_pools();
    auto it = g_pool_of.find(key);
    if (it == g_pool_of.end()) {
        for (const auto& p : g_pools) {
            File f(p);
            if (!f.ok()) { pool_denied = true; continue; }
            if (iris_any::pool_has(f.reader(), key)) {
                it = g_pool_of.emplace(key, p).first;
                break;
            }
        }
        if (it == g_pool_of.end()) {
            why = pool_denied ? "Cannot read game texture pools. Check folder access and retry Preview."
                : !pool_folder ? "Game texture folder not found. Check the launcher game directory and retry Preview."
                : g_pools.empty() ? "No ped texture pools in the base game or packs. Retry Preview after loading."
                : "Eye map missing from the available pools. Check the game packs and retry Preview.";
            return failed();
        }
    }
    File f(it->second);
    if (!f.ok()) {
        why = "cannot open " + utf8(it->second.filename()) + " for reading (error " + std::to_string(GetLastError()) + ")";
        return failed();
    }
    if (!iris_any::load_eye(f.reader(), key, data, why)) {
        why += " (" + utf8(it->second.filename()) + ")";
        return failed();
    }
    return true;
}
std::string narrow(const std::filesystem::path& p)  // the engine's loader takes a char path ("" when it cannot be one)
{
    const std::wstring w = p.wstring();
    const int n = WideCharToMultiByte(CP_ACP, WC_NO_BEST_FIT_CHARS, w.c_str(), int(w.size()), nullptr, 0, nullptr, nullptr);
    if (n <= 0)
        return {};
    std::string s(size_t(n), '\0');
    BOOL lossy = FALSE;
    WideCharToMultiByte(CP_ACP, WC_NO_BEST_FIT_CHARS, w.c_str(), int(w.size()), s.data(), n, nullptr, &lossy);
    return lossy ? std::string() : s;
}
// The pool files of earlier sessions: any of them is made again in under a second, so only the newest are kept.
// Only when the mod starts: nothing of ours is registered with the game then.
inline void tidy_cache(size_t keep = 32)
{
    namespace fs = std::filesystem;
    std::error_code ec;
    std::vector<std::pair<fs::file_time_type, fs::path>> v;
    for (fs::directory_iterator it(g_dir / L"eyes", ec), end; !ec && it != end; it.increment(ec)) {
        const auto ext = it->path().extension();
        if (!it->is_regular_file(ec))
            continue;
        if (ext == L".tmp")
            fs::remove(it->path(), ec);
        else if (ext == L".ttpf" && it->path().stem().wstring().size() == 16)
            v.emplace_back(it->last_write_time(ec), it->path());
    }
    if (v.size() <= keep)
        return;
    std::sort(v.begin(), v.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
    for (size_t i = keep; i < v.size(); ++i)
        fs::remove(v[i].second, ec);
    logf("eyes: %zu old colour files cleared, %zu kept", v.size() - keep, keep);
}
// our pool file for (stock key, colour) under our key: made once, then read back to be sure
bool own_pool(uint64_t stock_key, uint32_t rgb, uint64_t key, std::filesystem::path& out, std::string& why, bool mounted = false)
{
    std::error_code ec;
    const auto dir = g_dir / L"eyes";
    std::filesystem::create_directories(dir, ec);
    char name[40];
    snprintf(name, sizeof name, "%016llx.ttpf", (unsigned long long)key);
    out = dir / name;
    iris_any::Bytes data;
    // A self-consistent cache file can still hold the wrong tint or stale source pixels.
    // Compare to fresh production bytes. Never replace a file under a registered handle.
    iris_any::Stats st;
    if (!stock_map(stock_key, data, why))
        return false;
    if (!iris_any::recolour(data, rgb, &st) || st.bad || st.changed < 200) {
        why = "the map's blocks do not take the colour (changed " + std::to_string(st.changed) + ", unreadable " + std::to_string(st.bad) + ")";
        return false;
    }
    const iris_any::Bytes pool = iris_any::build_pool(data, key);
    const bool rewrite = std::filesystem::is_regular_file(out, ec);
    if (rewrite && std::filesystem::file_size(out, ec) == pool.size() && !ec) {
        File f(out);
        iris_any::Bytes now(pool.size());
        if (f.ok() && f.reader()(0, now.data(), now.size()) && now == pool)
            return true;
    }
    if (mounted) {
        why = "registered pool missing or stale, keeping current eyes until a fresh session";
        return false;
    }
    const auto tmp = dir / (std::string(name) + ".tmp");
    {
        std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
        f.write(reinterpret_cast<const char*>(pool.data()), std::streamsize(pool.size()));
        if (!f) {
            why = "cannot write " + utf8(tmp);
            return false;
        }
    }
    std::filesystem::rename(tmp, out, ec);
    if (ec) {
        std::filesystem::remove(tmp, ec);
        why = "cannot write " + utf8(out);
        return false;
    }
    iris_any::Bytes back;
    File f(out);
    if (!f.ok() || !iris_any::load_eye(f.reader(), key, back, why) || back != data) {
        why = "our pool file does not read back";
        return false;
    }
    if (rewrite)
        logf("IRIS: %s written again with compressed chunks (stale cache), %s, crc %08x", name,
             iris_any::chunks_note(pool).c_str(), iris_any::crc32(pool.data(), pool.size()));
    else
        logf("IRIS: made %s from stock map %016llx: %d blocks recoloured, %d kept, iris middle brightness %.4f, %s, crc %08x", name,
             (unsigned long long)stock_key, st.changed, st.kept, st.pivot, iris_any::chunks_note(pool).c_str(), iris_any::crc32(pool.data(), pool.size()));
    return true;
}


// Read the albedo of the exact variant being worn.
uint64_t albedo_of(uint32_t h, uint32_t v)
{
    uint64_t k = 0;
    cat::Lock lk(IRIS_AT(cat::RVA_LOCK));
    cat::Cat c;
    uintptr_t p = 0, sp = 0;
    int32_t n = 0, allocated = 0;
    if (lk.held && cat::read(c) && (p = cat::find(c, h)) && rd(p + 8, allocated) && rd(p + 0x0C, n) && rd(p + 0x10, sp) && sp)
        for (int32_t i = 0; i < n && i < allocated && i < 64 && !k; ++i) {
            uint32_t sv = 0;
            if (rd(sp + size_t(i) * iris_any::STATE, sv) && sv == v)
                rd(sp + size_t(i) * iris_any::STATE + 16, k);
        }
    return k;
}

// the place of a piece on the body, as the game's catalogue has it now (0: not in memory)
uint32_t place_of(uint32_t h)
{
    cat::Lock lk(IRIS_AT(cat::RVA_LOCK));
    cat::Cat c;
    uintptr_t e = 0;
    uint32_t place = 0;
    if (lk.held && cat::read(c) && (e = cat::find(c, h)))
        rd(e + 0x18, place);
    return place;
}
bool eye_slot(uint32_t h) { return place_of(h) == FACE_PLACE; }
// The first value of a property of a piece, inherited from its parent. 0: not in memory, or none.
uint32_t prop_of(uint32_t h, uint32_t want)
{
    cat::Lock lk(IRIS_AT(cat::RVA_LOCK));
    cat::Cat c;
    if (!lk.held || !cat::read(c))
        return 0;
    for (int depth = 0; depth < 4 && h; ++depth) {
        const uintptr_t e = cat::find(c, h);
        uintptr_t props = 0;
        uint16_t n = 0;
        uint32_t parent = 0;
        if (!e || !rd(e + 4, parent) || !rd(e + 0x30, props) || !rd(e + 0x38, n))
            return 0;
        for (uint32_t i = 0; props && i < std::min<uint32_t>(n, 64); ++i) {
            const uintptr_t pr = props + size_t(i) * 0x18;
            uint32_t key = 0, count = 0, v = 0;
            uintptr_t vals = 0;
            if (rd(pr, key) && key == want && rd(pr + 0x0C, count) && count && count < 1000 && rd(pr + 0x10, vals) && vals && rd(vals, v))
                return v;
        }
        h = parent;
    }
    return 0;
}
// The game's group of a piece: it tells body skin from hair, accessories and clothes (people::GROUP_...).
uint32_t group_of(uint32_t h) { return prop_of(h, 0x2d497cdb); }
// The skin layer (skin.hpp) a piece carries.
uint32_t layer_of(uint32_t h) { return prop_of(h, 0x37192355); }
struct Source {
    uint32_t item = 0, variant = 0;
    uint64_t map = 0;
    bool operator==(const Source&) const = default;
};
constexpr uint64_t TAG = 1ULL << 63;
constexpr uint32_t LUCIA_EYE=0x9b098d4e, BASE_EYE=0x44e21c90;
constexpr uint64_t LUCIA_MAP=0x429453b7a2eb9980ULL, JASON_MAP=0x242b967b64e4e425ULL;
// Only the ten validated diffuse maps from the supported 1.0.2.1 eye sample.
// A copied appearance must still use its own eye item and its live variant.
constexpr uint64_t stock_maps[] = {
    LUCIA_MAP, JASON_MAP, 0x047a0ccd9ec53d59ULL, 0x307eedd0f1687fbcULL,
    0x39e23c8d94a8e2a1ULL, 0x794f6d1c8c269f94ULL, 0x84a890b1c4906038ULL,
    0x8bd44f831a9c0af5ULL, 0xbee188857a5fbf11ULL, 0xf4840ef42714d070ULL
};
constexpr uintptr_t SETTER = 0x4f66840, INDEX_SETTER = 0x4f669b0;
template<class T> T at(uintptr_t a) {
    T out{};
    if (a >= 0x10000 && a < 0x7ffffffff000ULL) rd(a,out);
    return out;
}
uintptr_t ptr(uintptr_t p) { return at<uintptr_t>(p); }
// SETTER ends in gbuf_material_set_texture_index_q (INDEX_SETTER), which updates the
// descriptor storage. Accept it stock, or detoured the way the larp-loader runners place
// it (crates/larp-loader/src/detour.rs; Vodka 0.7.7 and 0.8.1 put heap_events.rs
// material_texture_set there, which runs the function and then feeds the runner's heap):
//   function  E9 <rel32 to the relay> CC, then the stock body unchanged
//   relay     FF 25 00000000 <hook>, the hook in the runner executable's own code
//   original  41 57 41 56 41 54 FF 25 00000000 <function+6>: the displaced prologue, then back
// The relay lies in a page the runner allocates near the game on every start, so the jump's
// displacement differs between runs and machines (#66, #89, #94): follow it, never match it.
// Any other patch or detour stays unsupported.
const char* renderer_why = "";
uint8_t renderer_seen[24]{};
bool renderer_ok() {
    static constexpr uint8_t prologue[] = {0x41,0x57,0x41,0x56,0x41,0x54};
    static constexpr uint8_t body[] = {0x56,0x57,0x53,0x48,0x83,0xec,0x48,0x48,0x8b,0x41,0x30,0x48,0x85,0xc0,0x74,0x6a,0x48,0x89};
    static constexpr uint8_t jump[] = {0xff,0x25,0,0,0,0};
    auto no = [](const char* why) { renderer_why = why; return false; };
    pool::probe_site = INDEX_SETTER;
    const uintptr_t fn = IRIS_AT(INDEX_SETTER);
    uint8_t* e = renderer_seen;
    memset(e, 0, sizeof renderer_seen);
    if (!safe_read(fn, e, sizeof renderer_seen)) return no("entry unreadable");
    if (memcmp(e + sizeof prologue, body, sizeof body)) return no("function body differs");
    if (!memcmp(e, prologue, sizeof prologue)) return true;
    if (e[0] != 0xe9 || e[5] != 0xcc) return no("entry patched, not a runner detour");
    int32_t rel = 0;
    memcpy(&rel, e + 1, sizeof rel);
    const uintptr_t relay = fn + 5 + static_cast<int64_t>(rel);
    uint8_t r[34]{};
    if (!safe_read(relay, r, sizeof r) || memcmp(r, jump, sizeof jump))
        return no("no runner relay at the jump");
    if (memcmp(r + 14, prologue, sizeof prologue) || memcmp(r + 20, jump, sizeof jump))
        return no("runner relay keeps no original");
    uintptr_t hook = 0, back = 0;
    memcpy(&hook, r + 6, sizeof hook);
    memcpy(&back, r + 26, sizeof back);
    if (back != fn + sizeof prologue) return no("runner original returns elsewhere");
    if (!face_display::local(hook, 1, true)) return no("hook outside the runner's code");
    return true;
}
const char* incompatible() {
    if (!pool::abi()) return "pool loader";
    if (!tex::abi()) return "texture lookup";
    if (!tex::bind_abi()) return "texture binding";
    if (!pool::sig(SETTER,{0x41,0x56,0x56,0x57,0x53,0x48,0x83,0xec,0x28,0x45,0x84,0xc0,0x0f,0x85,0x86,0x00,0x00,0x00,0x48,0x89,0xce})) return "material setter";
    if (!renderer_ok()) return "renderer";
    return nullptr;
}
bool abi_ok() {
    return !pool::g_fault && !incompatible();
}
struct Material {
    uintptr_t sh=0, par=0, desc=0, words=0, entry=0;
    uint32_t id=0;
    bool aliases(const Material& b) const {
        return sh==b.sh || par==b.par || desc==b.desc || words==b.words;
    }
};
bool inspect(uintptr_t row, Material& out) {
    auto mesh=ptr(row), sg=ptr(row+8);
    if (!mesh || !sg || !ptr(mesh+16) || sg==ptr(mesh+16) || at<uint16_t>(sg+24)!=1) return false;
    auto sh=ptr(ptr(sg+16)), par=ptr(sh+16), desc=ptr(sh+48), eff=ptr(ptr(sh)), defs=ptr(eff+80);
    unsigned vars=at<uint8_t>(eff+4), group=at<uint8_t>(eff);
    if (!sh || !par || !desc || !eff || !defs || vars>128 || group>16 || at<uint8_t>(eff+1)!=7) return false;
    unsigned matches=0;
    for (unsigned v=0; v<vars; ++v) {
        uintptr_t d=defs+16*v;
        if (at<uint32_t>(d)==0xc8e8c282 && at<uint16_t>(d+8)==4 && at<uint8_t>(d+12)==0) ++matches;
    }
    auto words=ptr(desc+16*group), map=ptr(eff+8), tagged=ptr(par+32);
    uint8_t index=0;
    uint32_t id=0;
    if (matches!=1 || !words || !map || !(tagged&TAG) || !rd(map+4,index) || index==0xff ||
        !rd(words+4*index,id)) return false;
    out={sh,par,desc,words,tagged & ~TAG,id};
    return true;
}
struct Eye {
    uintptr_t ped=0, dh=0;
    uintptr_t appearance=0, rows=0, groups[3]{};
    unsigned index=0;
    uint32_t tag=0,item=0;
    Material m[3]{};
    uintptr_t storage=0,slots=0;
    uint32_t stride=0,mask=0;
};
bool identity(uintptr_t p, Eye& eye) {
    RawPool raw{};
    if (!p || !rd(ptr(g_base+RVA_PED_POOL),raw) || !raw.storage || !raw.slots || raw.stride<0x40 ||
        raw.stride>0x4000 || raw.capacity>16384 || !raw.mask || p<raw.storage || (p-raw.storage)%raw.stride) return false;
    auto i=(p-raw.storage)/raw.stride;
    eye.storage=raw.storage; eye.slots=raw.slots; eye.stride=raw.stride; eye.mask=raw.mask;
    return i<raw.capacity && rd(raw.slots+4*i,eye.tag) && (eye.tag&raw.mask)==raw.mask;
}
bool scan(uintptr_t p, uint32_t item, Eye& out) {
    if (!item) return false;
    if (!identity(p,out)) return false;
    out.ped=p; out.item=item;
    out.dh=ptr(p+40);
    auto data=ptr(out.dh+0x150), list=ptr(data+32), rows=ptr(data+48);
    auto n=at<uint32_t>(data+28), nr=at<uint32_t>(data+44);
    if (!out.dh || !data || !list || !rows || n>128 || nr!=n ||
        n>at<uint32_t>(data+24) || nr>at<uint32_t>(data+40)) return false;
    unsigned found=0, i=0;
    for (unsigned j=0;j<n;++j)
        if (at<uint32_t>(list+272*j+16)==item) { ++found; i=j; }
    if (found!=1 || i>=nr) return false;
    out.appearance=data; out.rows=rows; out.index=i;
    for (unsigned k=0;k<3;++k) {
        out.groups[k]=ptr(rows+i*80+k*24+8);
        if (!inspect(rows+i*80+k*24,out.m[k])) return false;
        for (unsigned j=0;j<k;++j) if (out.m[k].aliases(out.m[j])) return false;
    }
    return true;
}
bool independent(const Eye& eye) {
    bool unique=true, seen=false;
    visit_ped_pool([&](const RawPool&,size_t,uint32_t tag,uintptr_t p,uint64_t) {
        if (!unique) return;
        if (p==eye.ped) { seen=tag==eye.tag; return; }
        auto dh=ptr(p+40);
        if (!dh) return;
        if (dh==eye.dh) {unique=false; return;}
        for (unsigned side:{0x150u,0x158u}) {
            auto data=ptr(dh+side), list=ptr(data+32);
            unsigned count=at<uint32_t>(data+28);
            if (!data || !list || !count || count>128 || count>at<uint32_t>(data+24)) continue;
            for (unsigned i=0;i<count;++i) {
                const uint32_t other=at<uint32_t>(list+272*i+16);
                if (other!=eye.item && at<uint32_t>(list+272*i+28)!=FACE_PLACE) continue;
                for (unsigned off:{48u,72u}) {
                    auto rows=ptr(data+off);
                    if (!rows || at<uint32_t>(data+off-4)<=i || at<uint32_t>(data+off-8)<=i) continue;
                    for (unsigned k=0;k<3;++k) {
                        Material m;
                        if (inspect(rows+i*(off==48?80:96)+k*24,m))
                            for (const auto& a:eye.m) if (a.aliases(m)) unique=false;
                    }
                }
            }
        }
    });
    return seen && unique;
}
bool same_owner(const Eye& a,const Eye& b) {
    if (a.item!=b.item || a.ped!=b.ped || a.tag!=b.tag || a.dh!=b.dh || a.storage!=b.storage ||
        a.slots!=b.slots || a.stride!=b.stride || a.mask!=b.mask) return false;
    return true;
}
bool same(const Eye& a,const Eye& b) {
    if (!same_owner(a,b)) return false;
    for (int i=0;i<3;++i) if (a.m[i].sh!=b.m[i].sh || a.m[i].par!=b.m[i].par) return false;
    return true;
}
bool new_drawing(const Eye& eye) {
    const auto dh=ptr(eye.ped+40);
    if (!dh || dh!=eye.dh || ptr(dh+0x150)!=eye.appearance) return true;
    auto rows=ptr(eye.appearance+48);
    if (!rows || rows!=eye.rows || at<uint32_t>(eye.appearance+44)<=eye.index) return true;
    for (unsigned k=0;k<3;++k)
        if (ptr(rows+eye.index*80+k*24+8)!=eye.groups[k]) return true;
    return false;
}
bool all(const Eye& a,uintptr_t entry) {
    return entry && a.m[0].entry==entry && a.m[1].entry==entry && a.m[2].entry==entry;
}
bool assign(const Material& m,uintptr_t from,uintptr_t to) {
    if (!from || !to || from==to || ptr(m.sh+16)!=m.par || ptr(m.par+32)!=(TAG|from)) return false;
    // The fifth argument is the stream entry. The engine owns both refcounts
    // and writes the descriptor for the shader, including its copy-on-write case.
    auto set=reinterpret_cast<void(*)(uintptr_t,uint32_t,uint32_t,uintptr_t,uintptr_t)>(IRIS_AT(SETTER));
    __try {
        set(m.sh,4,0,TAG|to,to);
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        pool::g_fault=true;
        logf("IRIS: material setter fault, stopping");
        return false;
    }
    return ptr(m.par+32)==(TAG|to);
}
uint64_t key_for(const Source& s, uint32_t rgb)
{
    const uint32_t salt = s.item == LUCIA_EYE ? 0u : uint32_t(s.map ^ (s.map >> 32));
    return iris_any::make_key(iris_any::item_hash(0xd058819f, s.item, s.variant, rgb), rgb, iris_any::RECIPE ^ salt);
}

// ---- The played Lucia's eyes: one colour, held until it is changed, she is dressed anew or a load comes
struct Tint {
    Source src{};
    Eye eye{};
    uint64_t key = 0;
    uintptr_t entry = 0, binding = 0, stock = 0;
    uint32_t epoch = 0;
    int rgb = -1;
    bool set = false;
    double start = 0, check = 0, missing_until = 0;
} t;
constexpr double REST = 0.2;
int want = -1;             // 0xRRGGBB; -1: her own eyes
double next_try = 0;       // when to look again after something was not ready
int tries = 0;
bool told = false;         // about this wish
std::string note;          // for the menu
bool load_seen = false;    // the hook that lets go of our texture before a load clears it is in
double quiet = 0;          // nothing is begun before this: a load is clearing the textures
void say(const std::string& s) { note = s; }
// ---- The other Lucias (the copy of her in the pause menu, the sleeping one): the same colour while it is on the played
// one. Each has an eye material of her own, drawn from the same stock texture; the same checks hold as for the played one,
// and the colour comes off them before ours is let go of.
struct Other {
    Eye eye{};
    uint64_t map = 0;     // the stock texture her eyes were drawn from (it need not be the played one's)
    uintptr_t stock = 0;
    double check = 0, since = 0;  // (the wall clock: the script tick's own stands still in the pause menu)
    bool on = false;
    std::string told;
};
std::vector<Other> others;
bool other_lives(const Other& o)
{
    Eye now{};
    return ped_live(o.eye.ped) && identity(o.eye.ped, now) && now.tag == o.eye.tag;
}
void others_off()  // before the texture goes: every one of them that still has it gets her own eyes back
{
    for (auto& o : others) {
        Eye now{};
        if (!o.on || pool::g_fault || !other_lives(o) || !scan(o.eye.ped, t.src.item, now))  // (as she is drawn now)
            continue;
        const uint64_t map = o.map ? o.map : t.src.map;
        const uintptr_t stock = o.map ? o.stock : t.stock;
        if (tex::read(map).entry != stock || tex::read(t.key).entry != t.entry || !independent(now) || !abi_ok())
            continue;
        for (const auto& m : now.m)
            if (m.entry == t.entry && !pool::g_fault)
                assign(m, t.entry, stock);
    }
    others.clear();
}
// For a Lucia who is not the played one. Memory reads decide everything: the copy in the pause menu has no handle a
// script could ask about. She has to wear the eye piece the played one wears. `now`: the wall clock, in seconds.
// This also runs from the overlay's thread while the script tick stands still (the pause menu), so the material is only
// touched once her eyes have been the same for a moment: a drawing that is still being built is left alone. The game's
// own setter takes its lock for the texture's references.
void follow(uintptr_t ped, double now)
{
    if (!t.set || pool::g_fault || !ped || ped == t.eye.ped)
        return;
    std::erase_if(others, [](const Other& o) { return !other_lives(o); });
    Eye live{};
    if (!identity(ped, live))
        return;
    auto it = std::find_if(others.begin(), others.end(), [&](const Other& o) { return o.eye.ped == ped && o.eye.tag == live.tag; });
    if (it == others.end()) {
        if (others.size() >= 8)
            return;
        Other o;
        o.eye.ped = ped, o.eye.tag = live.tag;
        others.push_back(o), it = others.end() - 1;
    }
    if (now < it->check)
        return;
    it->check = now + 0.05;
    const auto tell = [&](const char* what) {
        if (it->told != what)
            it->told = what, logf("eyes: another %s (%p): %s", rule::who->name, reinterpret_cast<void*>(ped), what);
    };
    if (!scan(ped, t.src.item, live)) {
        it->since = 0;
        return tell("her eyes are not drawn yet, or they are another piece");
    }
    if (!it->since || !same(it->eye, live))
        it->since = now;
    it->eye = live;
    if (all(live, t.entry)) {  // on already (ours, or the game copied the played one's material)
        it->on = true;
        return tell("the colour is on her too");
    }
    it->on = false, it->map = 0, it->stock = 0;
    if (!live.m[0].entry || !all(live, live.m[0].entry))
        return tell("not coloured: her eyes are being drawn anew");
    for (const auto key : stock_maps) {  // which of the game's eye textures hers is: never guessed
        if (pool::g_fault)
            return;
        if (const auto s = tex::read(key); s.entry == live.m[0].entry && s.ready()) {
            if (it->map)
                return tell("not coloured: two textures answer for her eyes");
            it->map = key, it->stock = s.entry;
        }
    }
    if (!it->map) {
        char why[96];
        snprintf(why, sizeof why, "not coloured: her eyes are drawn from a texture that is not one of the known ones (%p)", reinterpret_cast<void*>(live.m[0].entry));
        return tell(why);
    }
    const auto x = tex::read(t.key);
    if (x.entry != t.entry || !x.ready() || !abi_ok())
        return tell("not coloured: the texture is not ready");
    if (!independent(live))
        return tell("not coloured: her eye material is shared with somebody");
    if (now - it->since < 0.15)
        return;  // (her drawing may still be on its way)
    it->on = true;  // from here on she may hold it: others_off() looks at what she really has
    for (auto& m : live.m)
        if (!assign(m, it->stock, t.entry))
            return tell("not coloured: the material did not take it");
    Eye after{};
    if (!scan(ped, t.src.item, after) || !same(live, after) || !all(after, t.entry))
        return tell("not coloured: the material did not keep it");
    tell(it->map == t.src.map ? "the colour is on her too" : "the colour is on her too (her eyes were drawn from another of the game's textures)");
}
// Every Lucia but the played one, found in the game's list of people. Nothing is done unless a colour is on; then one
// pass of plain memory reads every `every` seconds (4 a second in play, 20 a second in the pause menu, where the copy
// should not show her own eyes for long and nothing else of ours runs).
double follow_next = 0;  // (one person's)
void follow_all(double now, double every)
{
    double& next = follow_next;
    if (!t.set || pool::g_fault || (now >= next - 1 && now < next))
        return;
    next = now + every;
    for (const uintptr_t p : live_peds())
        if (p != t.eye.ped && side_of(p) == g_side)
            follow(p, now);
}
void drop_refs()
{
    if (t.binding)
        tex::unbind(t.binding);
    if (t.entry)
        tex::unwarm(t.entry);
    t = {};
}
void reset()  // her own eyes back, where the material is still the one we changed
{
    if (!t.entry)
        return;
    others_off();
    if (t.set && !pool::g_fault && ped_live(t.eye.ped)) {
        Eye now{};
        const char* why = !scan(t.eye.ped, t.src.item, now) ? "the eye piece is not on any more" : !same(t.eye, now) ? "the eyes were drawn anew" :
                          tex::read(t.src.map).entry != t.stock ? "the game's texture is another" : tex::read(t.key).entry != t.entry ? "our texture is another" :
                          !independent(now) ? "the material is shared" : !abi_ok() ? "the setter is not known" : nullptr;
        int back = 0;
        if (!why)
            for (const auto& m : now.m)
                if (m.entry == t.entry && !pool::g_fault)
                    back += assign(m, t.entry, t.stock);
        logf("eyes: #%06x comes off %p: %d of 3 materials given back%s%s", t.rgb, reinterpret_cast<void*>(t.eye.ped), back, why ? " - " : "", why ? why : "");
    }
    drop_refs();
}
void wish(int rgb)  // a new colour, or -1
{
    // a colour is made when the bar has rested a moment: the ones passed through on the way are not worth a pool each
    if (rgb != want)
        logf("eyes: %s is wanted for %s", rgb < 0 ? "the person's own" : ("#" + [&] { char b[8]; snprintf(b, sizeof b, "%06x", rgb & 0xffffff); return std::string(b); }()).c_str(), rule::who->name);
    want = rgb, next_try = rgb >= 0 ? g_now + REST : 0, tries = 0, told = false;
}
void again(double in) { next_try = g_now + in, tries = 0; }  // she was dressed or loaded: look anew
bool refuse(const char* code, const std::string& message, bool final = false)
{
    ++tries;
    next_try = g_now + (final || tries > 8 ? 1e9 : tries < 4 ? 0.7 : 3.0);
    if (!told || final) {
        logf("eyes: #%06x not yet: %s", want, code);
        told = true;
    }
    say(message);
    return false;
}
// The stock texture behind her eye, known by what is drawn: never guessed.
Source source_for(uintptr_t ped, const Item& worn, Eye& eye)
{
    if (!scan(ped, worn.h, eye) || !all(eye, eye.m[0].entry))
        return {};
    uint64_t match = 0;
    for (const auto key : stock_maps) {
        if (pool::g_fault)
            return {};
        const auto x = tex::read(key);
        if (x.entry != eye.m[0].entry || !x.ready())
            continue;
        if (match)
            return {};
        match = key;
    }
    return match ? Source{worn.h, worn.v, match} : Source{};
}
bool begin(uintptr_t ped, const Item& worn, uint32_t epoch)
{
    if (pool::g_fault)
        return refuse("an engine fault earlier", "Eye colour is off until the game is restarted.", true);
    if (!load_seen)  // the game stops itself when a load finds a texture still in use
        return refuse("a load could not be noticed in time", "Eye colour is off: it would crash the game at a load.", true);
    if (const char* why = incompatible())
        return refuse(why, "Eye colour does not work with this game or renderer version.", true);
    if (worn.v != BASE_EYE && worn.v != 0x6fa34840 && worn.v != 0xb8ccc339)
        return refuse("an eye variant nobody has checked", "These eyes cannot be coloured.", true);
    Eye eye{};
    const Source src = source_for(ped, worn, eye);
    if (!src.map)
        return refuse("the eye is not drawn yet, or its texture is not one of the ten known ones",
                      tries > 6 ? "These eyes cannot be coloured." : rule::who->man ? "Waiting for his eyes to load..." : "Waiting for her eyes to load...");
    if (!independent(eye))
        return refuse("her eye material is shared with somebody", rule::who->man ? "His eyes are shared with somebody near. It is tried again." : "Her eyes are shared with somebody near. It is tried again.");
    const auto stock = tex::read(src.map);
    if (!stock.ready() || !all(eye, stock.entry))
        return refuse("the stock texture is not in", rule::who->man ? "Waiting for his eyes to load..." : "Waiting for her eyes to load...");
    const uint64_t key = key_for(src, uint32_t(want));
    const bool mounted = pool::resolves(key);
    // Every colour takes a place in the game's table. The place of the colour before is given back first, the way the
    // game does it at a load, so the colours never run out and the table holds one of ours. Nothing of ours may be in
    // use then: her eyes are her own at this point, and the last picture is given a moment to leave.
    if (!mounted && pool::g_mounts >= 1 && !iris_elsewhere()) {  // (the other one's colour is a place of ours too: it stays)
        static double since = 0;
        static std::string last;
        if (!since)
            since = g_now;
        bool leaving = false;
        for (const auto k : pool::g_keys)
            if (const auto x = tex::read(k); x.slot || !x.idle())
                leaving = true;
        std::string no;
        const std::vector<uint64_t> old = pool::g_keys;
        const int r = leaving ? 0 : pool::recycle(no);
        if (r == 1)  // their files go too: a colour is made anew in a moment when it is wanted again
            for (const auto k : old) {
                char name[40];
                snprintf(name, sizeof name, "%016llx.ttpf", (unsigned long long)k);
                std::error_code ec;
                std::filesystem::remove(g_dir / L"eyes" / name, ec);
            }
        if (r < 0)
            return refuse("an engine fault while giving places back", "Eye colour is off until the game is restarted.", true);
        if (!r && (leaving || no == "the game is streaming" || no == "the game began streaming") && g_now - since < 3) {
            next_try = g_now + 0.1;
            say("Loading the colour...");
            return false;
        }
        if (!r && (leaving ? "a picture of ours did not leave" : no) != last)
            last = leaving ? "a picture of ours did not leave" : no, logf("eyes: places not given back this time: %s", last.c_str());
        since = 0;
    }
    std::filesystem::path file;
    std::string why;
    if (pool::g_fault || !own_pool(src.map, uint32_t(want), key, file, why, mounted) ||
        (!mounted && (narrow(file).empty() || pool::mount(narrow(file), key, why) != 1)) || !pool::resolves(key) || pool::g_fault)
        return refuse(why.empty() ? "the texture file" : why.c_str(), why.empty() ? "The colour could not be loaded." : "Not loaded: " + why, true);
    t.src = src, t.eye = eye, t.stock = stock.entry, t.key = key, t.epoch = epoch, t.rgb = want, t.start = g_now;
    if (tex::warm(key, t.entry) != 1 || tex::bind(key, t.binding) != 1) {
        drop_refs();
        return refuse("no reference to the texture", "The colour could not be loaded.");
    }
    say("Loading the colour...");
    return true;
}
void step(uintptr_t ped, uint32_t epoch)
{
    if (g_now < t.check && (!t.set || !new_drawing(t.eye)))
        return;
    t.check = g_now + (t.set ? 0.5 : 0.1);
    if (ped != t.eye.ped || epoch != t.epoch || pool::g_fault || t.rgb != want) {
        reset();
        next_try = std::min(next_try, g_now + 0.3);
        return;
    }
    Eye live{};
    const bool drawn = scan(ped, t.src.item, live);
    // a new drawing of her comes in stages: wait a moment, touch nothing meanwhile
    if (!drawn || (t.set && !same(t.eye, live) && same_owner(t.eye, live) && !all(live, t.stock) && !all(live, t.entry))) {
        if (t.set && live.ped && same_owner(t.eye, live)) {
            if (!t.missing_until)
                t.missing_until = g_now + 1.0;
            if (g_now < t.missing_until) {
                t.check = g_now + 0.04;
                return;
            }
        }
        reset();
        again(0.5);
        return;
    }
    t.missing_until = 0;
    if (!same(t.eye, live)) {  // the game built her eyes anew: the colour goes on again, nothing is loaded twice
        if (!t.set || !same_owner(t.eye, live) || (!all(live, t.stock) && !all(live, t.entry)) || tex::read(t.key).entry != t.entry || tex::read(t.src.map).entry != t.stock ||
            pool::g_fault || !independent(live) || !abi_ok()) {
            reset();
            again(0.5);
            return;
        }
        t.eye = live;
        logf("eyes: drawn anew on %p, %s", reinterpret_cast<void*>(ped), all(live, t.entry) ? "with our colour" : "with the game's: ours goes on again");
        if (all(live, t.entry))
            return;
        t.set = false, t.start = g_now;
    }
    if (t.set) {
        t.eye = live;
        if (!all(live, t.entry))
            reset(), again(0.5);
        return;
    }
    const auto x = tex::read(t.key);
    if (x.entry == t.entry && x.ready() && x.mip_c == 4 && x.mip_e == 4 && !x.moves_a && !x.moves_b) {
        bool ok = all(live, t.stock) && tex::read(t.src.map).entry == t.stock && independent(live) && !pool::g_fault && abi_ok();
        if (ok) {
            t.set = true;
            for (auto& m : live.m)
                if (!assign(m, t.stock, t.entry)) {
                    ok = false;
                    break;
                }
        }
        Eye now{};
        ok = ok && scan(ped, t.src.item, now) && same(t.eye, now) && all(now, t.entry);
        if (!ok) {
            reset();
            refuse("the material did not take it", "The colour did not stay. It is tried again.");
            return;
        }
        if (!told || tries)
            logf("eyes: #%06x is on %s (piece %08x, %p; shader's textures %08x %08x %08x > %08x %08x %08x)", t.rgb, rule::who->man ? "him" : "her", t.src.item, reinterpret_cast<void*>(ped),
                 live.m[0].id, live.m[1].id, live.m[2].id, now.m[0].id, now.m[1].id, now.m[2].id);
        told = true, tries = 0;
        say("");
    } else if (g_now - t.start > 5) {
        logf("eyes: %s", tex::text(x).c_str());
        reset();
        refuse("the texture did not come in", "The colour did not load. It is tried again.");
    }
}
// On the tick. `worn`: the eye piece she has on (h 0: none seen).
void tick(uintptr_t ped, const Item& worn, uint32_t epoch, bool hands_off)
{
    if (hands_off || !ped)
        return;  // a load drops the material with everything else: step() notices by the epoch
    if (t.entry) {
        if (worn.h && worn.h != t.src.item) {
            reset();
            again(0.5);
        } else
            step(ped, epoch);
        return;
    }
    if (want >= 0 && worn.h && g_now >= next_try && g_now >= quiet)
        begin(ped, worn, epoch);
}
// ---- Jason's own eyes piece names a preset for each eye, the only piece of the game's 19830 that does. When a person's skin
// is put together (game+0x27BEDF0) the presets are looked up by these two properties of what he wears, and such eyes are drawn
// from the preset: the piece's own texture, the one coloured here, never shows. No preset is what everybody else has. So
// while a colour is wanted for him the two properties count as empty, and his skin is put together anew after each change.
namespace preset {
constexpr uint32_t PIECE = 0x90355d25, PROPS[2] = {0xc5984846, 0x60a7ec66};
uint32_t had[2]{};     // how many values each had: put back as they were
bool hidden = false, owed = false;
double next = 0, busy = 0;  // busy: the pass over the people goes on till then, though nothing of his is changed any more
bool seh_count(uintptr_t at, uint32_t v)
{
    __try {
        InterlockedExchange(reinterpret_cast<volatile LONG*>(at), static_cast<LONG>(v));
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
// The piece's record: its two properties emptied, or given back. How many changed; -1: not readable or not writable.
int put(uintptr_t record, bool hide)
{
    uintptr_t props = 0;
    uint16_t n = 0;
    if (!record || !rd(record + 0x30, props) || !rd(record + 0x38, n) || !props)
        return -1;
    int changed = 0;
    for (uint32_t i = 0; i < std::min<uint32_t>(n, 64); ++i) {
        const uintptr_t pr = props + size_t(i) * 0x18;
        uint32_t key = 0, count = 0;
        if (!rd(pr, key) || !rd(pr + 0x0C, count))
            return -1;
        for (int k = 0; k < 2; ++k) {
            if (key != PROPS[k] || (hide ? !count || count > 8 : count || !had[k]))
                continue;
            if (hide)
                had[k] = count;
            if (!seh_count(pr + 0x0C, hide ? 0 : had[k]))
                return -1;
            ++changed;
        }
    }
    return changed;
}
int set(bool hide)
{
    if (!g_base || !pool::abi())
        return -1;
    cat::Lock lk(IRIS_AT(cat::RVA_LOCK));
    cat::Cat c;
    return lk.held && cat::read(c) ? put(cat::find(c, PIECE), hide) : -1;
}
void tick()  // Jason's side. The game may read its catalogue anew: looked at once a second while a colour is on.
{
    const bool hide = want >= 0;
    if ((!hide && !hidden) || g_now < next)
        return;
    next = g_now + 1;
    const int n = set(hide);
    if (n < 0)
        return;
    hidden = hide;
    if (n) {
        owed = true, busy = g_now + 3;
        logf("eyes: Jason's own eyes piece %s", hide ? "draws from its texture now, not from the game's preset" : "has the game's preset again");
    }
}
}  // namespace preset
}  // namespace iris
