// Bounce: Lucia's breast and butt bones follow her body on a damped spring. Each time the game poses her skeleton, the
// bone's place given by the animation is the spring's target; the bone lags behind it and swings back. The offset is written
// on top of the game's own value, so animations and body sliders keep working. 0: the game's own motion.
// The jump at the pose routine goes in with a bounce, or with proportions of ours: shapes_while_paused() needs it.
// Only the played character is touched, and only when that is Lucia. From Modmee 0.41.1's jiggle.inc and posehook.inc
// (the spring, the stub after the pose routine, the skeleton's layout: KLVS and Z-ROX). Included inside soulswapper.cpp.
// SPDX-License-Identifier: GPL-3.0-or-later
namespace jiggle {
inline const Site S_SKEL_UPDATE{0x04DA4DB0, {0x56, 0x57, 0x48, 0x83, 0xec, 0x28, 0x8b, 0x81, 0xd4, 0x01, 0x00, 0x00, 0x85, 0xc0, 0x7e, 0x4a}};
inline const Site S_SKEL_POSE{0x04DA5740, {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x81, 0xec, 0x28, 0x01, 0x00, 0x00}};
inline const Site S_BONE_ID_TO_IDX{0x000746E0, {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xec, 0x38}};

enum { BREAST, BUTT, SOFT, SETTLE, N };
constexpr const char* NAMES[N] = {"Breast bounce", "Butt bounce", "Bounce softness", "Bounce settling"};
constexpr int MAX[N] = {200, 200, 100, 100}, DEF[N] = {0, 0, 50, 50};  // per cent; 100 is the spring's own swing
std::atomic<int> g_amount[N]{{0}, {0}, {50}, {50}};
std::atomic<bool> g_dirty{true};
std::string g_note;  // for the menu: why it is not on
constexpr float MAX_OFF = 0.05f;  // metres a bone may leave its place
constexpr const char* BONES[2][2] = {{"sec_l_full_breast", "sec_r_full_breast"}, {"bm_l_butt", "bm_r_butt"}};

void set(int i, int v)
{
    if (i < 0 || i >= N)
        return;
    v = std::clamp(v, 0, MAX[i]);
    if (g_amount[i].exchange(v) != v)
        g_dirty.store(true);
}
bool any() { return g_amount[BREAST].load() > 0 || g_amount[BUTT].load() > 0; }

struct Ent {
    int slot = -1, pslot = -1, grp = 0;
    float bt[3] = {}, lt[3] = {}, x[3] = {}, v[3] = {};
    bool seen = false, init = false;
};
struct Set {
    uintptr_t skel = 0;
    int n = 0, slots = 0;
    float amt[2] = {}, k = 0, c = 0;
    int64_t last = 0;
    Ent e[4];
};
Set g_sets[2];
std::atomic<Set*> g_live{nullptr};
std::atomic<uint32_t> g_hits{0}, g_faults{0};
std::atomic<int> g_peak{0};  // largest offset written, in 1/100 mm
Hook* g_pose = nullptr;

inline void qrot(const float* q, const float* v, float* o)
{
    const float tx = 2 * (q[1] * v[2] - q[2] * v[1]), ty = 2 * (q[2] * v[0] - q[0] * v[2]), tz = 2 * (q[0] * v[1] - q[1] * v[0]);
    const float x = v[0] + q[3] * tx + (q[1] * tz - q[2] * ty);
    const float y = v[1] + q[3] * ty + (q[2] * tx - q[0] * tz);
    const float z = v[2] + q[3] * tz + (q[0] * ty - q[1] * tx);
    o[0] = x, o[1] = y, o[2] = z;
}
// A pose can update one axis and reuse our output on the others: each untouched axis stays on its unmodified base.
bool pose_base(bool seen, const float* now, const float* last, float* base)
{
    for (int i = 0; i < 3; ++i)
        if (!std::isfinite(now[i]))
            return false;
    for (int i = 0; i < 3; ++i)
        if (!seen || now[i] != last[i])
            base[i] = now[i];
    return true;
}
// Called after the game posed a skeleton, on whatever thread did it.
void pose(uintptr_t skel)
{
    Set* S = g_live.load(std::memory_order_acquire);
    if (!S || S->skel != skel)
        return;
    const uintptr_t buf = *reinterpret_cast<uintptr_t*>(skel);
    const int n = *reinterpret_cast<int32_t*>(skel + 0x1D8);
    if (!buf || n != S->slots)
        return;
    static double qpf = 0;
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    if (qpf == 0) {
        LARGE_INTEGER f;
        QueryPerformanceFrequency(&f);
        qpf = static_cast<double>(f.QuadPart);
    }
    double dt = S->last ? static_cast<double>(now.QuadPart - S->last) / qpf : 0;
    const bool fresh = dt <= 0 || dt > 0.25;  // first pass, or the game stood still (pause, loading): start from rest
    const bool again = !fresh && dt < 0.002;  // a second pass in the same frame: the same offset goes on again, no time passes
    if (!again)
        S->last = now.QuadPart;
    dt = again ? 0 : std::min(dt, 1.0 / 30);
    const auto upd = reinterpret_cast<void (*)(uintptr_t)>(g_base + S_SKEL_UPDATE.rva);
    upd(skel);  // the object-space transforms of this pose (the parents' places are read from them)
    bool wrote = false;
    for (int i = 0; i < S->n; ++i) {
        Ent& e = S->e[i];
        if (e.slot < 0 || e.slot >= n || e.pslot < 0 || e.pslot >= n)
            continue;
        float* d = reinterpret_cast<float*>(buf + static_cast<size_t>(e.slot) * 48);
        const float* P = reinterpret_cast<const float*>(buf + static_cast<size_t>(n + 1 + e.pslot) * 48);
        if (!pose_base(e.seen, d + 4, e.lt, e.bt))
            continue;
        const float sv[3] = {e.bt[0] * P[8], e.bt[1] * P[9], e.bt[2] * P[10]};
        float r[3];
        qrot(P, sv, r);
        const float pt[3] = {P[4] + r[0], P[5] + r[1], P[6] + r[2]};
        if (!std::isfinite(pt[0] + pt[1] + pt[2]))
            continue;
        const float dx = e.x[0] - pt[0], dy = e.x[1] - pt[1], dz = e.x[2] - pt[2];
        if (fresh || !e.init || dx * dx + dy * dy + dz * dz > 0.3f * 0.3f) {
            memcpy(e.x, pt, 12);
            e.v[0] = e.v[1] = e.v[2] = 0;
            e.init = true;
        }
        const int steps = again ? 0 : std::max(1, static_cast<int>(std::ceil(dt * 240.0)));
        const float h = steps ? static_cast<float>(dt / steps) : 0.f;
        for (int s = 0; s < steps; ++s)
            for (int a = 0; a < 3; ++a) {
                e.v[a] += (-S->k * (e.x[a] - pt[a]) - S->c * e.v[a]) * h;
                e.x[a] += e.v[a] * h;
            }
        float off[3] = {(e.x[0] - pt[0]) * S->amt[e.grp], (e.x[1] - pt[1]) * S->amt[e.grp], (e.x[2] - pt[2]) * S->amt[e.grp]};
        float len = std::sqrt(off[0] * off[0] + off[1] * off[1] + off[2] * off[2]);
        if (!std::isfinite(len)) {
            e.init = false;
            continue;
        }
        if (len > MAX_OFF) {
            for (float& o : off)
                o *= MAX_OFF / len;
            len = MAX_OFF;
        }
        const float qc[4] = {-P[0], -P[1], -P[2], P[3]};
        float lo[3];
        qrot(qc, off, lo);
        for (int a = 0; a < 3; ++a)
            lo[a] = std::fabs(P[8 + a]) > 1e-3f ? lo[a] / P[8 + a] : 0.f;
        const float nt[3] = {e.bt[0] + lo[0], e.bt[1] + lo[1], e.bt[2] + lo[2]};
        if (!std::isfinite(nt[0] + nt[1] + nt[2]))
            continue;
        d[4] = nt[0], d[5] = nt[1], d[6] = nt[2];
        memcpy(e.lt, nt, 12);
        e.seen = true;
        wrote = true;
        const int um = static_cast<int>(len * 100000.f);
        if (um > g_peak.load(std::memory_order_relaxed))
            g_peak.store(um, std::memory_order_relaxed);
    }
    if (wrote)
        upd(skel);
    g_hits.fetch_add(1, std::memory_order_relaxed);
}
void pose_cb(uintptr_t skel)
{
    __try {
        pose(skel);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_live.store(nullptr, std::memory_order_release);
        g_faults.fetch_add(1, std::memory_order_relaxed);
    }
    shapes_while_paused();
}

// The stub for a routine we come after: it runs the routine, then calls us with the routine's first argument (the skeleton),
// and returns what the routine returned. (hook.hpp's own stub calls us before the routine.)
void build_after(Hook* h, uintptr_t target, size_t length)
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
    emit(p, {0x53, 0x56, 0x48, 0x83, 0xEC, 0x28, 0x48, 0x89, 0xCB});  // push rbx; push rsi; sub rsp,28h; mov rbx,rcx
    emit(p, {0xFF, 0x15});                                            // call [tramp]
    rel32(p, &h->tramp);
    emit(p, {0x48, 0x89, 0xC6, 0xF0, 0xFF, 0x05});  // mov rsi,rax; lock inc [busy]
    rel32(p, &h->busy);
    emit(p, {0x48, 0x8B, 0x05});  // mov rax,[cb]
    rel32(p, &h->cb);
    emit(p, {0x48, 0x85, 0xC0, 0x74, 0x05, 0x48, 0x89, 0xD9, 0xFF, 0xD0});  // test rax,rax; jz +5; mov rcx,rbx; call rax
    emit(p, {0xF0, 0xFF, 0x0D});                                            // lock dec [busy]
    rel32(p, &h->busy);
    emit(p, {0x48, 0x89, 0xF0, 0x48, 0x83, 0xC4, 0x28, 0x5E, 0x5B, 0xC3});  // mov rax,rsi; add rsp,28h; pop rsi; pop rbx; ret
    const uint8_t uw[12] = {0x01, 0x06, 0x03, 0x00, 0x06, 0x42, 0x02, 0x60, 0x01, 0x30, 0x00, 0x00};
    memcpy(h->unwind, uw, sizeof uw);
    const auto base = reinterpret_cast<uintptr_t>(h);
    h->rf.BeginAddress = static_cast<DWORD>(reinterpret_cast<uintptr_t>(h->stub) - base);
    h->rf.EndAddress = static_cast<DWORD>(reinterpret_cast<uintptr_t>(p) - base);
    h->rf.UnwindData = static_cast<DWORD>(reinterpret_cast<uintptr_t>(h->unwind) - base);
}

// The jump after the pose routine, once. Why not, if it cannot be.
std::string pose_hook()
{
    if (!g_pose || !g_pose->installed)
        if (const std::string why = hook_put(g_pose, S_SKEL_POSE, "SOULSWAPPER_POSE", &build_after); !why.empty())
            return why;
    InterlockedExchangePointer(&g_pose->cb, reinterpret_cast<void*>(&pose_cb));
    return {};
}

// ---- Her skeleton
struct Skel {
    uintptr_t obj = 0, buf = 0;
    int n = 0;  // posed slots
    uint32_t count = 0, n0 = 0, parts = 0;
    uintptr_t slot_tab() const { return buf + size_t(2 * n + 1) * 48; }
};
bool in_image(uintptr_t a)
{
    static uintptr_t size = 0;
    if (!size) {
        int32_t at = 0;
        uint32_t s = 0;
        if (rd(g_base + 0x3C, at) && at > 0 && at < 0x1000 && rd(g_base + at + 80, s))
            size = s;
    }
    return size && a >= g_base && a < g_base + size;
}
uintptr_t call_getter(uintptr_t fn, uintptr_t ctx)
{
    __try {
        return reinterpret_cast<uintptr_t (*)(uintptr_t)>(fn)(ctx);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}
bool open(uintptr_t ent, Skel& s)
{
    s = {};
    uintptr_t vt = 0, fn = 0;
    if (!ent || !rd(ent, vt) || !in_image(vt) || !rd(vt + 0xA8, fn) || !in_image(fn))
        return false;
    const uintptr_t obj = call_getter(fn, ent);
    int32_t n = 0;
    if (obj < 0x10000 || !rd(obj, s.buf) || !rd(obj + 0x14, s.parts) || !rd(obj + 0x1D0, s.n0) || !rd(obj + 0x1D4, s.count) || !rd(obj + 0x1D8, n))
        return false;
    if (n <= 0 || n > 2048 || s.count == 0 || s.count > 4096 || s.parts == 0 || s.parts > 48 || s.n0 > s.count)
        return false;
    s.n = n;
    uint8_t probe = 0;  // the whole of what the pose pass reads and writes: both ends
    if (!rd(s.buf, probe) || !rd(s.buf + size_t(2 * n + 1) * 48 + size_t(s.count) * 4 - 1, probe))
        return false;
    s.obj = obj;
    return true;
}
int bone_idx(uintptr_t skel, uint32_t id)
{
    int ix = -1;
    __try {
        if (!reinterpret_cast<bool (*)(uintptr_t, uint32_t, int*)>(g_base + S_BONE_ID_TO_IDX.rva)(skel, id, &ix))
            ix = -1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        ix = -1;
    }
    return ix;
}
int parent_of(const Skel& s, int i)
{
    int16_t parent = -1;
    if (i < static_cast<int>(s.n0)) {
        uintptr_t sd = 0, par0 = 0;
        if (rd(s.obj + 0x18, sd) && sd > 0x10000 && rd(sd + 0x40, par0) && par0 > 0x10000)
            rd(par0 + size_t(i) * 2, parent);
    } else {
        uintptr_t par1 = 0;
        if (rd(s.obj + 0x198, par1) && par1 > 0x10000)
            rd(par1 + size_t(i - s.n0) * 2, parent);
    }
    return parent;
}

double g_proof_at = 0;
uint32_t g_proof_hits = 0;
void off(const char* why)
{
    if (g_live.exchange(nullptr, std::memory_order_acq_rel) && why)  // the game writes its own values again on the next pose
        logf("bounce: off - %s", why);
}
void bind(const Skel& s, bool say)
{
    Set* live = g_live.load();
    Set* S = live == &g_sets[0] ? &g_sets[1] : &g_sets[0];
    *S = {};
    S->skel = s.obj, S->slots = s.n;
    const float v[N] = {g_amount[0].load() / 100.f, g_amount[1].load() / 100.f, g_amount[2].load() / 100.f, g_amount[3].load() / 100.f};
    S->amt[0] = std::clamp(v[BREAST], 0.f, 2.f), S->amt[1] = std::clamp(v[BUTT], 0.f, 2.f);
    const float hz = 6.0f - 3.5f * std::clamp(v[SOFT], 0.f, 1.f);       // soft: a slower swing
    const float zeta = 0.45f - 0.37f * std::clamp(v[SETTLE], 0.f, 1.f);  // settling 0: stops at once, 1: swings on
    const float w = 6.2831853f * hz;
    S->k = w * w, S->c = 2.f * zeta * w;
    int missing = 0;
    const auto slot_of = [&](int b) {
        int16_t slot = -1;
        if (b < 0 || b >= static_cast<int>(s.count) || !rd(s.slot_tab() + size_t(b) * 2, slot) || slot < 0 || slot >= s.n)
            return -1;
        return static_cast<int>(slot);
    };
    for (int g = 0; g < 2; ++g)
        for (int k = 0; k < 2; ++k) {
            if (S->amt[g] <= 0)
                continue;
            const int b = bone_idx(s.obj, vise::game::joaat32(BONES[g][k]));
            const int sl = slot_of(b), ps = b >= 0 ? slot_of(parent_of(s, b)) : -1;
            if (sl < 0 || ps < 0) {
                ++missing;
                continue;
            }
            Ent& e = S->e[S->n++];
            e.slot = sl, e.pslot = ps, e.grp = g;
            if (live && live->skel == S->skel)  // keep what is known about the game's own values, and the swing
                for (int i = 0; i < live->n; ++i)
                    if (live->e[i].slot == sl)
                        e = live->e[i], e.grp = g;
        }
    S->last = 0;
    g_live.store(S, std::memory_order_release);
    if (!g_pose || !g_pose->installed) {
        if (!site_ok(S_SKEL_UPDATE) || !site_ok(S_BONE_ID_TO_IDX)) {
            g_note = "Bounce: this game build's routines are not the ones known.";
            return off("the skeleton routines are not what this build expects");
        }
        if (const std::string why = pose_hook(); !why.empty()) {
            g_note = "Bounce cannot go on: " + why + ".";
            logf("bounce: cannot be applied - %s", why.c_str());
            return off(nullptr);
        }
        logf("bounce: the jump after the game's pose routine is in");
    }
    InterlockedExchangePointer(&g_pose->cb, reinterpret_cast<void*>(&pose_cb));
    g_note = S->n ? "" : "Bounce: her body has no such bones yet.";
    if (say) {
        logf("bounce: on skeleton %p - %d bones on springs (%d not on this body), breast %.2f butt %.2f, %.1f swings a second, damping %.2f", reinterpret_cast<void*>(s.obj), S->n, missing,
             S->amt[0], S->amt[1], hz, zeta);
        g_proof_at = g_now + 3.0, g_proof_hits = g_hits.load(), g_peak.store(0);
    }
}
void tick(bool hands_off)
{
    static uintptr_t last_skel = 0;
    static double next_look = 0;
    static bool gave_up = false;
    if (g_faults.load() >= 3) {
        if (!gave_up)
            gave_up = true, g_note = "Bounce stopped itself after 3 faults. It stays off until the game is restarted.", logf("bounce: 3 faults - off for this session");
        return;
    }
    const uintptr_t pp = player_ptr();
    if (!any() || hands_off || !pp || !is_lucia(pp)) {
        if (!any() && g_live.load())
            g_note.clear();
        off(!any() ? "the game's own motion" : nullptr);
        g_dirty.store(any());
        return;
    }
    Set* live = g_live.load();
    bool again = g_dirty.load();
    Skel s;
    if (again || g_now >= next_look) {  // bones can finish loading without a change of skeleton or slot count
        next_look = g_now + 1.0;
        if (!open(pp, s))
            return;
        if (!live || !live->n || s.obj != last_skel || live->slots != s.n)
            again = true;
        last_skel = s.obj;
    }
    if (again) {
        const bool say = g_dirty.exchange(false) || !live;
        bind(s, say);
    }
    if (g_proof_at > 0 && g_now >= g_proof_at) {
        g_proof_at = 0;
        logf("bounce: %u pose passes in the last 3 seconds, largest swing written %.1f mm%s", g_hits.load() - g_proof_hits, g_peak.load() / 100.f, g_faults.load() ? " - a fault stopped it once" : "");
    }
}
// Before this DLL goes: the springs stop, and no thread is left inside us.
void stop()
{
    if (g_live.exchange(nullptr))
        Sleep(40);
    hook_let_go(g_pose);
}
}  // namespace jiggle
