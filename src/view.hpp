// While the menu is open: the game does not hear the keys, the mouse and the pad, and a camera of its own shows her beside the
// menu. Both are the game's own means and end by themselves: a control is switched off for one frame at a time, the camera
// belongs to the running script. Tick only. Included inside soulswapper.cpp's namespace.
// The list of menu controls is Modmee's (KLVS, Z-ROX). SPDX-License-Identifier: GPL-3.0-or-later
namespace view {
constexpr uint32_t joaat(const char* s)
{
    uint32_t h = 0;
    for (; *s; ++s)
        h += static_cast<unsigned char>(*s), h += h << 10, h ^= h >> 6;
    h += h << 3, h ^= h >> 11;
    return h + (h << 15);
}
static_assert(joaat("input_map") == 0xE31C6A41u);
// In play: every control the game has (controls.hpp). Named one by one, the punches, the shove and the grapple were missed,
// and a click in the menu hit whoever stood next to her.
constexpr uint32_t MENUS[] = {
    joaat("input_game_menu_up"), joaat("input_game_menu_down"), joaat("input_game_menu_left"), joaat("input_game_menu_right"), joaat("input_game_menu_accept"), joaat("input_game_menu_cancel"),
    joaat("input_game_menu_tab_left"), joaat("input_game_menu_tab_right"), joaat("input_game_menu_tab_left_secondary"), joaat("input_game_menu_tab_right_secondary"),
    joaat("input_game_menu_select"), joaat("input_game_menu_ls"), joaat("input_game_menu_rs"), joaat("input_script_pad_up"), joaat("input_script_pad_down"), joaat("input_script_pad_left"),
    joaat("input_script_pad_right"), joaat("input_script_rup"), joaat("input_script_rdown"), joaat("input_script_rleft"), joaat("input_script_rright"), joaat("input_script_lb"),
    joaat("input_script_rb"), joaat("input_script_lt"), joaat("input_script_rt"), joaat("input_script_ls"), joaat("input_script_rs"), joaat("input_script_select"),
    joaat("input_frontend_select"), joaat("input_frontend_pause"), joaat("input_frontend_pause_alternate"), joaat("input_map")};

double g_held_till = 0;
void controls(bool open)  // every tick; a moment longer than the menu, so the key that closed it is not the game's either
{
    if (open)
        g_held_till = g_now + 0.35;
    else if (g_now >= g_held_till)
        return;
    bool ok = true;
    const auto off = [&](int group, uint32_t action) {
        vise::NativeCall nc{};
        nc.push_i32(group);
        nc.push_u32(action);
        nc.push_bool(open);
        ok &= call(vise::natives::PAD::DISABLE_CONTROL_ACTION, nc);
    };
    for (const uint32_t a : ::controls::ALL)
        off(0, a);
    for (const uint32_t a : MENUS)
        off(2, a);
    static int said = -1;
    if (said != int(ok))
        said = ok, logf("menu: the game's controls %s while it is open", ok ? "are off" : "could NOT be switched off");
}

// ---- The camera
struct Shot {
    float up = 0, span = 2;  // the middle of the picture over her own middle, and how much of her height it shows, in metres
    bool behind = false;
};
constexpr float FOV = 32, TAN = 0.28674539f;  // tan(FOV / 2)
struct Pose {
    vise::Vec3 at{};
    float pitch = 0, yaw = 0;  // radians
};
// `turn`: how far the user turned round her; `beside`: the menu's right edge, in picture heights (she stands in what it leaves).
Pose pose(vise::Vec3 her, float heading, float up, float dist, float turn, float beside, float aside = 0)
{
    constexpr float DOWN = 0.05f;
    const float a = heading + turn, side = TAN * dist * beside + aside;
    Pose p;
    p.yaw = a + 3.14159265f, p.pitch = -DOWN;
    p.at.x = her.x - std::sin(a) * dist - std::cos(p.yaw) * side;
    p.at.y = her.y + std::cos(a) * dist - std::sin(p.yaw) * side;
    p.at.z = her.z + up + std::tan(DOWN) * dist;
    return p;
}
struct Cam {
    int id = 0;
    vise::Vec3 her{};
    float heading = 0, up = 0, dist = 0, turn = 0, aside = 0;
    double last = 0, next_try = 0;
    int key = -1;                 // which tab or page it shows
    double move_at = 0, move_for = 0;  // going to another one: since when, and how long it takes
    float from_up = 0, from_dist = 0, from_turn = 0, from_aside = 0;
} g_cam;
float g_turn = 0, g_near = 1;      // the user's: round her, and closer
float g_aside = 0, g_higher = 0;   // ... and the picture pushed sideways and up, in metres at her place
void reset() { g_turn = 0, g_near = 1, g_aside = g_higher = 0; }
void pan(float aside, float higher) { g_aside = std::clamp(g_aside + aside, -1.5f, 1.5f), g_higher = std::clamp(g_higher + higher, -1.2f, 1.2f); }
void close(bool natives = true)
{
    if (g_cam.id && natives) {
        vise::NativeCall r{};
        r.push_bool(false), r.push_bool(true), r.push_i32(250), r.push_bool(true), r.push_bool(false), r.push_i32(0);
        call(vise::natives::CAMERA::RENDER_SCRIPT_CAMS, r);
        vise::NativeCall e{};
        e.push_i32(g_cam.id);
        if (call(vise::natives::CAMERA::DOES_CAM_EXIST, e) && e.return_bool()) {
            vise::NativeCall a{}, d{};
            a.push_i32(g_cam.id), a.push_bool(false), call(vise::natives::CAMERA::SET_CAM_ACTIVE, a);
            d.push_i32(g_cam.id), d.push_bool(false), call(vise::natives::CAMERA::DESTROY_CAM, d);
        }
    }
    g_cam = {}, reset();
}
bool open_at(const Pose& p)
{
    vise::NativeCall c{};
    c.push_u32(joaat("default_scripted_camera")), c.push_vec3(p.at), c.push_vec3({p.pitch, 0, p.yaw}), c.push_f32(FOV), c.push_bool(true), c.push_i32(2);
    if (!call(vise::natives::CAMERA::CREATE_CAMERA_WITH_PARAMS, c) || !(g_cam.id = c.return_i32()))
        return false;
    vise::NativeCall a{}, r{};
    a.push_i32(g_cam.id), a.push_bool(true), call(vise::natives::CAMERA::SET_CAM_ACTIVE, a);
    r.push_bool(true), r.push_bool(true), r.push_i32(350), r.push_bool(true), r.push_bool(false), r.push_i32(0);
    if (call(vise::natives::CAMERA::RENDER_SCRIPT_CAMS, r))
        return true;
    close();
    return false;
}
// want: the menu is open and she can be shown (not in a car, a cutscene or a load). key: which tab or page the shot is of.
void camera(bool want, vise::NativeHandle h, const Shot& s, float beside, int key)
{
    vise::NativeCall c{}, d{};
    c.push_handle(h), c.push_bool(true), d.push_handle(h);
    if (!want || !call(nat::GET_ENTITY_COORDS, c) || !call(vise::natives::ENTITY::GET_ENTITY_HEADING, d))
        return void(g_cam.id && (close(), true));
    const vise::Vec3 her = c.return_vec3();
    const float heading = d.return_f32(), dist = s.span * std::clamp(g_near, 0.35f, 1.6f) / 2 / TAN, turn = g_turn + (s.behind ? 3.14159265f : 0.f);
    if (!std::isfinite(her.x + her.y + her.z + heading))
        return;
    if (!g_cam.id) {
        if (g_now < g_cam.next_try)
            return;
        g_cam.her = her, g_cam.heading = heading, g_cam.up = s.up + g_higher, g_cam.dist = dist, g_cam.turn = turn, g_cam.aside = g_aside, g_cam.last = g_now, g_cam.key = key;
        if (!open_at(pose(her, heading, g_cam.up, dist, turn, beside, g_aside))) {
            g_cam = {}, g_cam.next_try = g_now + 5;
            logf("menu: the game gave no camera");
        } else
            logf("menu: the camera is on her (%d)", g_cam.id);
        return;
    }
    // everything glides; she breathes and shifts her weight, the picture must not
    const float dt = std::clamp(static_cast<float>(g_now - g_cam.last), 0.f, 0.1f), k = 1 - std::exp(-9 * dt);
    g_cam.last = g_now;
    const float dx = her.x - g_cam.her.x, dy = her.y - g_cam.her.y, dz = her.z - g_cam.her.z;
    if (dx * dx + dy * dy + dz * dz > 1)
        g_cam.her = her, g_cam.heading = heading;
    else
        g_cam.her.x += dx * k, g_cam.her.y += dy * k, g_cam.her.z += dz * k;
    if (key != g_cam.key) {  // another tab or page: one eased move there, the short way round her, longer for a longer way
        const float way = std::remainder(turn - g_cam.turn, 6.2831853f);
        g_cam.key = key, g_cam.turn = turn - way;
        g_cam.from_up = g_cam.up, g_cam.from_dist = g_cam.dist, g_cam.from_turn = g_cam.turn, g_cam.from_aside = g_cam.aside;
        g_cam.move_at = g_now, g_cam.move_for = 0.45 + 0.4 * std::fabs(way) / 3.14159265;
    }
    if (const float u = g_cam.move_for > 0 ? static_cast<float>((g_now - g_cam.move_at) / g_cam.move_for) : 1.f; u < 1) {
        const float e = u * u * (3 - 2 * u);  // slow away, slow in
        g_cam.up = g_cam.from_up + (s.up + g_higher - g_cam.from_up) * e, g_cam.dist = g_cam.from_dist + (dist - g_cam.from_dist) * e;
        g_cam.turn = g_cam.from_turn + (turn - g_cam.from_turn) * e, g_cam.aside = g_cam.from_aside + (g_aside - g_cam.from_aside) * e;
    } else  // on one tab: it follows the mouse closely
        g_cam.move_for = 0, g_cam.up += (s.up + g_higher - g_cam.up) * k, g_cam.dist += (dist - g_cam.dist) * k, g_cam.turn += (turn - g_cam.turn) * k, g_cam.aside += (g_aside - g_cam.aside) * k;
    const Pose p = pose(g_cam.her, g_cam.heading, g_cam.up, g_cam.dist, g_cam.turn, beside, g_cam.aside);
    vise::NativeCall m{}, r{}, f{};
    m.push_i32(g_cam.id), m.push_vec3(p.at), m.push_bool(false);
    r.push_i32(g_cam.id), r.push_vec3({p.pitch, 0, p.yaw}), r.push_i32(2), r.push_bool(false);
    f.push_i32(g_cam.id), f.push_f32(FOV);
    if (!call(vise::natives::CAMERA::SET_CAM_COORD, m) || !call(vise::natives::CAMERA::SET_CAM_ROT, r) || !call(vise::natives::CAMERA::SET_CAM_FOV, f))
        close();
}
}  // namespace view
