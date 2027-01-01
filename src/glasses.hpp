// Eyewear pose compatibility for Leonida Outfitters and soul-swapped faces.
// The game drives eyewear through the skeleton's PH_Glasses helper bone (Base over the eyes, Raised on top of the
// head). A face from another person can leave that helper in the wrong pose because the game's pose clip targets the
// original model's bone layout. VISE's shared AnimPose FK service overrides the bone by index before FK, after the
// game owns the frame, so no game hook of our own is needed.
// Included inside soulswapper.cpp's namespace, after struct Ped and the skeleton helpers of jiggle.hpp.
namespace glasses {
constexpr uint32_t BASE_STATE = 0x44e21c90u, RAISED_STATE = 0xebfd59b5u;
constexpr uint32_t H_BM_HEAD = 0x89ea2ed6u, H_EYE_L = 0x28fcab60u, H_EYE_R = 0x67904650u, H_PH_GLASSES = 0xa34d9098u;
constexpr uint64_t N_POSE_ROT = 0x5649534550425352ull;    // VISE::_PED_BONE_SET_ROTATION
constexpr uint64_t N_POSE_OFF = 0x564953455042534Full;    // VISE::_PED_BONE_SET_OFFSET
constexpr uint64_t N_POSE_SCALE = 0x5649534550425353ull;  // VISE::_PED_BONE_SET_SCALE
constexpr uint64_t N_POSE_CLEAR = 0x564953455042434Cull;  // VISE::_PED_BONE_CLEAR

struct Rel {
    float p[3], q[4];  // position (head local, divided by BM_Head scale) and rotation, relative to BM_Head
};
// Own-eye glasses positions relative to BM_Head, read from the game's own face files.
constexpr Rel BASE_REL[2] = {
    {{0.05040f, 0.10171f, 0.00025f}, {0.00100f, 0.00000f, -0.00110f, 1.00000f}},  // Lucia
    {{0.05350f, 0.09977f, 0.00116f}, {0.00408f, -0.00002f, 0.00511f, 0.99998f}},  // Jason
};
// Raised on top of the head. Female from a face captured in the raised state; male derived with the same move.
constexpr Rel RAISED_REL[2] = {
    {{0.15334f, 0.06548f, 0.00018f}, {0.00100f, 0.00040f, -0.36620f, 0.93060f}},
    {{0.15644f, 0.06354f, 0.00109f}, {0.00387f, 0.00153f, -0.36039f, 0.93279f}},
};

inline void qmul(const float* a, const float* b, float* o)
{
    const float x = a[3] * b[0] + a[0] * b[3] + a[1] * b[2] - a[2] * b[1];
    const float y = a[3] * b[1] - a[0] * b[2] + a[1] * b[3] + a[2] * b[0];
    const float z = a[3] * b[2] + a[0] * b[1] - a[1] * b[0] + a[2] * b[3];
    const float w = a[3] * b[3] - a[0] * b[0] - a[1] * b[1] - a[2] * b[2];
    o[0] = x, o[1] = y, o[2] = z, o[3] = w;
}
inline bool qinv(const float* q, float* o)
{
    const float n = q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3];
    if (!(n > 1e-8f) || !std::isfinite(n))
        return false;
    o[0] = -q[0] / n, o[1] = -q[1] / n, o[2] = -q[2] / n, o[3] = q[3] / n;
    return true;
}
inline void qrot(const float* q, const float* v, float* o)
{
    const float tx = 2 * (q[1] * v[2] - q[2] * v[1]), ty = 2 * (q[2] * v[0] - q[0] * v[2]), tz = 2 * (q[0] * v[1] - q[1] * v[0]);
    o[0] = v[0] + q[3] * tx + (q[1] * tz - q[2] * ty);
    o[1] = v[1] + q[3] * ty + (q[2] * tx - q[0] * tz);
    o[2] = v[2] + q[3] * tz + (q[0] * ty - q[1] * tx);
}
inline void normq(float* q)
{
    const float n = std::sqrt(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);
    if (n > 1e-8f)
        for (int i = 0; i < 4; ++i)
            q[i] /= n;
}
// VISE's _PED_BONE_SET_ROTATION uses the pose service's Euler convention: q = Rz(z) * Ry(y) * Rx(x), degrees.
inline void quat_to_euler(const float* q, float out_deg[3])
{
    float x = q[0], y = q[1], z = q[2], w = q[3];
    const float n = std::sqrt(x * x + y * y + z * z + w * w);
    if (n > 1e-8f)
        x /= n, y /= n, z /= n, w /= n;
    const float sy = std::clamp(2.f * (w * y - x * z), -1.f, 1.f);
    if (std::fabs(sy) < 0.999999f) {
        out_deg[0] = std::atan2(2.f * (y * z + w * x), 1.f - 2.f * (x * x + y * y)) * 57.2957795f;
        out_deg[1] = std::asin(sy) * 57.2957795f;
        out_deg[2] = std::atan2(2.f * (x * y + w * z), 1.f - 2.f * (y * y + z * z)) * 57.2957795f;
    } else {
        out_deg[0] = std::atan2(-2.f * (x * z - w * y), 1.f - 2.f * (z * z + x * x)) * 57.2957795f;
        out_deg[1] = (sy > 0.f ? 90.f : -90.f);
        out_deg[2] = 0.f;
    }
}
inline int slot_of(const jiggle::Skel& s, int b)
{
    int16_t slot = -1;
    if (b < 0 || b >= int(s.count) || !rd(s.slot_tab() + size_t(b) * 2, slot) || slot < 0 || slot >= s.n)
        return -1;
    return slot;
}
inline bool read_world(const jiggle::Skel& s, int slot, float* q, float* p, float* sc)
{
    if (slot < 0 || slot >= s.n)
        return false;
    float d[12];
    if (!safe_read(s.buf + size_t(s.n + 1 + slot) * 48, d, sizeof d))
        return false;
    for (int i = 0; i < 4; ++i)
        q[i] = d[i];
    for (int i = 0; i < 3; ++i)
        p[i] = d[4 + i], sc[i] = d[8 + i];
    for (int i = 0; i < 4; ++i)
        if (!std::isfinite(q[i]))
            return false;
    for (int i = 0; i < 3; ++i)
        if (!std::isfinite(p[i]) || !std::isfinite(sc[i]) || std::fabs(sc[i]) < 1e-4f)
            return false;
    return true;
}
bool eye_local(const jiggle::Skel& s, int bm, int el, int er, float out[3])
{
    float bq[4], bp[3], bs[3], lq[4], lp[3], ls[3], rq[4], rp[3], rs[3];
    if (!read_world(s, bm, bq, bp, bs) || !read_world(s, el, lq, lp, ls) || !read_world(s, er, rq, rp, rs))
        return false;
    const float dx = rp[0] - lp[0], dy = rp[1] - lp[1], dz = rp[2] - lp[2];
    const float d2 = dx * dx + dy * dy + dz * dz;
    if (!(d2 > 0.02f * 0.02f && d2 < 0.20f * 0.20f))
        return false;
    const float mid[3] = {(lp[0] + rp[0]) * 0.5f, (lp[1] + rp[1]) * 0.5f, (lp[2] + rp[2]) * 0.5f};
    const float rel[3] = {mid[0] - bp[0], mid[1] - bp[1], mid[2] - bp[2]};
    float iq[4];
    if (!qinv(bq, iq))
        return false;
    qrot(iq, rel, out);
    for (int i = 0; i < 3; ++i) {
        out[i] /= bs[i];
        if (!std::isfinite(out[i]) || std::fabs(out[i]) > 1.0f)
            return false;
    }
    return true;
}
// Own eye midpoint relative to BM_Head: read from the game's own eye looks, used until an own face is seen in the game.
float g_base_eye[2][3] = {
    {0.04763f, 0.07022f, 0.00006f},
    {0.05458f, 0.06875f, 0.00030f},
};
bool g_sampled[2] = {};
bool g_told_no_eye[2] = {};
uint32_t g_last_logged[2] = {};

void sample_own(uintptr_t ped, int side)
{
    if (side < 0 || side > 1 || g_sampled[side] || !ped)
        return;
    jiggle::Skel s;
    if (!jiggle::open(ped, s))
        return;
    const int bm = slot_of(s, jiggle::bone_idx(s.obj, H_BM_HEAD));
    const int el = slot_of(s, jiggle::bone_idx(s.obj, H_EYE_L));
    const int er = slot_of(s, jiggle::bone_idx(s.obj, H_EYE_R));
    float e[3];
    if (bm < 0 || el < 0 || er < 0 || !eye_local(s, bm, el, er, e)) {
        if (!g_told_no_eye[side] && bm >= 0) {
            g_told_no_eye[side] = true;
            logf("glasses: %s own eye bones not readable yet (%d %d %d)", side ? "Jason" : "Lucia", bm, el, er);
        }
        return;
    }
    g_sampled[side] = true;
    for (int i = 0; i < 3; ++i)
        g_base_eye[side][i] = e[i];
    logf("glasses: %s own eye reference %.4f %.4f %.4f", side ? "Jason" : "Lucia", e[0], e[1], e[2]);
}

struct Applied {
    bool used = false;
    uintptr_t ptr = 0;
    vise::NativeHandle h{};
    int bone = -1;
    float pos[3] = {}, euler[3] = {}, scale[3] = {};
};
Applied g_applied[2][16];
bool g_unavailable = false;

bool native_pose(uint64_t hash, const vise::NativeHandle& h, int bone, const float v[3])
{
    vise::NativeCall nc{};
    if (!nc.push_handle(h) || !nc.push_i32(bone) || !nc.push_f32(v[0]) || !nc.push_f32(v[1]) || !nc.push_f32(v[2]) ||
        !nc.push_f32(1.f))
        return false;
    return call(hash, nc) && nc.return_bool();
}
void native_clear(const vise::NativeHandle& h, int bone)
{
    if (bone < 0 || !h.valid())
        return;
    vise::NativeCall nc{};
    if (!nc.push_handle(h) || !nc.push_i32(bone))
        return;
    call(N_POSE_CLEAR, nc);
}
void drop(Applied& a)
{
    if (a.used)
        native_clear(a.h, a.bone);
    a = {};
}
bool close(const float* a, const float* b, float eps)
{
    return std::fabs(a[0] - b[0]) <= eps && std::fabs(a[1] - b[1]) <= eps && std::fabs(a[2] - b[2]) <= eps;
}
// Called on the script tick with every ped of the current side.
void update_side(int side, const std::vector<Ped>& peds)
{
    if (side < 0 || side > 1)
        return;
    bool keep[16] = {};
    for (const Ped& p : peds) {
        if (!p.ptr || !p.h.valid())
            continue;
        Applied* slot = nullptr;
        int free_at = -1;
        for (int i = 0; i < int(std::size(g_applied[side])); ++i) {
            if (g_applied[side][i].used && g_applied[side][i].ptr == p.ptr) {
                slot = &g_applied[side][i];
                break;
            }
            if (!g_applied[side][i].used && free_at < 0)
                free_at = i;
        }
        const uint32_t live_style = ped_item_style_in(p.ptr, g_kinds.eyewear);
        if (live_style != BASE_STATE && live_style != RAISED_STATE) {
            if (slot)
                drop(*slot);
            continue;
        }
        if (slot)
            keep[slot - g_applied[side]] = true;
        jiggle::Skel s;
        if (!jiggle::open(p.ptr, s))
            continue;
        const int glb = jiggle::bone_idx(s.obj, H_PH_GLASSES);
        const int bmb = jiggle::bone_idx(s.obj, H_BM_HEAD);
        const int parb = glb >= 0 ? jiggle::parent_of(s, glb) : -1;
        const int bm = slot_of(s, bmb), par = slot_of(s, parb);
        if (glb < 0 || bm < 0 || par < 0)
            continue;
        // A hat or helmet asks for glasses_down; keep them over the eyes while one is worn.
        const bool raised = live_style == RAISED_STATE && !p.gl_hat;
        const Rel& r = raised ? RAISED_REL[side] : BASE_REL[side];
        float delta[3] = {};
        if (!raised) {
            const int el = slot_of(s, jiggle::bone_idx(s.obj, H_EYE_L));
            const int er = slot_of(s, jiggle::bone_idx(s.obj, H_EYE_R));
            float cur[3];
            if (el >= 0 && er >= 0 && eye_local(s, bm, el, er, cur)) {
                for (int i = 0; i < 3; ++i) {
                    delta[i] = cur[i] - g_base_eye[side][i];
                    if (!std::isfinite(delta[i]) || std::fabs(delta[i]) > 0.15f)
                        delta[i] = 0.f;
                }
            }
        }
        float Bq[4], Bp[3], Bs[3], Pq[4], Pp[3], Ps[3];
        if (!read_world(s, bm, Bq, Bp, Bs) || !read_world(s, par, Pq, Pp, Ps))
            continue;
        const float hp[3] = {r.p[0] + delta[0], r.p[1] + delta[1], r.p[2] + delta[2]};
        float hq[4] = {r.q[0], r.q[1], r.q[2], r.q[3]};
        normq(hq);
        const float rv[3] = {hp[0] * Bs[0], hp[1] * Bs[1], hp[2] * Bs[2]};
        float rr[3], wp[3], wq[4];
        qrot(Bq, rv, rr);
        for (int k = 0; k < 3; ++k)
            wp[k] = Bp[k] + rr[k];
        qmul(Bq, hq, wq);
        float invP[4], dp[3], lp[3], lq[4], ls[3];
        if (!qinv(Pq, invP))
            continue;
        for (int k = 0; k < 3; ++k)
            dp[k] = wp[k] - Pp[k];
        qrot(invP, dp, lp);
        qmul(invP, wq, lq);
        normq(lq);
        float euler[3];
        quat_to_euler(lq, euler);
        bool good = true;
        for (int k = 0; k < 3; ++k) {
            lp[k] /= Ps[k];
            ls[k] = Bs[k] / Ps[k];
            good = good && std::isfinite(lp[k]) && std::isfinite(ls[k]) && std::fabs(ls[k]) > 1e-4f;
        }
        for (int k = 0; k < 3; ++k)
            good = good && std::isfinite(euler[k]) && std::fabs(euler[k]) < 10000.f;
        if (!good)
            continue;
        if (slot && slot->bone == glb && slot->ptr == p.ptr && close(slot->pos, lp, 1e-5f) &&
            close(slot->euler, euler, 1e-3f) && close(slot->scale, ls, 1e-5f))
            continue;
        if (!slot) {
            if (free_at < 0)
                continue;
            slot = &g_applied[side][free_at];
            *slot = {};
            slot->used = true;
            slot->ptr = p.ptr;
            slot->h = p.h;
            keep[free_at] = true;
        }
        const bool ok = native_pose(N_POSE_ROT, p.h, glb, euler) && native_pose(N_POSE_OFF, p.h, glb, lp) &&
                        native_pose(N_POSE_SCALE, p.h, glb, ls);
        if (!ok) {
            if (!g_unavailable) {
                g_unavailable = true;
                logf("glasses: VISE bone pose natives are not available; glasses keep the game's own pose");
            }
            drop(*slot);
            keep[slot - g_applied[side]] = false;
            continue;
        }
        slot->bone = glb;
        for (int k = 0; k < 3; ++k)
            slot->pos[k] = lp[k], slot->euler[k] = euler[k], slot->scale[k] = ls[k];
        const uint32_t state = raised ? RAISED_STATE : BASE_STATE;
        if (g_last_logged[side] != state) {
            g_last_logged[side] = state;
            logf("glasses: %s %s (VISE pose)", side ? "Jason" : "Lucia", raised ? "raised" : "base");
        }
    }
    for (int i = 0; i < int(std::size(g_applied[side])); ++i)
        if (g_applied[side][i].used && !keep[i])
            drop(g_applied[side][i]);
}
void clear()
{
    for (int side = 0; side < 2; ++side)
        for (Applied& a : g_applied[side])
            if (a.used)
                drop(a);
    g_last_logged[0] = g_last_logged[1] = 0;
}
}  // namespace glasses
