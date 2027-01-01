// Lucia for the menu while Jason is played, and the other way round (the texts are of her): a copy of her, made beside him, that stands still and shows every change. The changes
// themselves are the mod's own settings, so the real Lucia has them when she is next in the world. The copy is out of the world
// again when the menu closes. Not in a mission, a cutscene, a car or the water, and not where a wall or a drop is in the way.
// Tick only. Included inside soulswapper.cpp's namespace, after bucket.hpp. SPDX-License-Identifier: GPL-3.0-or-later
struct Copy {
    enum Step { Off, Load, Come, Late, Place, Dress, Here, Failed } step = Off;
    double since = 0;
    vise::Vec3 where{};
    std::vector<InSlot> before;  // who was there already
    uintptr_t ped = 0;
    vise::NativeHandle h{};
    int spot = 0;
    bool asked = false;  // her clothes
    bool told = false;   // that she did not come: not waited for any longer, only sent away if she does
    int side = 0;        // whose copy it is
} g_copy;
struct Leaving {  // told to go: looked at again till she is gone
    uintptr_t ped = 0;
    vise::NativeHandle h{};
    double next = 0;
    int tries = 0;
} g_leaving;

bool real_clothes(uint32_t h);
From from_of(uintptr_t ped)
{
    const auto& c = g_copy;
    if (!ped || ped == player_ptr())
        return From::Her;
    if (ped == c.ped)
        return From::Copy;
    if (c.step != Copy::Come && c.step != Copy::Late)
        return From::Her;
    const auto now = came_since(c.before);  // dressed for the first time, a moment before the tick finds her
    return std::find(now.begin(), now.end(), ped) != now.end() ? From::Copy : From::Her;
}
// Who the menu is about: the played Lucia, or the copy once she can be seen. 0: nobody.
uintptr_t shown()
{
    if (g_copy.step == Copy::Here && g_copy.side == g_side && ped_live(g_copy.ped))
        return g_copy.ped;
    const uintptr_t me = player_ptr();
    return me && is_mine(me) ? me : 0;
}
namespace copy {
bool here() { return g_copy.step != Copy::Off && g_copy.side == g_side; }  // there is one of whom the mod is about, or one is coming
// To his left first: he is behind the menu in the picture then. In metres to his right and ahead of him.
constexpr float SPOTS[][2] = {{-1.5f, 0}, {0, 1.6f}, {1.5f, 0}, {0, -1.6f}};
constexpr int NSPOTS = static_cast<int>(std::size(SPOTS));
constexpr uint64_t MISSION_ACTIVE = 0x5649534553544F02ull;  // VISE::_IS_MISSION_ACTIVE: () -> b
constexpr float NEAR_BY = 2.5f;  // she comes no further from the place asked for than this
constexpr float ROOM = 0.8f;     // nobody else nearer to her than this
constexpr float STEP_UP = 0.6f;  // more than this over or under him is another floor
vise::Vec3 spot_at(vise::Vec3 me, float heading, int k)
{
    const float c = std::cos(heading), s = std::sin(heading), right = SPOTS[k][0], ahead = SPOTS[k][1];
    return {me.x + c * right - s * ahead, me.y + s * right + c * ahead, me.z};
}
float heading_of(vise::NativeHandle h)
{
    vise::NativeCall nc{};
    nc.push_handle(h);
    return call(vise::natives::ENTITY::GET_ENTITY_HEADING, nc) ? nc.return_f32() : 0.f;
}
void put(uint64_t native, vise::NativeHandle h, std::initializer_list<bool> v)
{
    vise::NativeCall nc{};
    nc.push_handle(h);
    for (const bool b : v)
        nc.push_bool(b);
    call(native, nc);
}
bool same(uintptr_t ped, vise::NativeHandle h) { return h.valid() && ped_live(ped) && entity_guid(ped) == h && exists(h); }
void delete_ped(uintptr_t ped, vise::NativeHandle was)
{
    if (!same(ped, was))
        return;
    alignas(16) vise::NativeHandle h = was;  // (the game writes sixteen bytes of nothing there)
    vise::NativeCall nc{};
    nc.push_u64(reinterpret_cast<uint64_t>(&h));
    call(vise::natives::PED::DELETE_PED, nc);
}
void model_free() { model_call(vise::natives::STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED, WHOS[g_copy.side]->model); }
// Why she cannot be here now; "" when she can. A game that does not say whether a mission runs counts as one that does.
const char* why_not(vise::NativeHandle me)
{
    vise::NativeCall m{}, v{};
    if (!call(MISSION_ACTIVE, m))
        return "Lucia cannot be shown here: this VISE does not say if a mission runs. Changes still go on her.";
    if (m.return_bool() || ask(nat::IS_CUTSCENE_PLAYING) || ask(vise::natives::STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS))
        return "Lucia is not shown during a mission or a scene. Changes still go on her.";
    v.push_handle(me), v.push_bool(false);
    if (call(vise::natives::PED::GET_VEHICLE_PED_IS_USING, v) && v.return_handle().valid())
        return "Get out of the vehicle to see Lucia here. Changes still go on her.";
    if (ped_is(me, vise::natives::PED::IS_PED_SWIMMING) == 1 || ped_is(me, vise::natives::PED::IS_PED_DEAD_OR_DYING) == 1)
        return "Lucia cannot be shown here. Changes still go on her.";
    return "";
}
void gone()  // out of the world, and nothing of hers stays behind in the mod
{
    auto& c = g_copy;
    const Side one(c.side);
    if (c.h.valid()) {
        delete_ped(c.ped, c.h);
        g_leaving = {c.ped, c.h, g_now + 0.3, 0};
        if (g_nude.on && g_nude.ped == c.ped)
            g_nude = {};
        if (g_lower_tag)
            lower_tag_off();
        if (c.side && !g_man_tags.empty())
            man_tags_off(), g_nude_bare = false;
        std::erase_if(g_peds, [&](const Ped& p) { return p.ptr == c.ped; });
        logf("copy: %s's copy is taken out of the world again", rule::who->name);
    }
    if (c.step != Copy::Off && c.step != Copy::Failed)
        model_free();
    c = {};
}
void fail(const std::string& why)
{
    gone();
    g_copy.step = Copy::Failed, g_copy.side = g_side;
    say(why, 8);
}
void leaving_tick()
{
    auto& l = g_leaving;
    if (!l.h.valid() || g_now < l.next)
        return;
    if (!same(l.ped, l.h))
        return void(l = {});
    l.next = g_now + 0.3;
    if (++l.tries == 10)
        logf("copy: the game does not let the copy go - it is asked on");
    if (l.tries > 100)
        return void(l = {});
    put(vise::natives::ENTITY::SET_ENTITY_AS_MISSION_ENTITY, l.h, {true, true});
    delete_ped(l.ped, l.h);
}
void place(vise::NativeHandle me)
{
    auto& c = g_copy;
    const float turn = heading_of(me);
    c.where = spot_at(coords_of(me), turn, c.spot);
    vise::NativeCall at{}, hd{};
    at.push_handle(c.h), at.push_vec3(c.where), at.push_bool(false), at.push_bool(false), at.push_bool(false), at.push_f32(0.f);
    hd.push_handle(c.h), hd.push_f32(turn);
    call(vise::natives::ENTITY::SET_ENTITY_COORDS_NO_OFFSET, at);
    call(vise::natives::ENTITY::SET_ENTITY_HEADING, hd);
    put(vise::natives::ENTITY::PLACE_ENTITY_ON_GROUND_PROPERLY, c.h, {false});
    c.since = g_now;
}
bool stands_well(vise::NativeHandle me)
{
    const auto a = coords_of(me), b = coords_of(g_copy.h);
    const float dx = b.x - g_copy.where.x, dy = b.y - g_copy.where.y;
    if (std::fabs(b.z - a.z) > STEP_UP || dx * dx + dy * dy > 0.25f)
        return false;
    for (const uintptr_t p : live_peds()) {  // somebody is there already: Lucia herself, when she is with him, or a passer-by
        const auto h = p == g_copy.ped ? vise::NativeHandle{} : entity_guid(p);
        if (!exists(h))
            continue;
        const auto o = coords_of(h);
        if (std::fabs(o.z - b.z) < 1.5f && std::hypot(o.x - b.x, o.y - b.y) < ROOM)
            return false;
    }
    vise::NativeCall nc{};
    nc.push_handle(me), nc.push_handle(g_copy.h), nc.push_bool(true), nc.push_bool(false);
    return !call(vise::natives::ENTITY::HAS_ENTITY_CLEAR_LOS_TO_ENTITY, nc) || nc.return_bool();
}
// What Lucia wears now: the one in the world, else the last look the game's own menus asked for. Empty: neither is known.
Row her_clothes()
{
    for (const auto& p : g_peds)
        if (p.ptr != g_copy.ped && p.h.valid() && exists(p.h) && is_mine(p.ptr))
            if (const Row r = capture(p.h); !rule::foreign(r) && std::any_of(r.begin(), r.end(), [](const Item& i) { return real_clothes(i.h); }))
                return r;
    return g_photos.empty() ? Row{} : g_photos.back();
}
// `open`: the menu is. Every tick.
void tick(bool open)
{
    auto& c = g_copy;
    if (g_loading) {  // the world is made anew: she is not in it
        c = {}, g_leaving = {};
        return;
    }
    if (g_saving)
        return;
    leaving_tick();
    const uintptr_t me = player_ptr();
    const auto mine = me ? entity_guid(me) : vise::NativeHandle{};
    if (c.side != g_side && (c.step == Copy::Off || c.step == Copy::Failed))  // the menu is about the other one now
        c = {}, c.side = g_side;
    const bool want = open && c.side == g_side && g_cfg.enabled && g_cfg.camera && me && side_of(me) >= 0 && !is_mine(me) && exists(mine);
    if (!want) {
        if (c.step == Copy::Come)
            c.step = Copy::Late, c.since = g_now, g_say_until = 0;  // she may come yet, and must not stay
        else if (c.step != Copy::Late && c.step != Copy::Off)
            gone();
    } else if (c.step == Copy::Late && !c.told) {  // closed and opened again before she came: she is wanted after all
        c.step = Copy::Come, c.since = g_now;
        say("Lucia is on her way...", 8);
    } else if (c.step != Copy::Failed && c.step != Copy::Late) {
        static double next = 0;
        if (c.step == Copy::Off || g_now >= next || g_now < next - 1) {
            next = g_now + 0.25;
            if (const char* why = why_not(mine); *why) {
                if (c.step == Copy::Come) {
                    c.step = Copy::Late, c.since = g_now, c.told = true;
                    return say(why, 8);
                }
                return fail(why);
            }
        }
    }
    switch (c.step) {
    case Copy::Off:
        if (!want || g_leaving.h.valid())
            return;
        c.step = Copy::Load, c.since = g_now;
        model_call(vise::natives::STREAMING::REQUEST_MODEL, rule::who->model);
        logf("copy: %s is played - a copy of %s is asked for", WHOS[1 - g_side]->name, rule::who->name);
        return say("Lucia is on her way...", 15);
    case Copy::Load: {
        if (!model_call(vise::natives::STREAMING::HAS_MODEL_LOADED, rule::who->model))
            return g_now - c.since > 10 ? fail("Lucia did not load here. Changes still go on her.") : void();
        c.where = spot_at(coords_of(mine), heading_of(mine), c.spot = 0), c.before = ped_slots();
        vise::NativeCall nc{};
        nc.push_u64(rule::who->model), nc.push_vec3(c.where), nc.push_f32(0.f);
        if (!call(VISE_CREATE_PED, nc) || nc.return_i32() != 1)
            return fail("This VISE cannot bring Lucia here. Changes still go on her.");
        c.step = Copy::Come, c.since = g_now;
        return;
    }
    case Copy::Come:
    case Copy::Late:
        for (const uintptr_t p : came_since(c.before)) {
            if (side_of(p) != c.side || p == me)
                continue;
            const auto h = entity_guid(p);
            if (!exists(h))
                continue;
            const auto o = coords_of(h);
            if (std::fabs(o.x - c.where.x) > NEAR_BY || std::fabs(o.y - c.where.y) > NEAR_BY || std::fabs(o.z - c.where.z) > 4)
                continue;  // the game's own Lucia, come into the world just now
            c.ped = p, c.h = h;
            put(vise::natives::ENTITY::SET_ENTITY_AS_MISSION_ENTITY, h, {true, true});
            if (c.step == Copy::Late && !want)
                return gone();
            logf("copy: she is here after %.2f s (%p)", g_now - c.since, reinterpret_cast<void*>(p));
            put(vise::natives::ENTITY::SET_ENTITY_VISIBLE, h, {false});
            put(vise::natives::ENTITY::SET_ENTITY_INVINCIBLE, h, {true});
            put(vise::natives::PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS, h, {true});
            c.step = Copy::Place, c.spot = 0;
            return place(mine);
        }
        if (c.step == Copy::Come && g_now - c.since > 8) {
            say("Lucia did not come. Close the menu and open it again. Changes still go on her.", 8);
            const auto now = came_since(c.before);
            for (const uintptr_t p : live_peds())  // for a report: which Lucias there are, and why none of them is ours
                if (const auto h = is_mine(p) ? entity_guid(p) : vise::NativeHandle{}; h.valid()) {
                    const auto o = coords_of(h);
                    logf("copy: asked for at %.1f %.1f %.1f; %s %p at %.1f %.1f %.1f, %s", c.where.x, c.where.y, c.where.z, rule::who->name, reinterpret_cast<void*>(p), o.x, o.y, o.z,
                         std::find(now.begin(), now.end(), p) == now.end() ? "there before" : "new");
                }
            c.step = Copy::Late, c.since = g_now, c.told = true;
        } else if (c.step == Copy::Late && g_now - c.since > 20)
            model_free(), c = {}, c.side = g_side, c.step = open ? Copy::Failed : Copy::Off;
        return;
    default: break;
    }
    if (c.step != Copy::Place && c.step != Copy::Dress && c.step != Copy::Here)
        return;
    if (!same(c.ped, c.h)) {
        c.h = {};
        return fail("The game took Lucia's copy away. Close the menu and open it again.");
    }
    if (c.step == Copy::Place) {
        if (g_now - c.since < 0.15)
            return;
        if (!stands_well(mine)) {
            if (++c.spot >= NSPOTS)
                return fail("There is no room for Lucia here: go to an open place. Changes still go on her.");
            return place(mine);
        }
        put(vise::natives::ENTITY::FREEZE_ENTITY_POSITION, c.h, {true});
        c.step = Copy::Dress, c.since = g_now;
        g_look_now.store(true);
        return;
    }
    if (c.step == Copy::Dress) {
        Ped* p = ped_of(c.ped, false);
        if (p && p->h.valid() && !c.asked) {
            const Row clothes = her_clothes();
            const int id = clothes.empty() ? -1 : out_for(wanted(clothes, From::Copy));
            if (id >= 0)
                p->pend = id, p->pend_at = g_now, p->tries = 0, p->pend_check = false;
            c.asked = id >= 0 || clothes.empty();
        }
        if ((!p || !c.asked || p->pend >= 0 || (!p->ours && !g_plain)) && g_now - c.since < 5)
            return;  // not before she has her clothes and her look
        vise::NativeCall a{};
        a.push_handle(c.h), a.push_i32(255), a.push_bool(false);
        put(vise::natives::ENTITY::SET_ENTITY_VISIBLE, c.h, {true});
        call(vise::natives::ENTITY::SET_ENTITY_ALPHA, a);
        if (g_nude.on && !ped_live(g_nude.ped))
            g_nude = {};
        c.step = Copy::Here, g_look_now.store(true);
        logf("copy: she stands at place %d, %s after %.2f s", c.spot, p && p->ours ? "dressed" : "NOT in her look yet,", g_now - c.since);
        say("This is a copy of Lucia: what you change goes on her too.", 6);
    }
}
}  // namespace copy
