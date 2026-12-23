// The real menu and bucket code, outside the game: driven with keys, its pictures written down for a look (menu_*.txt).
// There is no game here, so nothing can be loaded or saved from the world: that must be said, and nothing may break.
#include <set>
#include "../src/soulswapper.cpp"
namespace {
int g_bad = 0, g_n = 0;
#define OK(c) do { ++g_n; if (!(c)) { ++g_bad; printf("FAILED line %d: %s\n", __LINE__, #c); } } while (0)
FILE* g_out = nullptr;
void picture(const char* file)
{
    g_out = fopen(file, "w");
    vise_draw_api_v1 d{};
    d.size = sizeof d, d.viewport_width = 1920, d.viewport_height = 1080;
    d.draw_rect = [](void*, float x, float y, float w, float h, float r, float g, float b, float a, float o) { fprintf(g_out, "rect %f %f %f %f %f %f %f %f %f\n", x, y, w, h, r, g, b, a, o); };
    d.draw_text = [](void*, float, float, vise_str_view_t, float, float, float, float, float, int32_t) { OK(false); };
    d.draw_text_px = [](void*, float x, float y, vise_str_view_t t, float s, int32_t w, float r, float g, float b, float, int32_t al) { fprintf(g_out, "text %f %f %f %d %f %f %f %d %.*s\n", x, y, s, w, r, g, b, al, static_cast<int>(t.len), t.data); };
    d.measure_text_px = [](void*, vise_str_view_t t, float size, int32_t, float* w, float* h) { *w = t.len * size * 0.7f, *h = size * 1.3f; };
    on_hud(nullptr, &d);
    fclose(g_out);
}
void keys(std::initializer_list<int> k) { for (int x : k) { push_key(x); g_now += 0.05; menu_tick(); } }
void type(const char* s) { for (; *s; ++s) keys({0x10000 + *s}); }
void to_arg(int act, int arg)
{
    for (int i = 0; i < 400 && !(g_menu.rows[g_menu.cur].act == act && g_menu.rows[g_menu.cur].arg == arg); ++i) keys({VK_DOWN});
    OK(g_menu.rows[g_menu.cur].act == act && g_menu.rows[g_menu.cur].arg == arg);
}
void to(int act, const char* file = nullptr)
{
    for (int i = 0; i < 400 && !(g_menu.rows[g_menu.cur].act == act && (!file || g_menu.rows[g_menu.cur].file == file)); ++i) keys({VK_DOWN});
    OK(g_menu.rows[g_menu.cur].act == act);
}
std::string slurp(const fs::path& p) { std::ifstream f(p); return {std::istreambuf_iterator<char>(f), {}}; }
// The skin lists against a made-up game: layers in the shape its records have, and a list of loaded textures.
std::map<uint32_t, std::vector<uint8_t>> g_fake;
std::map<uint32_t, uintptr_t> g_fake_groups;
std::unordered_set<uint64_t> g_fake_loaded;
uintptr_t fake_layer(uint32_t h) { const auto it = g_fake.find(h); return it == g_fake.end() ? 0 : reinterpret_cast<uintptr_t>(it->second.data()); }
uintptr_t fake_group(uint32_t h) { const auto it = g_fake_groups.find(h); return it == g_fake_groups.end() ? 0 : it->second; }
bool fake_loaded(uint64_t n, uintptr_t) { return g_fake_loaded.count(n) != 0; }
void fake(uint32_t id, int zone, int slot, uint64_t mask, float melanin, float flush)
{
    auto& b = g_fake[id];
    b.assign(0x58 + 0x80 + 0x60 + 0xB0, 0);
    uint8_t *p = b.data(), *ref = p + 0x58, *lay = ref + 0x80, *mat = lay + 0x60;
    const auto put = [](uint8_t* at, auto v) { memcpy(at, &v, sizeof v); };
    memset(p + 0x18, 0xff, 29);
    p[0x18 + slot] = 0, p[0x50] = static_cast<uint8_t>(zone), ref[0x75] = 1;
    put(p + 0x40, reinterpret_cast<uintptr_t>(ref)), put(ref + 0x60, reinterpret_cast<uintptr_t>(lay)), put(lay + 0x40, reinterpret_cast<uintptr_t>(mat));
    put(ref + 0x6C, 1.f), put(lay, mask), lay[8] = mask != 0, put(mat + 0x80, melanin), put(mat + 0x88, flush);
}
void skin_checks()
{
    using namespace skin;
    const auto old = g_world;
    g_world = {&fake_layer, &fake_group, &fake_loaded};
    for (auto& x : g_amount) x = 0;
    for (int k = 0; k < PICKS; ++k) for (int z = 0; z < 3; ++z) pick(k, z, 0);
    for (const auto& set : TAN_SETS) for (int z = 0; z < 3; ++z) OK(choice_at(PICK_TAN, z, set[z]) > 0);  // every ready-made set is of the game's own tans
    tan_shape(0); OK(tan_set() == 0 && g_pick[PICK_TAN][1] == TAN_SETS[0][1]);
    const auto H = TAN_SETS[0][0], U = TAN_SETS[0][1], W = TAN_SETS[0][2];
    fake(H, 0, 13, 100, 0.19f, 0), fake(U, 1, 13, 101, 0.19f, 0), fake(W, 2, 13, 102, 0.19f, 0), fake(0xa4c3f474, 2, 5, 103, 0, 0), fake(0xad9c3ca0, 1, 5, 104, 0, 0), fake(0x4aecc0c7, 2, 5, 105, 0, 0);
    fake(1, 1, 12, 0, 0, 0.3f), fake(2, 1, 13, 0, 0, 0.1f), fake(3, 1, 14, 0, 0.4f, 0), fake(4, 2, 13, 0, 0.4f, 0), fake(5, 0, 13, 0, 0.4f, 0);
    fake(0x9ff79141, 1, 13, 101, 0.19f, 0);  // a tan of the person's own, of another set
    uint32_t ids[] = {3, 1, 2, 4, 5, 77}, pct[] = {100, 50, 100, 80, 70, 60};
    List L{128, 6, ids}, P{128, 6, pct}, G{};
    static Lists o;
    const uintptr_t tex = 0x20000;
    const auto at = [&](uint32_t id) { uint32_t *e = o.ids + o.n, *i = std::find(o.ids, e, id); return i == e ? -1 : static_cast<int>(o.pct[i - o.ids]); };
    const auto bits = [](What w) { uint32_t b = 0; for (int i = 0; i < N; ++i) if (DETAILS[i].what == w) b |= 1u << i; return b; };
    const uint32_t three = bits(TAN) | bits(CELLULITE) | bits(STRETCH);
    OK(!put_in(&G, &L, &P, tex, o));  // nothing wanted: the game's own lists
    g_amount[TAN] = 46, g_amount[CELLULITE] = 51, g_amount[STRETCH] = 65;
    OK(!put_in(&G, &L, &P, tex, o) && g_missing == three && !g_on);  // no texture there: nothing goes in
    g_fake_loaded = {101, 102, 103, 104, 105};
    OK(put_in(&G, &L, &P, tex, o) && at(U) == -1 && at(W) == -1 && at(0xa4c3f474) == 51);  // the head's tan is not there: none at all, no edge at the neck
    g_fake_loaded.insert(100);
    OK(put_in(&G, &L, &P, tex, o) && g_on == three && !g_missing && !g_crowded);
    OK(at(H) == 46 && at(U) == 46 && at(W) == 46 && at(0xa4c3f474) == 51 && at(0xad9c3ca0) == 65 && at(0x4aecc0c7) == 65);
    OK(o.n == 11 && g_gave == 1 && at(2) == -1 && at(3) == 100 && at(1) == 50 && at(4) == 80 && at(5) == 70 && at(77) == 60);  // the weakest flush gave way, the skin colour did not
    OK(ids[2] == 2 && L.count == 6);  // the game's lists are as they were
    ids[5] = 0x9ff79141;  // her own tan goes when the user wants one, and stays when not
    OK(put_in(&G, &L, &P, tex, o) && at(0x9ff79141) == -1 && at(U) == 46);
    g_amount[TAN] = 0; OK(put_in(&G, &L, &P, tex, o) && at(0x9ff79141) == 60 && at(U) == -1);
    g_amount[TAN] = 46, ids[5] = 77;
    fake(1, 1, 12, 0, 0.1f, 0), fake(2, 1, 13, 0, 0.1f, 0);  // three colours of her own: no room, so the tan stays out as a whole
    OK(put_in(&G, &L, &P, tex, o) && (g_crowded & bits(TAN)) && at(H) == -1 && at(U) == -1 && at(W) == -1 && at(1) == 50 && at(2) == 100);
    struct { uint64_t a; const uint32_t* d; uint16_t n; } group{};  // a group brings three to the lower body
    static uint32_t inside[] = {4, 0, 4, 0, 4, 0};
    group.d = inside, group.n = 3, g_fake_groups[9] = reinterpret_cast<uintptr_t>(&group);
    uint32_t gid[] = {9};
    List G2{128, 1, gid};
    fake(1, 1, 12, 0, 0, 0.3f), fake(2, 1, 13, 0, 0, 0.1f);
    OK(put_in(&G2, &L, &P, tex, o) && g_crowded && at(W) == -1 && at(0xa4c3f474) == 51);
    P.count = 0;  // no strengths given: the game's layers stay at 100
    OK(put_in(&G, &L, &P, tex, o) && at(1) == 100 && at(0xa4c3f474) == 51);
    P.count = 6, ids[5] = 0xa4c3f474;  // she has cellulite of her own: at the user's strength, once
    OK(put_in(&G, &L, &P, tex, o) && at(0xa4c3f474) == 51 && std::count(o.ids, o.ids + o.n, 0xa4c3f474u) == 1);
    OK(put_in(nullptr, nullptr, nullptr, tex, o) && o.n == 6);
    // the person's own complexion: put in when the game has not, once, at its strength; a drawing never
    for (auto& x : g_amount) x = 0;
    fake(50, 1, 12, 0, 0, 0.48f), fake(51, 0, 5, 0, 0, 0), ids[5] = 77;
    skin::wear({{50, 1, 90}, {51, 0, 100}, {1, 1, 33}});
    OK(put_in(&G, &L, &P, tex, o) && g_theirs == 1 && at(50) == 90 && at(51) == -1 && at(1) == 50 && o.n == 7 && g_dirty);
    skin::wear({}); OK(!put_in(&G, &L, &P, tex, o));
    // what the game puts on others is kept, groups and all, and only the colours of it are a complexion
    g_shelf = static_cast<Shelf*>(VirtualAlloc(nullptr, sizeof(Shelf), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    {
        ids[5] = 51;
        remember(900, G2, List{}, L, P);
        std::vector<Complexion> v;
        std::string all;
        OK(!complexion_of(901, v) && complexion_of(900, v, &all) && v.size() == 5 && all.find("00000033") != std::string::npos);
        OK(std::none_of(v.begin(), v.end(), [](const auto& c) { return c.id == 51; }) && v[1].id == 1 && v[1].zone == 1 && v[1].pct == 50);
        ids[5] = 77;
    }
    // the skin colour, by layers of ours. Redness: a whole-zone tint per zone, each written from the game's own of that zone.
    // Darker / lighter: a layer of the colour group in all five zones; its mask has no name but is switched on, which is how
    // the game is made to hand out its white stand-in (0.4.0 switched it off, and got texture 0 of the game's table)
    {
        fake(60, 0, 0, 0, 0, 0.25f), fake(61, 1, 0, 0, 0, 0.25f), fake(62, 2, 0, 0, 0, 0.25f), fake(63, 0, 12, 777, 0, 0.3f);
        static uint8_t* const records = static_cast<uint8_t*>(VirtualAlloc(nullptr, 0x10000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
        const auto base = reinterpret_cast<uintptr_t>(records);
        static tone::Block* b = tone::block_above(base);
        OK(b && reinterpret_cast<uintptr_t>(b) > base);
        const uintptr_t from[4] = {fake_layer(60), fake_layer(61), fake_layer(62), fake_layer(63)}, bad[4] = {from[0], fake_layer(U), from[2], from[3]}, none[4] = {from[0], from[1], from[2], from[0]};
        OK(!tone::write(*b, base, bad).empty());   // one with a mask is no even tint
        OK(!tone::write(*b, base, none).empty());  // one without a layer of the colour group is nothing to copy
        OK(tone::write(*b, base, from).empty());
        g_world.layer = [](uint32_t h) -> uintptr_t { for (int i = 0; i < tone::ALL; ++i) if (tone::id_at(i) == h) return b->pre[i]; return fake_layer(h); };
        for (int i = 0; i < tone::REDS; ++i) {
            Layer l;
            OK((b->pre[i] - base) % 0x58 == 0 && read_layer(tone::RED_ID[i], tex, l) && l.zone == i && l.uses[0] == 1 && !l.uses[COLOUR] && l.only_skin && !l.only_colour && l.loaded);
        }
        for (int z = 0; z < tone::DARKS; ++z) {
            Layer l;
            const int i = tone::REDS + z;
            uint64_t name = 1;
            memcpy(&name, b->lay[i], 8);
            OK((b->pre[i] - base) % 0x58 == 0 && read_layer(tone::DARK_ID[z], tex, l) && l.zone == z && l.uses[COLOUR] == 1 && !l.uses[0] && l.only_colour && l.only_skin && l.loaded);
            OK(!name && b->lay[i][8] == 1 && b->lay[i][9] == 0 && b->ref[i][0x74] == 13 && b->ref[i][0x20] == 0);
        }
        OK(std::fabs(tone::blood_of(-100) + 0.3f) < 1e-6f && std::fabs(tone::blood_of(50) - 0.2f) < 1e-6f && !tone::blood_of(0));
        OK(std::fabs(tone::melanin_of(40) - 0.2f) < 1e-6f && std::fabs(tone::melanin_of(-500) + 0.5f) < 1e-6f && !tone::melanin_of(0));
        tone::g_block = b, tone::values(tone::melanin_of(-20), tone::blood_of(50), tone::cold_of(30), tone::second_of(0.3f));
        float red = 0, other = 1, dark = 0, plain = 1, mix = 0;
        memcpy(&mix, b->mat[tone::REDS + 2] + 0x84, 4); OK(mix == -2.f && tone::second_of(-0.1f) == 0 && tone::second_of(0) == 0);
        memcpy(&red, b->mat[1] + 0x88, 4), memcpy(&other, b->mat[1] + 0x78, 4), memcpy(&dark, b->mat[tone::REDS + 4] + 0x80, 4), memcpy(&plain, b->mat[tone::REDS + 4] + 0x88, 4);
        OK(std::fabs(red - 0.2f) < 1e-6f && std::fabs(other - 0.3f) < 1e-6f && std::fabs(dark + 0.1f) < 1e-6f && plain == 0 && tone::cold_of(500) == 1 && !tone::cold_of(-3));
        g_amount[WARM] = 50;
        OK(put_in(&G, &L, &P, tex, o) && (g_on & bits(WARM)) == bits(WARM) && !(g_on & bits(TONE)) && at(tone::RED_ID[0]) == 100 && at(tone::RED_ID[2]) == 100 && at(tone::DARK_ID[0]) == -1);
        g_amount[WARM] = 0, g_amount[COLD] = 40;  // the cold tint alone puts the whole-zone tints on as well
        OK(put_in(&G, &L, &P, tex, o) && (g_on & bits(WARM)) == bits(WARM) && at(tone::RED_ID[1]) == 100 && at(tone::DARK_ID[0]) == -1);
        g_amount[COLD] = 0, g_amount[HUE] = 15;  // the pigment mix alone puts the darker / lighter layers on
        OK(put_in(&G, &L, &P, tex, o) && (g_on & bits(TONE)) == bits(TONE) && at(tone::DARK_ID[2]) == 100 && at(tone::RED_ID[0]) == -1);
        g_amount[HUE] = 0, g_amount[TONE] = -5;
        OK(put_in(&G, &L, &P, tex, o) && (g_on & bits(TONE)) == bits(TONE) && at(tone::DARK_ID[0]) == 100 && at(tone::DARK_ID[4]) == 100 && at(tone::RED_ID[0]) == -1);
        for (auto& x : g_amount) x = 0;
        tone::g_block = nullptr, tone::values(0, 0, 0, 0);
        g_world.layer = &fake_layer;
    }
    // the user's own choice of the game's layers: only what the game's lists hold, where it belongs, at the user's strength
    {
        const uint32_t F = skin_tables::FLUSH_1[0], S = skin_tables::SPOT_2[1];
        fake(F, 1, 12, 200, 0, 0.48f), fake(S, 2, 16, 201, 0.07f, 0.3f), g_fake_loaded.insert(200), g_fake_loaded.insert(201);
        OK(pick(PICK_FLUSH, 1, F) && pick(PICK_SPOTS, 2, S) && !pick(PICK_SPOTS, 2, 0x12345678) && !pick(PICK_SPOTS, 1, S) && !pick(7, 0, 0));
        OK(!put_in(&G, &L, &P, tex, o));  // chosen, but at no strength
        g_amount[FLUSH] = 30, g_amount[SPOTS] = 80;
        OK(put_in(&G, &L, &P, tex, o) && at(F) == 30 && at(S) == 80 && (g_on & bits(FLUSH)) && (g_on & bits(SPOTS)) && !g_missing);
        pick_step(PICK_SPOTS, 2, -1); OK(g_pick[PICK_SPOTS][2] == skin_tables::SPOT_2[0]);
        pick_step(PICK_SPOTS, 2, -1); OK(!g_pick[PICK_SPOTS][2]);
        pick_step(PICK_SPOTS, 2, -1); OK(g_pick[PICK_SPOTS][2] == skin_tables::SPOT_2[std::size(skin_tables::SPOT_2) - 1]);
        for (auto& x : g_amount) x = 0;
        pick(PICK_FLUSH, 1, 0), pick(PICK_SPOTS, 2, 0);
        skin::wear({{S, 2, 90}});  // freckles of the person's own count as their complexion
        OK(put_in(&G, &L, &P, tex, o) && g_theirs == 1 && at(S) == 90);
        skin::wear({});
    }
    fake(1, 1, 12, 0, 0, 0.3f);
    g_amount[TAN] = 46, g_amount[CELLULITE] = 51, g_amount[STRETCH] = 65;
    // the texture request: only her body's pieces, and never when the game's list is nearly full
    skin::body(10, 11, 22);
    uint32_t own[] = {3};
    Slice sl{own, 1, 0};
    List names{100, 10, own};
    struct { HookRegs r; uint64_t ret, home[4], a5, a6, a7; } f{};
    const auto ask = [&](uint32_t piece) { f.r = {0, reinterpret_cast<uint64_t>(&sl), piece, 0}, f.a6 = reinterpret_cast<uint64_t>(&names); ask_cb(&f.r); return *reinterpret_cast<Slice*>(f.r.r8); };
    OK(ask(33).data == own && ask(0).data == own);
    OK(ask(11).count == 4 && ask(22).count == 4 && ask(22).data[0] == 3 && ask(10).count == 2);  // the upper body asks for the head's tan too
    names.count = 80; OK(ask(11).data == own); names.count = 10;
    // the sorter: Lucia's model only
    g_models[0] = 500, g_models[1] = 501;
    const auto sorted = [&](uint64_t model) { f.r = {reinterpret_cast<uint64_t>(&P), reinterpret_cast<uint64_t>(&L), 0, reinterpret_cast<uint64_t>(&G)}, f.a5 = tex, f.a6 = model; sort_cb(&f.r); return reinterpret_cast<List*>(f.r.r8); };
    OK(sorted(7) == &L && sorted(0) == &L);
    { std::vector<Complexion> v; OK(complexion_of(7, v) && !v.empty()); }  // ... and everybody else's is only looked at
    OK(sorted(500) != &L && sorted(501)->count == sorted(500)->count && reinterpret_cast<List*>(f.r.r9)->count == sorted(500)->count);
    for (auto& x : g_amount) x = 0;
    OK(sorted(500) == &L && ask(11).data == own && !skin::g_faults);
    g_world = old, g_shelf = nullptr, g_dirty = false;
}
void mouse_checks(const std::filesystem::path& out)
{
    const auto at_row = [](In w, int row, float x) { const float s = at::scale(g_view_h); push_mouse(w, x * s / g_view_w, (at::ROWS + at::LINE * (row - g_menu.top) + 12) * s / g_view_h); };
    const auto row_of = [](int act, int arg = 0) { for (int i = 0; i < static_cast<int>(g_menu.rows.size()); ++i) if (g_menu.rows[i].act == act && g_menu.rows[i].arg == arg) return i; return -1; };
    const auto back = [](In w) { const float s = at::scale(g_view_h); push_mouse(w, (at::BACK + 20) * s / g_view_w, (at::BACK_Y + 10) * s / g_view_h); };
    for (const auto& [w, h] : {std::pair{3840.f, 2160.f}, {1280.f, 720.f}, {2560.f, 1080.f}}) {
        g_view_w = w, g_view_h = h;
        g_loading = false, g_menu.open = false;
        on_key(nullptr, VK_F9, 1, 0), menu_tick();
        OK(g_menu.open && g_menu.page == Page::Main && g_menu.rows[0].head && g_menu.cur == 1);
        at_row(In::Move, 2, 100), menu_tick(); OK(g_menu.cur == 2 && g_menu.page == Page::Main);
        at_row(In::Move, 0, 100), menu_tick(); OK(g_menu.cur == 2);  // a heading is not chosen
        at_row(In::Down, 0, 100), push_mouse(In::Up, 0, 0), menu_tick(); OK(g_menu.cur == 2 && g_menu.page == Page::Main);
        push_mouse(In::Move, 0.99f, 0.99f), menu_tick(); OK(g_menu.cur == 2);
        push_mouse(In::Down, 0.99f, 0.99f), push_mouse(In::Up, 0.99f, 0.99f), menu_tick(); OK(g_menu.open && g_menu.page == Page::Main);  // beside the menu: nothing
        // the middle button moves the picture, "Reset camera" puts it back
        push_mouse(In::MDown, 0.8f, 0.5f), push_mouse(In::Move, 0.85f, 0.4f), menu_tick(); OK(g_menu.panning && view::g_aside > 0.05f && view::g_higher < -0.05f);
        push_mouse(In::Up, 0, 0), push_mouse(In::Move, 0.9f, 0.9f), menu_tick(); OK(!g_menu.panning && view::g_higher < -0.05f && view::g_turn == 0);
        at_row(In::Down, row_of(A_CAM_RESET), 100), push_mouse(In::Up, 0, 0), menu_tick(); OK(!view::g_aside && !view::g_higher && view::g_near == 1 && g_menu.open);
        at_row(In::Down, row_of(A_BODY), 100), push_mouse(In::Up, 0, 0), menu_tick(); OK(g_menu.page == Page::Sliders);
        {   // the skin is the last tab of the body
            const float s2 = at::scale(g_view_h);
            push_mouse(In::Down, (at::X + 8 + at::TAB_W * (SKIN_TAB + 0.5f)) * s2 / g_view_w, (at::ROWS + 10) * s2 / g_view_h), push_mouse(In::Up, 0, 0), menu_tick(); OK(g_menu.tab == SKIN_TAB);
        }
        const int tan = row_of(A_SKIN_SET, skin::TAN);
        at_row(In::Down, tan, 100), push_mouse(In::Up, 0, 0), menu_tick(); OK(skin::g_amount[skin::TAN] == 0 && g_menu.cur == tan && !g_menu.rows[tan].reset);  // on the name: only chosen
        at_row(In::Down, tan, at::RESET + 10), push_mouse(In::Up, 0, 0), menu_tick(); OK(skin::g_amount[skin::TAN] == 0);  // nothing to reset
        at_row(In::Down, tan, (at::BAR + at::BAR_END) / 2), menu_tick(); OK(skin::g_amount[skin::TAN] == 50 && g_menu.rows[tan].reset);
        at_row(In::Move, 0, at::BAR + (at::BAR_END - at::BAR) * 0.8f), menu_tick(); OK(skin::g_amount[skin::TAN] == 80 && skin::g_amount[skin::CELLULITE] == 0);  // held: another row's height changes nothing
        at_row(In::Move, 0, 5000), menu_tick(); OK(skin::g_amount[skin::TAN] == 100);
        if (h == 2160) picture((out / "menu_skin.txt").string().c_str());
        at_row(In::Move, tan, 0), push_mouse(In::Up, 0, 0), menu_tick(); OK(skin::g_amount[skin::TAN] == 0);
        at_row(In::Move, tan, 500), menu_tick(); OK(skin::g_amount[skin::TAN] == 0);  // let go
        at_row(In::Down, tan, at::BAR_END), push_mouse(In::Up, 0, 0), menu_tick(); OK(skin::g_amount[skin::TAN] == 100);
        at_row(In::Down, tan, at::RESET + 10), push_mouse(In::Up, 0, 0), menu_tick(); OK(skin::g_amount[skin::TAN] == 0);  // the reset button
        // one of a list: the arrows; a layer chosen at no strength brings its strength with it
        const int burn = row_of(A_PICK, skin::PICK_FLUSH);
        OK(g_menu.rows[burn].step && g_menu.rows[burn].arg2 == 0 && g_menu.rows[burn].value == "none");
        at_row(In::Down, burn, at::STEP_R + 10), push_mouse(In::Up, 0, 0), menu_tick();
        OK(skin::g_pick[skin::PICK_FLUSH][0] == skin_tables::FLUSH_0[0] && skin::g_amount[skin::FLUSH] == 70 && g_menu.rows[burn].value.find("1 of ") == 0);
        at_row(In::Down, burn, at::STEP_L + 10), push_mouse(In::Up, 0, 0), menu_tick(); OK(!skin::g_pick[skin::PICK_FLUSH][0]);
        skin::set(skin::FLUSH, 0);
        const int spots = row_of(A_SKIN_SET, skin::SPOTS);  // a strength pulled up with nothing chosen: the commonest of each part
        at_row(In::Down, spots, at::BAR_END), push_mouse(In::Up, 0, 0), menu_tick();
        OK(skin::g_amount[skin::SPOTS] == 100 && skin::g_pick[skin::PICK_SPOTS][0] == skin_tables::SPOT_0[0] && skin::g_pick[skin::PICK_SPOTS][2] == skin_tables::SPOT_2[0]);
        skin::set(skin::SPOTS, 0);
        for (int z = 0; z < 3; ++z) skin::pick(skin::PICK_SPOTS, z, 0);
        push_key(VK_ESCAPE), menu_tick(); OK(g_menu.page == Page::Main);
        // the bikini: while the menu is open, and on through "Test in game" till the menu is opened again
        OK(!g_bikini_now); at_row(In::Down, row_of(A_BIKINI), 100), push_mouse(In::Up, 0, 0), menu_tick(); OK(g_bikini_on && g_bikini_now && slurp(g_dir / "people/active.txt").find("bikini 1") != std::string::npos);
        at_row(In::Down, row_of(A_TRY), 100), push_mouse(In::Up, 0, 0), menu_tick(); OK(!g_menu.open && !g_grabbed && g_try_out && g_bikini_now);
        g_now += 1, menu_tick(); OK(g_try_out && g_bikini_now);
        on_key(nullptr, VK_F9, 1, 0), menu_tick(); OK(g_menu.open && !g_try_out && g_bikini_now);
        back(In::Move), menu_tick(); OK(g_menu.hot && g_menu.open);
        back(In::Down), menu_tick(); OK(!g_menu.open && !g_grabbed && !g_bikini_now);
        g_bikini_on = false;
    }
    g_menu.tab = 0;
    // more rows than fit: the wheel moves the list, a click takes the row under it, the keys bring theirs into sight
    const auto kept = g_people;
    for (int i = 0; i < 30; ++i) { auto p = kept.back(); p.file = "x" + std::to_string(i), p.name = "Person " + std::to_string(i); g_people.push_back(p); }
    on_key(nullptr, VK_F9, 1, 0), menu_tick();
    to(A_PEOPLE), keys({VK_RETURN}); OK(g_menu.page == Page::People && g_menu.cur == 0 && g_menu.rows[1].head && g_menu.rows[2].act == A_OPEN);
    push_mouse(In::Wheel, 0, 0, -2), menu_tick(); OK(g_menu.top == 6);
    push_mouse(In::Wheel, 0, 0, -50), menu_tick(); OK(g_menu.top == static_cast<int>(g_menu.rows.size()) - at::SHOWN);
    picture((out / "menu_long.txt").string().c_str());
    const std::string file = g_menu.rows[g_menu.top + 4].file;
    at_row(In::Down, g_menu.top + 4, 100), push_mouse(In::Up, 0, 0), menu_tick(); OK(g_menu.page == Page::Person && g_menu.file == file);
    push_key(VK_ESCAPE), menu_tick(); OK(g_menu.page == Page::People && g_menu.rows[g_menu.cur].file == file && g_menu.cur >= g_menu.top && g_menu.cur < g_menu.top + at::SHOWN);
    push_key(VK_HOME), menu_tick(); OK(g_menu.top == 0 && g_menu.cur == 0);
    push_key(VK_UP), menu_tick(); OK(g_menu.cur == static_cast<int>(g_menu.rows.size()) - 1 && g_menu.top + at::SHOWN == static_cast<int>(g_menu.rows.size()));
    push_key(VK_DOWN), menu_tick(); OK(g_menu.cur == 0 && g_menu.top == 0);
    push_key(VK_DOWN), menu_tick();
    OK(g_menu.cur == 2 && g_menu.rows[1].head);  // over the heading
    g_people = kept, menu_close();
    g_view_w = 1920, g_view_h = 1080;
}
void tab_checks(const std::filesystem::path& out)
{
    OK(std::size(people::SLIDERS) == 36);
    std::set<uint32_t> ids;
    for (const auto& s : people::SLIDERS) { OK(ids.insert(s.up).second && (!s.down || ids.insert(s.down).second) && s.tab >= 0 && s.tab < 6); if (s.down) OK(rule::in(GAME_OWNED, s.up) == rule::in(GAME_OWNED, s.down)); }
    for (const uint32_t h : GAME_OWNED) OK(ids.count(h));
    on_key(nullptr, VK_F9, 1, 0), menu_tick();
    to(A_BODY), keys({VK_RETURN});
    OK(g_menu.page == Page::Sliders && g_menu.tab == 0 && g_menu.rows[0].act == A_TAB && g_menu.rows[g_menu.cur].act == A_SLIDE);
    keys({VK_TAB}); OK(g_menu.tab == 1);
    const float s = at::scale(g_view_h);
    push_mouse(In::Down, (at::X + 8 + at::TAB_W * 4.5f) * s / g_view_w, (at::ROWS + 10) * s / g_view_h), push_mouse(In::Up, 0, 0), menu_tick(); OK(g_menu.tab == 4);
    g_menu.live = {{0x6d8264ca, 0.3f}}, g_menu.live_at = 1e9, menu_tick();
    keys({VK_DOWN, VK_HOME, VK_DOWN});
    OK(g_menu.rows[g_menu.cur].text == "Shoulder fat" && g_menu.rows[g_menu.cur].value == "game's" && !g_shape.count(0x6d8264ca));
    picture((out / "menu_sliders.txt").string().c_str());
    keys({VK_RIGHT}); OK(std::fabs(g_shape[0x6d8264ca] - 0.35f) < 0.01f && g_mine.count(0x6d8264ca));
    OK(g_sliders.count(0x6d8264ca) && slurp(g_dir / "people/active.txt").find("slider 6d8264ca") != std::string::npos);
    keys({VK_DELETE}); OK(!g_shape.count(0x6d8264ca) && g_back_to.count(0x6d8264ca));
    // "Reset this tab" takes back that tab's and no other's
    people::slide(g_sliders, people::SLIDERS[0], 0.4f);
    const size_t other = g_sliders.size();
    keys({VK_RIGHT}); OK(g_sliders.size() > other);
    to(A_TAB_CLEAR), keys({VK_RETURN}); OK(g_sliders.size() == other && other > 0 && !g_shape.count(0x6d8264ca));
    g_sliders.clear(), set_shape(), save_active();
    // the bounce: a tab of its own, kept with the rest
    push_mouse(In::Down, (at::X + 8 + at::TAB_W * 6.5f) * s / g_view_w, (at::ROWS + 10) * s / g_view_h), push_mouse(In::Up, 0, 0), menu_tick(); OK(g_menu.tab == 6 && g_menu.rows[1].act == A_BOUNCE);
    keys({VK_DOWN, VK_RIGHT, VK_RIGHT}); OK(jiggle::g_amount[jiggle::BREAST] == 10 && jiggle::any() && g_menu.rows[1].reset && slurp(g_dir / "people/active.txt").find("jiggle 0 10") != std::string::npos);
    keys({VK_DOWN, VK_DOWN, VK_LEFT}); OK(jiggle::g_amount[jiggle::SOFT] == 45 && g_menu.rows[3].reset);
    picture((out / "menu_bounce.txt").string().c_str());
    to(A_BOUNCE_CLEAR), keys({VK_RETURN}); OK(!jiggle::any() && jiggle::g_amount[jiggle::SOFT] == 50 && bounce_plain());
    jiggle::set(0, 500); OK(jiggle::g_amount[0] == 200); jiggle::set(0, 0), jiggle::set(9, 5);
    // next to the menu: turning her and coming closer, nothing in the menu moves
    const int cur = g_menu.cur;
    push_mouse(In::Down, 0.8f, 0.2f), push_mouse(In::Move, 0.9f, 0.2f), push_mouse(In::Up, 0, 0), push_mouse(In::Wheel, 0, 0, 1), menu_tick();
    OK(std::fabs(view::g_turn + 0.6f) < 0.01f && view::g_near < 1 && g_menu.cur == cur && !g_menu.turning);
    push_mouse(In::Move, 0.5f, 0.2f), menu_tick(); OK(std::fabs(view::g_turn + 0.6f) < 0.01f);
    // back to normal Lucia: twice Enter; everything of the mod's is off
    skin::set(skin::TONE, 20), iris::wish(0x112233), g_model_word = 5, g_have.ready = true;
    jiggle::set(1, 40), skin::pick(skin::PICK_FLUSH, 1, skin_tables::FLUSH_1[0]), skin::set(skin::FLUSH, 30);
    g_sliders[0x5a502ae2] = 0.3f;
    keys({VK_ESCAPE}); OK(g_menu.page == Page::Main && g_menu.open);
    to(A_RESET), keys({VK_RETURN}); OK(g_look == "salon" && g_menu.sure == A_RESET);
    keys({VK_RETURN});
    OK(g_look == "lucia" && g_shape_of == "lucia" && g_plain && g_shape.empty() && !skin::any() && iris::want < 0 && !g_model_word && !g_have.ready && all_plain());
    OK(!jiggle::any() && !skin::g_pick[skin::PICK_FLUSH][1] && !skin::g_amount[skin::FLUSH] && g_sliders.empty());
    OK(g_donor.ready() && g_donor.off.count(g_salon.head) && !g_worn_ever.count(PLAIN_HEAD));
    hold_donor(); OK(g_have.ready && donor_here());
    const Row want = wanted({{g_salon.head, 1}, {0x0493f95d, 1}, {0x02b84ee7, 0x44e21c90}});
    OK(rule::has(want, PLAIN_HEAD) && rule::has(want, 0x492eee75) && !rule::has(want, g_salon.head) && !rule::has(want, 0x0493f95d));
    picture((out / "menu_main.txt").string().c_str());
    g_look = "x", g_donor = g_salon, read_people(), set_shape(); OK(g_look == "lucia" && g_plain);  // the next start of the game
    use_donor(g_salon, 2), g_look = g_shape_of = "salon", set_shape(), save_active(); OK(!g_plain && !g_shape.empty());
    keys({VK_ESCAPE}); OK(!g_menu.open);
    // the camera stands in front of her, looks at her, and she is right of the picture's middle
    const auto q = view::pose({10, 20, 30}, 0.7f, 0, 3, 0, 0.6f);
    const float fx = -std::sin(q.yaw), fy = std::cos(q.yaw), dx = 10 - q.at.x, dy = 20 - q.at.y, ahead = dx * fx + dy * fy, right = dx * std::cos(q.yaw) + dy * std::sin(q.yaw);
    OK(std::fabs(ahead - 3) < 0.01f && std::fabs(right / (ahead * view::TAN) - 0.6f) < 0.01f && (q.at.x - 10) * -std::sin(0.7f) + (q.at.y - 20) * std::cos(0.7f) > 2.9f);
    OK(std::fabs(q.at.z + std::tan(q.pitch) * 3 - 30) < 0.01f);
    const auto q2 = view::pose({10, 20, 30}, 0.7f, 0, 3, 0, 0.6f, 0.5f);  // pushed aside by half a metre: she is that much further right
    OK(std::fabs((10 - q2.at.x) * std::cos(q2.yaw) + (20 - q2.at.y) * std::sin(q2.yaw) - right - 0.5f) < 0.01f);
    view::reset(), view::pan(9, -9); OK(view::g_aside == 1.5f && view::g_higher == -1.2f); view::reset();
}
void bikini_checks()
{
    uint32_t coat = 0, boots = 0;
    for (const uint32_t h : tables::CLOTHES) { if (h == BIKINI[0] || h == BIKINI[1]) continue; if (!coat) coat = h; else if (!boots) { boots = h; break; } }
    OK(rule::clothing(BIKINI[0]) && rule::clothing(BIKINI[1]));
    const Item head{g_donor.head, 1}, c{coat, 2}, b{boots, 3}, t{BIKINI[0], 0x44e21c90}, u{BIKINI[1], 0x44e21c90};
    Ped p; p.ptr = 77;
    const Row hers{head, c, b};
    g_undies = {}, g_bikini_now = false;
    OK(for_menu(p, true, hers) == hers && !g_undies.on);
    g_bikini_now = true;
    OK((for_menu(p, true, hers) == Row{head, t, u}) && g_undies.on && (g_undies.clothes == Row{c, b}));
    g_undies.id = 5;
    OK((for_menu(p, true, hers) == Row{head, t, u}) && g_undies.id == 5);  // still loading
    p.on = 5;
    OK((for_menu(p, true, {head, t, u}) == Row{head, t, u}));
    OK((for_menu(p, false, {head, t, u}) == hers));  // the player is Jason now: her clothes back
    g_bikini_now = false;
    OK((for_menu(p, true, {head, t, u}) == hers) && g_undies.on);
    p.on = 6;
    OK(for_menu(p, true, hers) == hers && !g_undies.on);
    g_bikini_now = true, for_menu(p, true, hers), g_undies.id = 7, p.on = 7;  // the game keeps only one piece
    OK((for_menu(p, true, {head, t}) == Row{head, t}));  // it may still be at it
    g_now += 0.5; OK((for_menu(p, true, {head, t}) == Row{head, t, u}) && g_undies.stage == 1 && !g_undies.failed);  // the second way
    g_undies.id = 9; OK((for_menu(p, true, {head, t}) == Row{head, t, u}) && (g_undies.clothes == Row{c, b}));  // still loading: her clothes are not forgotten
    p.on = 9, for_menu(p, true, {head, t}), g_now += 0.5;
    OK(for_menu(p, true, {head, t}) == hers && g_undies.failed);  // her clothes come back, not half a bikini
    p.on = 8; OK(for_menu(p, true, hers) == hers && !g_undies.on && g_undies.failed);
    OK(for_menu(p, true, hers) == hers);  // not again and again
    g_bikini_now = false, for_menu(p, true, hers); OK(!g_undies.failed);
    // a piece under the clothes that no list of clothes has, holding the hips' place: off for the bikini, back after it
    uint32_t under = 0;
    for (const auto& x : tables::PIECE_PLACE) if (x.place == 0x768bc00a && !rule::clothing(x.h)) { under = x.h; break; }
    const Item odd{0x41102f7b, 0x44e21c90};
    OK(garment(odd.h) && !garment(g_donor.head) && !garment(0x02b84ee7) && (!under || garment(under)));
    const Row dressed{odd, head, c};
    g_undies = {}, p.on = -1, g_bikini_now = true;
    OK((for_menu(p, true, dressed) == Row{head, t, u}) && (g_undies.clothes == Row{odd, c}));
    g_undies.id = 3, p.on = 3; OK((for_menu(p, true, {head, t, u}) == Row{head, t, u}));
    g_bikini_now = false; OK(same_pieces(for_menu(p, true, {head, t, u}), dressed));
    p.on = 4; OK(for_menu(p, true, dressed) == dressed && !g_undies.on);
    // the one bikini outfit 0.4.0 kept in active.txt: it becomes the first of the user's list, and stays the chosen one
    {
        std::ofstream f(g_dir / "people/active.txt");
        char q[80];
        snprintf(q, sizeof q, "look salon\nshape salon\nsuit %08x:%08x\nwith %08x:%08x\n", b.h, b.v, c.h, c.v), f << q;
    }
    std::error_code ec;
    fs::remove(g_dir / "bikinis.txt", ec);
    read_people(); OK(g_suits.size() == 2 && g_suit_at == 1 && g_suits[1].name == "My bikini" && (g_suit == Row{b}) && (g_suit_with == Row{c}));
    OK(slurp(g_dir / "bikinis.txt").find("bikini My bikini") != std::string::npos && slurp(g_dir / "people/active.txt").find("suitname My bikini") != std::string::npos);
    suit_use(0), read_people(); OK(g_suits.size() == 2 && g_suit_at == 1 && (g_suit == Row{b}));  // the next start of the game
    g_undies = {}, g_bikini_now = true; OK((for_menu(p, true, {head, t, u}) == Row{head, c, b}) && (g_undies.clothes == Row{t, u}));
    g_undies = {}, g_bikini_now = false;
    // the Bikini outfits page: choose, rename, delete; saving needs the game
    on_key(nullptr, VK_F9, 1, 0), menu_tick();
    to(A_BIKINIS), keys({VK_RETURN}); OK(g_menu.page == Page::Bikinis);
    to(A_SUIT_NEW), keys({VK_RETURN}); OK(g_say.find("Lucia has to be") == 0 && g_suits.size() == 2 && (g_suit == Row{b}));
    to_arg(A_SUIT_USE, 0), keys({VK_RETURN}); OK(g_suit_at == 0 && g_suit == BLACK_BIKINI && g_suit_with.empty() && slurp(g_dir / "people/active.txt").find("suitname The black bikini") != std::string::npos);
    { bool any = false; for (const auto& r : g_menu.rows) any |= r.act == A_SUIT_RENAME || r.act == A_SUIT_REMOVE || r.act == A_SUIT_OVER; OK(!any); }  // the black one is not the user's to change
    to_arg(A_SUIT_USE, 1), keys({VK_RETURN}); OK(g_suit_at == 1 && (g_suit == Row{b}));
    to(A_SUIT_RENAME), keys({VK_RETURN});
    for (int i = 0; i < 40; ++i) keys({VK_BACK});
    type("Red one"), keys({VK_RETURN}); OK(g_suits[1].name == "Red one" && slurp(g_dir / "bikinis.txt").find("bikini Red one") != std::string::npos && slurp(g_dir / "people/active.txt").find("suitname Red one") != std::string::npos);
    to(A_SUIT_OVER), keys({VK_RETURN}); OK(g_menu.sure == A_SUIT_OVER && (g_suits[1].suit == Row{b}));
    keys({VK_RETURN}); OK((g_suits[1].suit == Row{b}) && (g_suit == Row{b}));  // no game: nothing to save, the old one stays
    to(A_SUIT_REMOVE), keys({VK_RETURN}); OK(g_suits.size() == 2);
    keys({VK_RETURN}); OK(g_suits.size() == 1 && g_suit_at == 0 && g_suit == BLACK_BIKINI && slurp(g_dir / "bikinis.txt").find("Red one") == std::string::npos);
    keys({VK_ESCAPE, VK_ESCAPE}); OK(!g_menu.open);
    OK(save_suit(true) && g_suit == BLACK_BIKINI && !g_bikini_on);
    g_undies = {}, g_bikini_now = false;
    OK(cover_of(0xa997270c) == 1 && cover_of(0x768bc00a) == 2 && cover_of(0x1fa32872) == 3 && !cover_of(0xb82d0dba));
    // a load: the hook's work without a game
    g_epoch = 4, g_undies.on = true, g_loading = false;
    g_base = 0x10000;
    HookRegs r{0, 0, 8, g_base + RVA_SESSION};
    r.rdx = 4, session_cb(&r); OK(g_epoch == 4);
    r.rdx = 8, session_cb(&r); OK(g_epoch == 5 && g_loading && !g_undies.on && iris::quiet > g_now && !g_faults);
    OK(TryAcquireSRWLockExclusive(&g_mx)); ReleaseSRWLockExclusive(&g_mx);
    g_base = 0, g_loading = false;
}
void character_checks(const std::filesystem::path& out)
{
    const fs::path file = g_dir / "characters/character-1.txt";
    const int eyes = iris::want;
    on_key(nullptr, VK_F9, 1, 0), menu_tick();
    to(A_CHARS), keys({VK_RETURN}); OK(g_menu.page == Page::Characters && g_characters.empty());
    skin::set(skin::CELLULITE, 35), jiggle::set(0, 120), iris::wish(0x112233), skin::pick(skin::PICK_SPOTS, 1, skin_tables::SPOT_1[2]), skin::set(skin::SPOTS, 40);
    people::slide(g_sliders, people::SLIDERS[0], 0.4f), g_marks_of = "salon", g_tints_of.clear();
    to(A_CHAR_NEW), keys({VK_RETURN});
    OK(g_characters.size() == 1 && g_character == "character-1" && fs::exists(file) && slurp(g_dir / "people/active.txt").find("character character-1") != std::string::npos);
    {
        const auto t = slurp(file);
        char q[40];
        snprintf(q, sizeof q, "pick 2 1 %08x", skin_tables::SPOT_1[2]);
        OK(t.find("name Character 1") != std::string::npos && t.find("look salon") != std::string::npos && t.find("skin 0 35 0") != std::string::npos && t.find("jiggle 0 120") != std::string::npos);
        OK(t.find("eyes 112233") != std::string::npos && t.find(q) != std::string::npos && t.find("layers 0 40") != std::string::npos && t.find("slider 377b0101") != std::string::npos && t.find("marksof salon") != std::string::npos && t.find("tintsof none") != std::string::npos);
    }
    picture((out / "menu_characters.txt").string().c_str());
    // she is changed, and the character brings all of it back
    skin::set(skin::CELLULITE, 0), jiggle::set(0, 0), iris::wish(-1), skin::pick(skin::PICK_SPOTS, 1, 0), skin::set(skin::SPOTS, 0), skin::set(skin::WARM, 20);
    g_sliders.clear(), g_sliders[0x5a502ae2] = 0.3f, g_marks_of.clear(), g_tints_of = "salon";
    to(A_CHAR_OPEN, "character-1"), keys({VK_RETURN}); OK(g_menu.page == Page::Character && g_menu.chr == "character-1");
    to(A_CHAR_USE), keys({VK_RETURN});
    OK(skin::g_amount[skin::CELLULITE] == 35 && !skin::g_amount[skin::WARM] && jiggle::g_amount[0] == 120 && iris::want == 0x112233 && g_look == "salon" && g_shape_of == "salon");
    OK(skin::g_pick[skin::PICK_SPOTS][1] == skin_tables::SPOT_1[2] && skin::g_amount[skin::SPOTS] == 40 && g_sliders.count(0x377b0101) && g_shape.count(0x377b0101) && !g_sliders.count(0x5a502ae2) && g_marks_of == "salon" && g_tints_of.empty());
    to(A_CHAR_RENAME), keys({VK_RETURN});
    for (int i = 0; i < 40; ++i) keys({VK_BACK});
    type("Beach"), keys({VK_RETURN}); OK(character("character-1")->name == "Beach" && slurp(file).find("name Beach") != std::string::npos && slurp(file).find("skin 0 35 0") != std::string::npos);
    skin::set(skin::CELLULITE, 60);
    to(A_CHAR_OVER), keys({VK_RETURN}); OK(g_menu.sure == A_CHAR_OVER && slurp(file).find("skin 0 35 0") != std::string::npos);
    keys({VK_RETURN}); OK(slurp(file).find("skin 0 60 0") != std::string::npos && slurp(file).find("name Beach") != std::string::npos && g_characters.size() == 1);
    // a character of somebody who is no longer in the bucket is refused, and she stays as she is
    { std::ofstream f(g_dir / "characters/character-7.txt"); f << "name Gone\nlook nobody-1\nshape nobody-1\nskin 0 5 0\n"; }
    characters_read(); OK(g_characters.size() == 2);
    character_use("character-7"); OK(skin::g_amount[skin::CELLULITE] == 60 && g_look == "salon" && g_say.find("no longer in the bucket") != std::string::npos);
    character_remove("character-7");
    // ... but somebody who was only removed from the bucket comes back with the character
    {
        const std::string taco = "8d09b19ac63a62be-1";
        OK(!person(taco) && fs::exists(g_dir / "people/removed" / (taco + ".txt")));
        { std::ofstream f(g_dir / "characters/character-8.txt"); f << "name Back\nlook " << taco << "\nshape salon\nskin 0 5 0\n"; }
        characters_read();
        character_use("character-8");
        OK(person(taco) && fs::exists(g_dir / "people" / (taco + ".txt")) && g_change.on && g_change.file == taco && g_change.keep_shape == "salon" && skin::g_amount[skin::CELLULITE] == 5);
        g_change = {};  // (there is no game to load her)
        remove_person(taco), character_remove("character-8"), skin::set(skin::CELLULITE, 60), g_character = "character-1";
        OK(!person(taco) && !person_back("..\\active") && !person_back("nobody-1"));
    }
    // deleting: twice Enter, the file is kept in removed
    to(A_CHAR_REMOVE), keys({VK_RETURN}); OK(g_characters.size() == 1);
    keys({VK_RETURN}); OK(g_characters.empty() && !fs::exists(file) && fs::exists(g_dir / "characters/removed/character-1.txt") && g_menu.page == Page::Characters && g_character.empty());
    keys({VK_ESCAPE, VK_ESCAPE}); OK(!g_menu.open);
    for (int w = 0; w < skin::COUNT; ++w) skin::set(w, 0);
    for (int k = 0; k < skin::PICKS; ++k) for (int z = 0; z < 3; ++z) skin::pick(k, z, 0);
    // what 0.5.0 left: sliders kept with each person, and a "tone" line whose first number was the one that turned her blue
    { std::ofstream f(g_dir / "people/salon.txt", std::ios::app); f << "slider 5a502ae2 0.2500\n"; }
    { std::ofstream f(g_dir / "people/active.txt"); f << "look salon\nshape salon\neyes none\ntone 40 20\n"; }
    read_people(), set_shape();
    OK(g_sliders.size() == 1 && g_shape[0x5a502ae2] == 0.25f && skin::g_amount[skin::WARM] == 20 && !skin::g_amount[skin::TONE] && g_marks_of == "salon" && g_tints_of == "salon");
    OK(slurp(g_dir / "people/active.txt").find("slider 5a502ae2") != std::string::npos && slurp(g_dir / "people/active.txt").find("marksof salon") != std::string::npos && slurp(g_dir / "people/active.txt").find("colour 0 20") != std::string::npos);
    g_sliders.clear(), save_active(), read_people(); OK(g_sliders.empty());  // from then on active.txt is what counts
    skin::set(skin::WARM, 0);
    jiggle::set(0, 0), iris::wish(eyes), g_sliders.clear(), g_marks_of.clear(), g_tints_of.clear(), set_shape(), save_active();
}
}  // namespace
int main(int c, char** a)
{
    if (c < 3) return 2;
    setvbuf(stdout, nullptr, _IONBF, 0);  // what was said before a crash is not lost
    const fs::path out = a[1];
    std::error_code ec;
    fs::remove_all(out / "menu_data", ec);
    fs::create_directories(out / "menu_data");
    fs::copy(a[2], out / "menu_data", fs::copy_options::recursive);
    g_dir = out / "menu_data";
    g_loading = false, g_now = 1;
    vise_host_api_v1 host{};
    host.size = sizeof host, host.abi_major = 1, host.abi_minor = VISE_ABI_MINOR;
    host.invoke_native = [](void*, auto...) -> vise_status_t { return VISE_ERR_NOT_SUPPORTED; };
    g_host = vise::Host(&host);
    OK(read_data());
    read_ini(true);
    read_people();
    set_shape();
    OK(g_people.size() == 6 && g_people[1].plain && g_look == "salon" && g_shape_of == "salon" && iris::want == 0x525E45);
    OK(g_shape[0x377b0101] == 0.6938f && g_mine.count(0x377b0101) && g_donor.off.count(0xa187dec1) && g_donor.core.size() == 17);
    for (const uint32_t h : GAME_OWNED) OK(!g_shape.count(h));
    menu_tick();
    OK(!g_pic_any);
    on_key(nullptr, VK_F9, 1, VISE_KEY_MOD_REPEAT), menu_tick(); OK(!g_menu.open);
    on_key(nullptr, VK_F9, 1, 0), menu_tick();
    OK(g_menu.open && g_grabbed && g_pic_any && g_menu.rows.size() == 14);
    picture((out / "menu_main.txt").string().c_str());
    const std::string taco = "8d09b19ac63a62be-1";
    to(A_PEOPLE), keys({VK_RETURN}); OK(g_menu.page == Page::People);
    to(A_ADD), keys({VK_RETURN});  // nobody there
    OK(g_say.find("Nobody") == 0);
    picture((out / "menu_people.txt").string().c_str());
    to(A_OPEN, taco.c_str()), keys({VK_RETURN});
    OK(g_menu.page == Page::Person && g_menu.file == taco);
    picture((out / "menu_person.txt").string().c_str());
    OK(g_menu.rows[0].act == A_PUT && g_menu.rows[0].value == "head and body, proportions, freckles, tan");
    // what comes across is switched on her own page: nothing, then only the proportions
    to_arg(A_COPY, 0), keys({VK_RETURN}), to_arg(A_COPY, 1), keys({VK_RIGHT}), to_arg(A_COPY, 2), keys({VK_RETURN}), to_arg(A_COPY, 3), keys({VK_RETURN});
    OK(!person(taco)->bring[0] && !person(taco)->bring[3] && g_menu.rows[0].value == "nothing switched on" && slurp(g_dir / "people" / (taco + ".txt")).find("bring 0 0 0 0") != std::string::npos);
    OK(person("salon")->bring[0] && g_look == "salon" && g_shape_of == "salon");  // (nothing changes on Lucia, and the others keep their own)
    to(A_PUT), keys({VK_RETURN}); OK(g_say.find("Nothing of hers") == 0 && g_shape_of == "salon" && !g_change.on);
    to_arg(A_COPY, 1), keys({VK_RETURN});
    OK(g_menu.rows[0].value == "proportions" && g_menu.rows[g_menu.cur].tick == 1);
    g_sliders[0x5a502ae2] = 0.3f;
    to(A_PUT), keys({VK_RETURN});
    OK(g_sliders.empty() && g_marks_of == "salon" && g_tints_of == "salon" && g_say.find("proportions brought over") != std::string::npos);  // the sliders show hers now
    OK(g_look == "salon" && g_shape_of == taco && g_donor.head == g_salon.head && !g_mine.count(0x377b0101) && g_shape[0x377b0101] != 0.6938f);
    OK(g_shape.count(0x04884f06) && slurp(g_dir / "people/active.txt").find("shape " + taco) != std::string::npos);
    keys({VK_ESCAPE, VK_ESCAPE}), to(A_BODY), keys({VK_RETURN}); OK(g_menu.page == Page::Sliders);  // the one Body page: over whoever's proportions are on
    const float was = g_shape[0x377b0101] - g_shape[0x48f90678];
    keys({VK_RIGHT, VK_RIGHT});
    OK(std::fabs(g_shape[0x377b0101] - g_shape[0x48f90678] - was - 0.1f) < 0.03f && g_sliders.size() == 2 && person(taco)->sliders.empty());
    picture((out / "menu_sliders.txt").string().c_str());
    OK(slurp(g_dir / "people/active.txt").find("slider 377b0101") != std::string::npos && slurp(g_dir / "people" / (taco + ".txt")).find("slider") == std::string::npos);
    to(A_SLIDE_CLEAR), keys({VK_RETURN}); OK(g_sliders.size() == 2 && g_menu.sure == A_SLIDE_CLEAR);
    keys({VK_RETURN}); OK(g_sliders.empty() && slurp(g_dir / "people/active.txt").find("slider") == std::string::npos);
    keys({VK_ESCAPE});
    OK(g_menu.page == Page::Main);
    to(A_PEOPLE), keys({VK_RETURN}), to(A_OPEN, taco.c_str()), keys({VK_RETURN});
    OK(g_menu.page == Page::Person);
    to(A_RENAME), keys({VK_RETURN});
    for (int i = 0; i < 40; ++i) keys({VK_BACK});
    type("Taco lady"), picture((out / "menu_rename.txt").string().c_str()), keys({VK_RETURN});
    OK(person(taco)->name == "Taco lady" && slurp(g_dir / "people" / (taco + ".txt")).find("name Taco lady") != std::string::npos);
    to(A_REMOVE), keys({VK_RETURN}); OK(person(taco) && g_menu.sure == A_REMOVE);
    keys({VK_RETURN}); OK(person(taco));  // in use: refused
    to_arg(A_COPY, 0), keys({VK_RETURN}), to_arg(A_COPY, 1), keys({VK_RETURN}); OK(person(taco)->bring[0] && !person(taco)->bring[1]);
    to(A_PUT), keys({VK_RETURN}); OK(g_change.on && g_change.file == taco && g_change.keep_shape == taco);  // her look, the proportions that are on stay
    picture((out / "menu_loading.txt").string().c_str());
    g_change = {};  // (there is no game to load it)
    // her skin: what the pickers can show goes into the pickers, the rest is worn as hers. Freckles and tan can be two women's
    const auto world = skin::g_world;
    skin::g_world = {&fake_layer, &fake_group, &fake_loaded};
    fake(1, 1, 12, 0, 0, 0.3f), fake(51, 0, 15, 0, 0, 0);  // a flush and freckles that no list has
    const uint32_t spot = skin_tables::SPOT_1[3], flush = skin_tables::FLUSH_2[1];
    static skin::Lists o0;
    static skin::List G0{}, L0{128, 0, nullptr}, P0{128, 0, nullptr};
    const auto worn = [&](uint32_t id) { return skin::put_in(&G0, &L0, &P0, 0x20000, o0) && std::find(o0.ids, o0.ids + o0.n, id) != o0.ids + o0.n; };
    g_fake_loaded.insert(0);
    {
        people::Person *tp = person(taco), *sp = person("salon");
        const auto only = [](people::Person* p, int k) { for (int i = 0; i < 4; ++i) p->bring[i] = i == k; };
        tp->skin = {{1, 1, 50}, {51, 0, 80}, {spot, 1, 70}}, sp->skin = {{flush, 2, 40}};
        skin::set(skin::TAN, 30);
        only(tp, 2), put_on(taco);  // her freckles alone
        OK(g_marks_of == taco && g_tints_of == "salon" && g_look == "salon" && !g_change.on && skin::g_pick[skin::PICK_SPOTS][1] == spot && !skin::g_pick[skin::PICK_SPOTS][0] && skin::g_amount[skin::SPOTS] == 70 && skin::g_amount[skin::TAN] == 30);
        OK(skin::own_at(0).id == 1 && skin::own_at(0).only == 2 && skin::own_at(1).id == 51 && !skin::own_at(2).id && worn(51) && !worn(1));  // her flush is not her freckles
        only(tp, 3), put_on(taco);  // and her tan: she has none the pickers know, so theirs is off
        OK(g_tints_of == taco && !skin::g_amount[skin::TAN] && !skin::g_amount[skin::FLUSH] && skin::own_at(0).only == 0 && worn(1) && worn(51));
        only(sp, 3), put_on("salon");  // the tan of another
        OK(g_tints_of == "salon" && g_marks_of == taco && skin::g_pick[skin::PICK_FLUSH][2] == flush && skin::g_amount[skin::FLUSH] == 40 && worn(51) && !worn(1) && skin::own_at(1).id == 51 && !skin::own_at(2).id);
        OK(slurp(g_dir / "people/active.txt").find("marksof " + taco) != std::string::npos && slurp(g_dir / "people/active.txt").find("tintsof salon") != std::string::npos);
        // a piece of hers that carries freckles the pickers know: it goes on as that layer, on anybody, and not as her piece
        const auto carried = skin_tables::CARRIED[0];
        int cz = 0;
        const int ck = skin::listed(carried.layer, &cz);
        OK(ck >= 0 && skin_tables::carried_by(carried.piece) == carried.layer && !skin_tables::carried_by(carried.piece + 1));
        tp->items.push_back({carried.piece, 0x44e21c90, 0});
        only(tp, ck == skin::PICK_SPOTS ? 2 : 3), put_on(taco);
        OK(skin::g_pick[ck][cz] == carried.layer && skin::g_amount[skin::PICK_WHAT[ck]] == 100 && !rule::has(people::fit(*tp, g_kinds).donor.core, carried.piece));
        tp->items.pop_back();
        // at the start the game is not found yet: layers of her own must load all the same (0.6.0 stopped here)
        skin::g_world = {};
        wear_skin(); OK(skin::own_at(0).id == 1);
        { skin::Layer l; OK(!skin::read_layer(1, 0, l)); }
        for (auto* p : {tp, sp}) { p->skin.clear(); for (bool& x : p->bring) x = true; }
        tp->bring[1] = false;
        for (int w = 0; w < skin::COUNT; ++w) skin::set(w, 0);
        for (int k = 0; k < skin::PICKS; ++k) for (int z = 0; z < 3; ++z) skin::pick(k, z, 0);
        skin::tan_shape(0);
        g_marks_of = g_tints_of = "salon", wear_skin(), save_active();
    }
    skin::g_world = world, g_fake.clear();
    // only the proportions of the salon woman again
    keys({VK_ESCAPE}), to(A_OPEN, "salon"), keys({VK_RETURN}), to_arg(A_COPY, 0), keys({VK_RETURN}), to(A_PUT), keys({VK_RETURN});
    OK(g_shape_of == "salon" && g_shape[0x377b0101] == 0.6938f && !g_change.on && g_look == "salon");
    to_arg(A_COPY, 0), keys({VK_RETURN}); OK(person("salon")->bring[0] && slurp(g_dir / "people/salon.txt").find("bring") == std::string::npos);
    // what a change does once the pieces are there
    const auto fit = people::fit(*person(taco), g_kinds);
    OK(fit.no.empty());
    const auto salon_head = g_donor.head;
    use_donor(fit.donor, 1);
    OK(g_donor.head == 0xde78ce50 && g_donor.off.count(salon_head) && g_donor.off.count(0xa187dec1) && g_kit == 1 && slurp(g_dir / "people/worn.txt").find("de78ce50") != std::string::npos);
    use_donor(g_salon, 2);
    OK(g_donor.head == salon_head && !g_donor.off.count(salon_head) && g_donor.off.count(0xde78ce50));
    // removing: twice Enter, the file is kept in removed
    keys({VK_ESCAPE}), to(A_OPEN, taco.c_str()), keys({VK_RETURN}), to(A_REMOVE), keys({VK_RETURN}); OK(person(taco) != nullptr);
    keys({VK_RETURN}); OK(!person(taco) && fs::exists(g_dir / "people/removed" / (taco + ".txt")) && g_menu.page == Page::People);
    keys({VK_ESCAPE}); OK(g_menu.page == Page::Main && g_menu.rows[g_menu.cur].act == A_PEOPLE);
    to(A_EYES), keys({VK_RETURN}); OK(g_menu.page == Page::Eyes && g_menu.rgb == 0x525E45);
    { float t[3] = {}; rgb_hsv(0x525E45, t); OK(hsv_rgb(t[0], t[1], t[2]) == 0x525E45 && hsv_rgb(0, 0, 1) == 0xFFFFFF && hsv_rgb(1 / 3.f, 1, 1) == 0x00FF00); }
    OK(g_menu.rows[0].act == A_MIX && g_menu.rows[0].track == 1 && g_menu.rows[1].track == 2 && g_menu.rows[2].track == 2);
    keys({VK_RIGHT}); OK(g_menu.rgb != 0x525E45 && iris::want == g_menu.rgb && (g_menu.rgb >> 8 & 255) == 0x5E);  // a step of hue: on her at once, as bright as before
    { const int was = g_menu.rgb; keys({VK_DOWN, VK_LEFT}); OK(iris::want == g_menu.rgb && g_menu.rgb != was && g_menu.rows[1].value.find('%') != std::string::npos); }
    {   // the mouse on a bar: the colour goes on when it lets go
        const float s2 = at::scale(g_view_h); const int was = iris::want;
        push_mouse(In::Down, (at::BAR + 150) * s2 / g_view_w, (at::ROWS + at::LINE * 2 + 12) * s2 / g_view_h), menu_tick(); OK(g_menu.eye_wait && iris::want == was && g_menu.rgb != was);
        push_mouse(In::Up, 0, 0), menu_tick(); OK(!g_menu.eye_wait && iris::want == g_menu.rgb);
    }
    { char hex[16]; snprintf(hex, sizeof hex, "eyes %06X", g_menu.rgb); OK(slurp(g_dir / "people/active.txt").find(hex) != std::string::npos); }
    to(A_EYES_OFF), keys({VK_RETURN}); OK(iris::want == -1 && slurp(g_dir / "people/active.txt").find("eyes none") != std::string::npos && g_menu.rows[g_menu.cur].tick == 1);
    keys({VK_RETURN}); OK(iris::want == g_menu.rgb && g_menu.rows[g_menu.cur].tick == 0);  // the switch again: the mixed colour back
    {   // saving a colour under a name, choosing it again, renaming and deleting it
        const int mixed = g_menu.rgb;
        to(A_EYE_SAVE), keys({VK_RETURN}); OK(g_menu.typing == T_EYE_NEW);
        for (const char c : std::string("Sea")) push_key(0x10000 + c);
        push_key(VK_RETURN), menu_tick(); OK(g_eye_colours.size() == 1 && g_eye_colours[0].name == "Sea" && g_eye_colours[0].rgb == mixed && g_menu.eye_at == 0 && slurp(g_dir / "eyes.txt").find(" Sea") != std::string::npos);
        to(A_PRESET), keys({VK_RETURN}); OK(g_menu.rgb == PRESETS[0].rgb && iris::want == PRESETS[0].rgb);
        to(A_EYE_USE), keys({VK_RETURN}); OK(g_menu.rgb == mixed && iris::want == mixed && g_menu.rows[g_menu.cur].mark);
        to(A_EYE_SAVE), keys({VK_RETURN});
        for (const char c : std::string("Sea")) push_key(0x10000 + c);
        push_key(VK_RETURN), menu_tick(); OK(g_eye_colours.size() == 1);  // the name is taken
        to(A_EYE_RENAME), keys({VK_RETURN}); OK(g_menu.typing == T_EYE && g_menu.text == "Sea");
        push_key(0x10000 + '2'), push_key(VK_RETURN), menu_tick(); OK(g_eye_colours[0].name == "Sea2");
        eyes_read(); OK(g_eye_colours.size() == 1 && g_eye_colours[0].name == "Sea2" && g_eye_colours[0].rgb == mixed);
        picture((out / "menu_eyes.txt").string().c_str());
        to(A_EYE_REMOVE), keys({VK_RETURN}); OK(g_eye_colours.size() == 1);
        keys({VK_RETURN}); OK(g_eye_colours.empty() && g_menu.eye_at == -1 && slurp(g_dir / "eyes.txt").find("Sea") == std::string::npos);
        // each tab keeps its own zoom and push; the turn is one for all
        framing_swap(2), view::g_near = 0.5f, view::g_aside = 0.3f, view::g_turn = 1;
        framing_swap(3); OK(view::g_near == 1 && view::g_aside == 0 && view::g_turn == 1);
        framing_swap(2); OK(view::g_near == 0.5f && view::g_aside == 0.3f);
        view::reset(), g_framings.clear(), g_framing_of = -1;
    }
    to(A_EYES_OFF), keys({VK_RETURN}); OK(iris::want == -1);
    keys({VK_ESCAPE}), to(A_BODY), keys({VK_RETURN});
    for (int i = 0; i < TABS && g_menu.tab != SKIN_TAB; ++i) keys({VK_TAB});
    to_arg(A_SKIN_SET, skin::TONE); OK(g_menu.page == Page::Sliders && g_menu.tab == SKIN_TAB && g_menu.rows[0].act == A_TAB);
    keys({VK_RIGHT, VK_RIGHT, VK_DOWN, VK_RIGHT, VK_DOWN, VK_RIGHT, VK_DOWN, VK_RIGHT});  // darker, redder, tan strength, the next ready-made tan set
    OK(skin::g_amount[skin::TONE] == 10 && skin::g_amount[skin::HUE] == 0 && skin::g_amount[skin::WARM] == 5 && skin::g_amount[skin::TAN] == 5 && skin::tan_set() == 1 && skin::g_pick[skin::PICK_TAN][1] == skin::TAN_SETS[1][1]);
    keys({VK_DOWN, VK_RIGHT}); OK(g_menu.rows[g_menu.cur].act == A_PICK && skin::tan_set() != 1 && skin::g_pick[skin::PICK_TAN][0] && g_menu.rows[g_menu.cur - 1].value == "your own mix");
    keys({VK_DELETE}); OK(!skin::g_pick[skin::PICK_TAN][0] && g_menu.rows[g_menu.cur].value == "none");
    to_arg(A_SKIN_SET, skin::CELLULITE), keys({VK_RIGHT, VK_RIGHT});
    {
        const auto a = slurp(g_dir / "people/active.txt");
        char q[40];
        snprintf(q, sizeof q, "pick 0 1 %08x", skin::TAN_SETS[1][1]);
        OK(a.find("colour 10 5") != std::string::npos && a.find("hue 0") != std::string::npos && a.find("cold 0") != std::string::npos && a.find(q) != std::string::npos && a.find("pick 0 0 00000000") != std::string::npos && a.find("skin 0 10 5") != std::string::npos && a.find("layers 0 0") != std::string::npos);
    }
    picture((out / "menu_skin.txt").string().c_str());
    keys({VK_DELETE}); OK(!skin::g_amount[skin::CELLULITE]);
    to(A_SKIN_CLEAR), keys({VK_RETURN}); OK(skin::any() && g_menu.sure == A_SKIN_CLEAR);
    keys({VK_RETURN}); OK(!skin::any() && skin::tan_set() == 0);
    keys({VK_ESCAPE, VK_ESCAPE}); OK(!g_menu.open && !g_grabbed);
    on_key(nullptr, VK_F3, 1, 0), menu_tick(); OK(!g_menu.open && g_pic_any);
    // the names a key can have in the ini, with Ctrl / Alt / Shift in front
    OK(key_of("f5") == VK_F5 && key_of("Ctrl + Shift+k") == (uint32_t('K') | KEY_CTRL | KEY_SHIFT) && key_of("PageUp") == VK_PRIOR && key_of("num3") == VK_NUMPAD3 && key_of("[") == VK_OEM_4 && !key_of("banana") && !key_of("F25") && !key_of("F5x") && !key_of("none"));
    OK(key_name(key_of("alt+num3")) == "Alt+Num3" && key_name(key_of("ctrl+pagedown")) == "Ctrl+PageDown" && key_name(VK_F5) == "F5" && key_name('K') == "K" && key_name(key_of("shift+insert")) == "Shift+Insert");
    {  // another mod's jump on a game routine: followed to the file it ends in; other bytes are no jump
        uint8_t far_jump[16] = {0xFF, 0x25, 0, 0, 0, 0}, near_jump[16] = {0xE9}, plain[16] = {0x41, 0x57, 0x41, 0x56, 0x48, 0x83, 0xec, 0x28}, nowhere[16] = {0x48, 0xB8, 0x10, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0xE0};
        const auto fn = reinterpret_cast<uintptr_t>(&GetTickCount64), second = reinterpret_cast<uintptr_t>(far_jump);
        memcpy(far_jump + 6, &fn, 8);
        const int32_t rel = static_cast<int32_t>(second - (reinterpret_cast<uintptr_t>(near_jump) + 5));
        memcpy(near_jump + 1, &rel, 4);
        const std::string who = detour_of(reinterpret_cast<uintptr_t>(far_jump));
        OK(who.size() > 4 && who.find(".dll") != std::string::npos || who.find(".DLL") != std::string::npos);
        OK(detour_of(reinterpret_cast<uintptr_t>(near_jump)) == who && detour_of(reinterpret_cast<uintptr_t>(plain)).empty() && detour_of(reinterpret_cast<uintptr_t>(nowhere)).empty() && detour_of(0x10).empty());
        OK(modules_like(L".dll").find("ernel32") != std::string::npos || modules_like(L".DLL").find("ERNEL32") != std::string::npos);
    }
    OK(key_hit(VK_F5, VK_F5, false, false, false) && key_hit(VK_F5, VK_F5, true, false, false) && !key_hit(VK_F5, VK_F5, false, true, false) && !key_hit(0, 0, false, false, false) &&
       key_hit(VK_F5 | KEY_CTRL, VK_F5, false, true, false) && !key_hit(VK_F5 | KEY_CTRL, VK_F5, false, false, false) && !key_hit(VK_F5 | KEY_SHIFT, VK_F5, false, false, false));
    picture((out / "menu_notice.txt").string().c_str());
    g_now += 60, menu_tick(); OK(!g_pic_any);
    // a load closes it
    on_key(nullptr, VK_F9, 1, 0), menu_tick(); OK(g_menu.open); g_loading = true, menu_tick(); OK(!g_menu.open && !g_grabbed);
    // a file somebody made of a child or of nonsense is not taken, a missing look falls back
    g_loading = false;
    { std::ofstream f(g_dir / "people/bad.txt"); f << "name x\nmodel 0c35475ba077197d\nstature 1.0\nitem de78ce50:44e21c90 0\nitem 1:1 0\nitem 2:2 0\n"; }
    { std::ofstream f(g_dir / "people/junk.txt"); f << "\x01\x02 model zzz\nitem\n"; }
    { std::ofstream f(g_dir / "people/active.txt"); f << "look bad\nshape bad\neyes none\n"; }
    g_look = g_shape_of = "salon", read_people(), set_shape();
    OK(!person("bad") && !person("junk") && g_look == "salon" && g_shape_of == "salon" && g_donor.head == salon_head);
    skin_checks();
    mouse_checks(out);
    tab_checks(out);
    bikini_checks();
    character_checks(out);
    if (c > 4) {  // with the game's folder in LARP_GAME_DIR: the user's colour on the salon woman's eyes, byte for byte Modmee's
        const iris::Source src{0x5404ee86, 0x44e21c90, 0xbee188857a5fbf11ull};
        const uint64_t key = iris::key_for(src, 0x525e45);
        fs::path file;
        std::string why;
        LARGE_INTEGER f, t0, t1;
        QueryPerformanceFrequency(&f), QueryPerformanceCounter(&t0);
        const bool made = iris::own_pool(src.map, 0x525e45, key, file, why);
        QueryPerformanceCounter(&t1);
        printf("  eyes: key %016llx, %s, %.0f ms %s\n", static_cast<unsigned long long>(key), made ? "made" : "not made", (t1.QuadPart - t0.QuadPart) * 1000.0 / f.QuadPart, why.c_str());
        std::ifstream x(file, std::ios::binary), y(a[4], std::ios::binary);
        const std::string xs{std::istreambuf_iterator<char>(x), {}}, ys{std::istreambuf_iterator<char>(y), {}};
        OK(made && key == 0xf7530b9624465c9cull && xs.size() > 100000 && xs == ys);
    }
    printf("%d menu checks, %d failed\n", g_n, g_bad);
    return g_bad ? 1 : 0;
}
