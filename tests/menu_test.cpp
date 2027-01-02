// The real menu and bucket code, outside the game: driven with keys, its pictures written down for a look (menu_*.txt).
// There is no game here, so nothing can be loaded or saved from the world: that must be said, and nothing may break.
#include <set>
#include <thread>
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
    OK(o.n == 11 && g_set[0].gave == 1 && at(2) == -1 && at(3) == 100 && at(1) == 50 && at(4) == 80 && at(5) == 70 && at(77) == 60);  // the weakest flush gave way, the skin colour did not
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
        // the veins of the chest, the arms and the belly: the game's drawing of the upper body behind the masks of other layers
        fake(64, 1, 4, 0, 0, 0), fake(65, 1, 19, 778, 0, 0), fake(66, 2, 19, 779, 0, 0), fake(67, 1, 20, 780, 0, 0), fake(68, 1, 19, 781, 0, 0), fake(69, 2, 4, 0, 0, 0);
        OK(!tone::write_veins(*b, base, 0, fake_layer(64), 0).empty() && !tone::write_veins(*b, base, 0, fake_layer(64), fake_layer(66)).empty() && !tone::write_veins(*b, base, 0, fake_layer(65), fake_layer(64)).empty() && !b->pre[tone::VEIN]);
        for (int i = 0; i < tone::VEIN_PARTS; ++i) {
            const int v = tone::VEIN + i;
            if (i >= tone::CHEST_MORE) {  // a repeating picture on the breasts: the veins' colour, the pattern's picture
                const auto num = [&](int at) { float f = 0; memcpy(&f, b->mat[v] + at, 4); return f; };
                uint64_t mask = 0, picture = 0;
                fake(70, 1, tone::PARTS[i].pattern_place, 0, 0, 0);
                uint8_t* const pm = g_fake[70].data() + tone::PRE + tone::REF + tone::LAY;
                const uint64_t none = 0, some = 790;
                memcpy(pm, &none, 8); OK(!tone::write_veins(*b, base, i, fake_layer(64), fake_layer(65), fake_layer(70)).empty() && !b->pre[v]);
                memcpy(pm, &some, 8), pm[8] = 1; OK(!tone::write_veins(*b, base, i, fake_layer(64), fake_layer(65), 0).empty() && tone::write_veins(*b, base, i, fake_layer(64), fake_layer(65), fake_layer(70)).empty());
                memcpy(&mask, b->lay[v], 8), memcpy(&picture, b->mat[v], 8);
                OK(b->pre[v] == b->pre[0] + v * tone::PRE && b->pre[v] + tone::PRE <= reinterpret_cast<uintptr_t>(b) + tone::BLOCK && mask == 778 && picture == 790 && num(0x30) == tone::PARTS[i].times && num(0x3C) == num(0x30) && num(0x7C) == tone::PARTS[i].relief);
                continue;
            }
            if (i >= 3) {  // a drawing of the legs: the game's layer as it is
                float o = 0;
                OK(!tone::write_veins(*b, base, i, fake_layer(64), 0).empty() && !b->pre[v] && tone::write_veins(*b, base, i, fake_layer(69), 0).empty() && b->pre[v] == b->pre[0] + v * tone::PRE);
                memcpy(&o, b->ref[v] + 0x6C, 4); OK(std::fabs(o - tone::PARTS[i].opacity * 0.2f) < 1e-6f && b->pre[v] + tone::PRE <= reinterpret_cast<uintptr_t>(b) + tone::BLOCK && reinterpret_cast<const uint8_t*>(b->pre[v])[0x50] == 2);
                continue;
            }
            OK(!b->pre[v] && tone::write_veins(*b, base, i, fake_layer(64), fake_layer(i == 0 ? 65 : i == 1 ? 67 : 68)).empty() && b->pre[v] == b->pre[0] + v * tone::PRE);
            uint64_t mask = 0;
            float o = 0, s = 0;
            memcpy(&s, b->lay[v] + 0x50, 4), memcpy(&mask, b->lay[v], 8), memcpy(&o, b->ref[v] + 0x6C, 4);
            OK(mask == (i == 0 ? 778u : i == 1 ? 780u : 781u) && b->lay[v][8] == 1 && std::fabs(o * s - (i == 0 ? 0.24f : i == 1 ? 0.12f : 0.4f)) < 1e-6f && o <= 1 && b->pre[v] + tone::PRE <= reinterpret_cast<uintptr_t>(b) + tone::BLOCK);
        }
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
        OK(std::fabs(tone::melanin_of(40) - 0.2f) < 1e-6f && std::fabs(tone::melanin_of(-500) + 1.f) < 1e-6f && std::fabs(tone::melanin_of(-10) + 0.055f) < 1e-6f && !tone::melanin_of(0));
        tone::here().block = b, tone::values(tone::melanin_of(-20), tone::blood_of(50), tone::cold_of(30), tone::second_of(0.3f));
        float red = 0, other = 1, dark = 0, plain = 1, mix = 0;
        memcpy(&mix, b->mat[tone::REDS + 2] + 0x84, 4); OK(mix == -2.f && tone::second_of(-0.1f) == 0 && tone::second_of(0) == 0 && tone::second_of(0, 50) == -0.5f && tone::second_of(0.3f, 50) == -2.f && tone::second_of(0, 300) == -1.f);
        memcpy(&red, b->mat[1] + 0x88, 4), memcpy(&other, b->mat[1] + 0x78, 4), memcpy(&dark, b->mat[tone::REDS + 4] + 0x80, 4), memcpy(&plain, b->mat[tone::REDS + 4] + 0x88, 4);
        OK(std::fabs(red - 0.2f) < 1e-6f && std::fabs(other - 0.3f) < 1e-6f && std::fabs(dark + 0.12f) < 1e-6f && plain == 0 && tone::cold_of(500) == 1 && !tone::cold_of(-3));
        g_amount[VEINS] = 60; OK(!put_in(&G, &L, &P, tex, o) && g_missing == bits(VEINS));  // its mask is not loaded yet
        g_fake_loaded.insert(778); OK(put_in(&G, &L, &P, tex, o) && g_on == bits(VEINS) && at(tone::vein_id(0)) == 60);
        g_fake_loaded.insert(780), g_fake_loaded.insert(781);
        g_amount[ARM_VEINS] = 40, g_amount[BELLY_VEINS] = 30, g_amount[LEG_VEINS] = 20;  // each part has its own
        OK(put_in(&G, &L, &P, tex, o) && g_on == (bits(VEINS) | bits(ARM_VEINS) | bits(BELLY_VEINS) | bits(LEG_VEINS)) && at(tone::vein_id(0)) == 60 && at(tone::vein_id(1)) == 40 && at(tone::vein_id(2)) == 30 && at(tone::vein_id(3)) == 20);
        leg_kind(-1); OK(g_leg_kind == 4 && put_in(&G, &L, &P, tex, o) && at(tone::vein_id(3)) == -1 && at(tone::vein_id(7)) == 20);  // one drawing at a time, round and round
        leg_kind(5); OK(!g_leg_kind);
        chest_kind(1); OK(!put_in(&G, &L, &P, tex, o) || at(tone::vein_id(tone::CHEST_MORE)) == -1);  // its picture is not loaded yet
        g_fake_loaded.insert(790); OK(put_in(&G, &L, &P, tex, o) && at(tone::vein_id(0)) == -1 && at(tone::vein_id(tone::CHEST_MORE)) == 60 && vein_part(VEINS) == tone::CHEST_MORE);
        chest_kind(-1); OK(g_chest_kind == 1 && vein_part(VEINS) == tone::VEIN_PARTS - 1); chest_kind(0); OK(!vein_part(VEINS));
        {   // blue: half way, all the way and back to what the game has
            const uint8_t* m = b->mat[tone::VEIN];
            const auto num = [&](int at) { float f = 0; memcpy(&f, m + at, 4); return f; };
            uint8_t was[tone::MAT], alpha = m[0x8F];
            memcpy(was, m, sizeof was);
            tone::blue_all(100); OK(!memcmp(m + 0x8C, tone::BLUE, 3) && m[0x8F] == alpha && num(0x78) >= tone::BLUE_DRAWN && num(0x90) == 1);
            tone::blue_all(50); OK(m[0x8E] > was[0x8E] && m[0x8E] < tone::BLUE[2]);
            tone::blue_all(0); OK(!memcmp(m, was, sizeof was));
        }
        g_amount[VEINS] = 0; OK(put_in(&G, &L, &P, tex, o) && at(tone::vein_id(0)) == -1 && at(tone::vein_id(1)) == 40);
        g_amount[ARM_VEINS] = g_amount[BELLY_VEINS] = g_amount[LEG_VEINS] = 0;
        // one drawing of the areolas, the picker's; at nothing there is none; without a choice hers stay
        const uint32_t id4 = ids[4], a0 = skin_tables::AREOLA_1[0], a1 = skin_tables::AREOLA_1[1], f3 = 0x68c1525d, m1 = skin_tables::MARK_1[0];
        fake(a0, 1, 15, 0, 0.1f, 0), fake(a1, 1, 15, 0, 0.1f, 0), fake(f3, 1, 15, 0, 0.1f, 0), fake(m1, 1, 15, 0, 0.1f, 0), ids[5] = a0;
        OK(!put_in(&G, &L, &P, tex, o));
        pick(PICK_AREOLA, 1, a1), g_amount[AREOLA] = 40; OK(put_in(&G, &L, &P, tex, o) && at(a0) == -1 && at(a1) == 40);
        g_amount[AREOLA] = 0; OK(put_in(&G, &L, &P, tex, o) && at(a0) == -1 && at(a1) == -1 && at(1) == 50);
        // a copy drawn higher or lower gives way to the one that fits the nipples: hers without a choice, and the user's
        OK(std::size(skin_tables::AREOLA_1) == 9 && std::size(skin_tables::AREOLA_MOVED) == 24);
        for (const auto& m : skin_tables::AREOLA_MOVED) OK(in_place(m.layer) == m.at && in_place(m.at) == m.at && choice_at(PICK_AREOLA, 1, m.at) && choice_at(PICK_AREOLA, 1, m.layer) == choice_at(PICK_AREOLA, 1, m.at) && listed(m.layer) == PICK_AREOLA);
        const uint32_t up = 0x817696cf, fits = 0x184a1db7;  // Cleo's own
        fake(up, 1, 15, 0, 0.1f, 0), fake(fits, 1, 15, 0, 0.1f, 0);
        pick(PICK_AREOLA, 1, 0), g_amount[AREOLA] = 0, ids[5] = up; OK(put_in(&G, &L, &P, tex, o) && at(up) == -1 && at(fits) != -1);
        ids[4] = fits; OK(put_in(&G, &L, &P, tex, o) && at(up) == -1 && std::count(o.ids, o.ids + o.n, fits) == 1);
        OK(pick(PICK_AREOLA, 1, up) && g_pick[PICK_AREOLA][1] == fits); g_amount[AREOLA] = 30; OK(put_in(&G, &L, &P, tex, o) && at(up) == -1 && at(fits) == 30);
        ids[4] = id4, ids[5] = a0, pick(PICK_AREOLA, 1, a1), g_amount[AREOLA] = 0;
        // each sort has a bar of its own; the skin has four places for spots, and who does not fit is said
        g_amount[AREOLA] = 40, pick(PICK_SPOTS, 1, f3), g_amount[SPOTS] = 50, pick(PICK_MARK, 1, m1), g_amount[MARKS] = 60;
        OK(put_in(&G, &L, &P, tex, o) && at(a1) == 40 && at(f3) == 50 && at(m1) == 60 && !g_crowded);
        for (const int s : {16, 17}) { auto& v = g_fake[f3]; v[0x18 + s] = 0; }  // three places, as the game's
        OK(put_in(&G, &L, &P, tex, o) && at(a1) == 40 && at(f3) == 50 && at(m1) == -1 && g_crowded == (bits(MARKS) & 1u << (std::find_if(DETAILS, DETAILS + N, [](const Detail& d) { return d.what == MARKS && d.zone == 1; }) - DETAILS)));
        for (const What w : {AREOLA, SPOTS, MARKS}) g_amount[w] = 0;
        for (const int k : {PICK_AREOLA, PICK_SPOTS, PICK_MARK}) pick(k, 1, 0);
        ids[5] = 77;
        for (int k = 0; k < PICKS; ++k) for (int z = 0; z < 3; ++z) for (int i = 0; i < choices(k, z).n; ++i) { int zz = -1; OK(listed(choices(k, z).ids[i], &zz) == k && zz == z && (k == PICK_MARK) == (*mark_name(choices(k, z).ids[i]) != 0)); }  // in one list, once
        g_amount[WARM] = 50;
        OK(put_in(&G, &L, &P, tex, o) && (g_on & bits(WARM)) == bits(WARM) && !(g_on & bits(TONE)) && at(tone::RED_ID[0]) == 100 && at(tone::RED_ID[2]) == 100 && at(tone::DARK_ID[0]) == -1);
        g_amount[WARM] = 0, g_amount[COLD] = 40;  // the cold tint alone puts the whole-zone tints on as well
        OK(put_in(&G, &L, &P, tex, o) && (g_on & bits(WARM)) == bits(WARM) && at(tone::RED_ID[1]) == 100 && at(tone::DARK_ID[0]) == -1);
        g_amount[COLD] = 0, g_amount[HUE] = 15;  // the pigment mix alone puts the darker / lighter layers on
        OK(put_in(&G, &L, &P, tex, o) && (g_on & bits(TONE)) == bits(TONE) && at(tone::DARK_ID[2]) == 100 && at(tone::RED_ID[0]) == -1);
        g_amount[HUE] = 0, g_amount[TONE] = -5;
        OK(put_in(&G, &L, &P, tex, o) && (g_on & bits(TONE)) == bits(TONE) && at(tone::DARK_ID[0]) == 100 && at(tone::DARK_ID[4]) == 100 && at(tone::RED_ID[0]) == -1);
        for (auto& x : g_amount) x = 0;
        tone::here().block = nullptr, tone::values(0, 0, 0, 0);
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
    g_set[0].models[0] = 500, g_set[0].models[1] = 501;
    const auto sorted = [&](uint64_t model) { f.r = {reinterpret_cast<uint64_t>(&P), reinterpret_cast<uint64_t>(&L), 0, reinterpret_cast<uint64_t>(&G)}, f.a5 = tex, f.a6 = model; sort_cb(&f.r); return reinterpret_cast<List*>(f.r.r8); };
    OK(sorted(7) == &L && sorted(0) == &L);
    { std::vector<Complexion> v; OK(complexion_of(7, v) && !v.empty()); }  // ... and everybody else's is only looked at
    OK(sorted(500) != &L && sorted(501)->count == sorted(500)->count && reinterpret_cast<List*>(f.r.r9)->count == sorted(500)->count);
    {   // Jason's skin beside hers: his model, his pieces, his strengths and his own layers of colour; neither gets the other's
        g_set[1].models[0] = 600;
        { const Side one(1); skin::body(110, 111, 122); OK(!any() && sorted(600) == &L && ask(111).data == own); }
        OK(ask(11).count == 4 && sorted(500) != &L);
        { const Side one(1); g_amount[CELLULITE] = 30; }
        const auto pct_of = [&](uint64_t model, uint32_t id) { const List* a = sorted(model); const auto* p = reinterpret_cast<const List*>(f.r.r9); for (uint32_t i = 0; a != &L && i < a->count; ++i) if (a->data[i] == id) return static_cast<int>(p->data[i]); return -1; };
        OK(pct_of(600, 0xa4c3f474) == 30 && pct_of(500, 0xa4c3f474) == 51 && pct_of(600, 0xad9c3ca0) == -1 && g_amount[CELLULITE] == 51);
        OK(ask(122).count == 2 && ask(111).data == own && ask(22).count == 4);
        for (auto& x : g_amount) x = 0;
        OK(sorted(500) == &L && pct_of(600, 0xa4c3f474) == 30);
        for (int z = 0; z < 5; ++z) OK(tone::dark_id(z, 0) == tone::DARK_ID[z] && tone::dark_id(z, 1) != tone::DARK_ID[z] && id_of({0, z, TONE}, g_set[1]) == tone::dark_id(z, 1));
        for (int i = 0; i < tone::ALL; ++i) for (int k = 0; k < tone::ALL; ++k) OK(tone::id_at(i, 1) != tone::id_at(k, 0));
        { const Side one(1); for (auto& x : g_amount) x = 0; g_dirty = false; }
        g_set[1].models[0] = 0;
    }
    OK(sorted(500) == &L && ask(11).data == own && !skin::g_faults);
    g_world = old, g_shelf = nullptr, g_dirty = false;
    // a woman's zones keep their own strengths: Vicki's freckles are 30 on her face and 100 on her body
    {
        int za = -1, zb = -1;
        OK(listed(0x5b9f8599, &za) == PICK_SPOTS && listed(0x68c1525d, &zb) == PICK_SPOTS && za != zb);
        people::Person v;
        v.skin = {{0x5b9f8599, za, 30}, {0x68c1525d, zb, 100}};
        bring_skin(v, true, true);
        OK(g_amount[SPOTS] == 100 && g_share[PICK_SPOTS][za] == 30 && g_share[PICK_SPOTS][zb] == 100);
        OK(strength_of({0, za, SPOTS}) == 30 && strength_of({0, zb, SPOTS}) == 100);
        set(SPOTS, 50); OK(strength_of({0, za, SPOTS}) == 15 && strength_of({0, zb, SPOTS}) == 50);  // the bar moves both
        std::ostringstream o; settings_out(o); OK(o.str().find("share 2 " + std::to_string(za) + " 30") != std::string::npos);
        pick_step(PICK_SPOTS, za, 1); OK(g_share[PICK_SPOTS][za] == 100);  // the user's own choice: the whole bar
        settings_clear(); OK(g_share[PICK_SPOTS][zb] == 100 && !g_amount[SPOTS]);
        OK(settings_in("share 2 " + std::to_string(za) + " 30") && g_share[PICK_SPOTS][za] == 30);
        settings_clear(), g_dirty = false;
    }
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
        // nude: while the menu is open, and on through "Test in game" till the menu is opened again
        OK(!g_nude_now); at_row(In::Down, row_of(A_NUDE), 100), push_mouse(In::Up, 0, 0), menu_tick(); OK(g_nude_on && g_nude_now && slurp(g_dir / "people/active.txt").find("nude 1") != std::string::npos);
        at_row(In::Down, row_of(A_TRY), 100), push_mouse(In::Up, 0, 0), menu_tick(); OK(!g_menu.open && !g_grabbed && g_try_out && g_nude_now);
        g_now += 1, menu_tick(); OK(g_try_out && g_nude_now);
        on_key(nullptr, VK_F9, 1, 0), menu_tick(); OK(g_menu.open && !g_try_out && g_nude_now);
        back(In::Move), menu_tick(); OK(g_menu.hot && g_menu.open);
        back(In::Down), menu_tick(); OK(!g_menu.open && !g_grabbed && !g_nude_now);
        g_nude_on = false;
    }
    g_menu.tab = 0;
    // more rows than fit: the wheel moves the list, a click takes the row under it, the keys bring theirs into sight
    const auto kept = g_people;
    for (int i = 0; i < 30; ++i) { auto p = kept.back(); p.file = "x" + std::to_string(i), p.name = "Person " + std::to_string(i); g_people.push_back(p); }
    on_key(nullptr, VK_F9, 1, 0), menu_tick();
    to(A_PEOPLE), keys({VK_RETURN}); OK(g_menu.page == Page::People && g_menu.cur == 0 && g_menu.rows[1].act == A_FIND && g_menu.rows[2].head && g_menu.rows[3].act == A_OPEN);
    push_mouse(In::Wheel, 0, 0, -2), menu_tick(); OK(g_menu.top == 6);
    push_mouse(In::Wheel, 0, 0, -50), menu_tick(); OK(g_menu.top == static_cast<int>(g_menu.rows.size()) - at::SHOWN);
    picture((out / "menu_long.txt").string().c_str());
    const std::string file = g_menu.rows[g_menu.top + 4].file;
    at_row(In::Down, g_menu.top + 4, 100), push_mouse(In::Up, 0, 0), menu_tick(); OK(g_menu.page == Page::Person && g_menu.file == file);
    push_key(VK_ESCAPE), menu_tick(); OK(g_menu.page == Page::People && g_menu.rows[g_menu.cur].file == file && g_menu.cur >= g_menu.top && g_menu.cur < g_menu.top + at::SHOWN);
    push_key(VK_HOME), menu_tick(); OK(g_menu.top == 0 && g_menu.cur == 0);
    push_key(VK_UP), menu_tick(); OK(g_menu.cur == static_cast<int>(g_menu.rows.size()) - 1 && g_menu.top + at::SHOWN == static_cast<int>(g_menu.rows.size()));
    push_key(VK_DOWN), menu_tick(); OK(g_menu.cur == 0 && g_menu.top == 0);
    push_key(VK_DOWN), push_key(VK_DOWN), menu_tick();
    OK(g_menu.cur == 3 && g_menu.rows[2].head);  // over the heading
    g_people = kept, menu_close();
    g_view_w = 1920, g_view_h = 1080;
}
void tab_checks(const std::filesystem::path& out)
{
    OK(std::size(people::SLIDERS) == 42);
    std::set<uint32_t> ids;
    for (const auto& s : people::SLIDERS) { OK(ids.insert(s.up).second && (!s.down || ids.insert(s.down).second) && s.tab >= 0 && s.tab < TABS); if (s.down) OK(rule::in(GAME_OWNED, s.up) == rule::in(GAME_OWNED, s.down)); }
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
    push_mouse(In::Down, (at::X + 8 + at::TAB_W * (BOUNCE_TAB + 0.5f)) * s / g_view_w, (at::ROWS + 10) * s / g_view_h), push_mouse(In::Up, 0, 0), menu_tick(); OK(g_menu.tab == BOUNCE_TAB && g_menu.rows[1].act == A_BOUNCE);
    keys({VK_DOWN, VK_RIGHT, VK_RIGHT}); OK(jiggle::g_amount[jiggle::BREAST] == 10 && jiggle::any() && g_menu.rows[1].reset && slurp(g_dir / "people/active.txt").find("jiggle 0 10") != std::string::npos);
    keys({VK_DOWN, VK_DOWN, VK_LEFT}); OK(jiggle::g_amount[jiggle::SOFT] == 45 && g_menu.rows[3].reset);
    picture((out / "menu_bounce.txt").string().c_str());
    to(A_BOUNCE_CLEAR), keys({VK_RETURN}); OK(!jiggle::any() && jiggle::g_amount[jiggle::SOFT] == 50 && bounce_plain());
    jiggle::set(0, 500); OK(jiggle::g_amount[0] == 200); jiggle::set(0, 0), jiggle::set(9, 5);
    // the hat: its fit and hood DOFs on a tab of their own, kept and reset like the body sliders
    push_mouse(In::Down, (at::X + 8 + at::TAB_W * (HAT_TAB + 0.5f)) * s / g_view_w, (at::ROWS + 10) * s / g_view_h), push_mouse(In::Up, 0, 0), menu_tick();
    OK(g_menu.tab == HAT_TAB && g_menu.rows[0].act == A_TAB && g_menu.rows[1].head);
    to(A_SLIDE); OK(g_menu.rows[g_menu.cur].text == "Hat shift" && g_menu.rows[g_menu.cur].value == "0");
    keys({VK_RIGHT}); OK(g_sliders.count(0x04884f06) && g_shape.count(0x04884f06) && slurp(g_dir / "people/active.txt").find("slider 04884f06") != std::string::npos);
    keys({VK_DOWN}); OK(g_menu.rows[g_menu.cur].text == "Hat depth");
    keys({VK_LEFT}); OK(g_sliders.count(0x0d48d712) && std::fabs(g_shape[0x0d48d712] + 0.05f) < 0.01f);
    to(A_TAB_CLEAR), keys({VK_RETURN}); OK(!g_sliders.count(0x04884f06) && !g_sliders.count(0x0d48d712) && !g_shape.count(0x04884f06) && !g_shape.count(0x0d48d712));
    // the glasses pose: the game sets it from what she wears, unless the user overrides it here; Del goes back to the game's
    to(A_GLASSES); OK(g_menu.rows[g_menu.cur].text == "Glasses position" && g_menu.rows[g_menu.cur].value == "game's");
    keys({VK_RIGHT}); OK(g_sliders.count(GLASSES_POSE) && g_sliders[GLASSES_POSE] == 0.f && g_shape.count(GLASSES_POSE) && g_menu.rows[g_menu.cur].value == "down" && slurp(g_dir / "people/active.txt").find("slider 1192d2c0") != std::string::npos);
    keys({VK_RIGHT}); OK(g_sliders[GLASSES_POSE] == 1.f && g_shape[GLASSES_POSE] == 1.f && g_menu.rows[g_menu.cur].value == "raised");
    keys({VK_RIGHT}); OK(!g_sliders.count(GLASSES_POSE) && !g_shape.count(GLASSES_POSE) && g_menu.rows[g_menu.cur].value == "game's");
    keys({VK_LEFT}); OK(g_sliders.count(GLASSES_POSE) && g_sliders[GLASSES_POSE] == 1.f);
    keys({VK_DELETE}); OK(!g_sliders.count(GLASSES_POSE) && !g_shape.count(GLASSES_POSE));
    g_sliders[GLASSES_POSE] = 0.f, set_shape(), save_active(); OK(g_shape.count(GLASSES_POSE));
    to(A_TAB_CLEAR), keys({VK_RETURN}); OK(!g_sliders.count(GLASSES_POSE) && !g_shape.count(GLASSES_POSE));
    g_sliders.clear(), set_shape(), save_active();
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
    OK(g_donor.ready() && g_donor.off.count(g_salon.head) && !g_worn_ever.count(LUCIA_WHO.head));
    hold_donor(); OK(g_have.ready && donor_here());
    const Row want = wanted({{g_salon.head, 1}, {0x0493f95d, 1}, {0x02b84ee7, 0x44e21c90}});
    OK(rule::has(want, LUCIA_WHO.head) && rule::has(want, 0x492eee75) && !rule::has(want, g_salon.head) && rule::has(want, 0x0493f95d));  // her shape stays: it is how fat she is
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
// Her other layers: by number, switched on one by one; and undo
void others_checks()
{
    people::Person v;
    v.file = "x", v.name = "X", v.model = 0x1234, v.female = true, v.stature = 1.6f;
    uint32_t coat = tables::CLOTHES[0];
    v.items = {{0xe76ee9cc, people::BASE, 0x378ad10c}, {0xd8e95667, people::BASE, 0xea24b45e}, {0x0e906361, people::BASE, 0x3817131d}, {0x322b75c7, people::BASE, 0x44925bfd}, {coat, people::BASE, 0x3f50f104},
               {0x614a8cef, people::BASE, 0xb7f3eca1}, {0x535c3858, people::BASE, 0x6a110f78}, {0xb233fc57, people::BASE, 0x7c50ad43},
               {0x9349b1d7, people::BASE, 0x312fa0f1}, {anatomy::LUCIA_BODY_HAIR, people::BASE, 0x312fa0f1}};
    v.groups = {{0x535c3858, people::GROUP_BODY_SKIN}, {0xb233fc57, people::GROUP_HAIR}};
    const rule::Kinds none{};
    const auto o = people::other_layers(v, none);  // not her clothes, body, body hair, nails (by place) or hair (by group); body skin first
    OK(o.size() == 2 && o[0].h == 0x535c3858 && o[1].h == 0x9349b1d7);
    OK(std::string(people::layer_name(people::group(v, o[0].h))) == "Body skin" && std::string(people::layer_name(people::group(v, o[1].h))) == "Extra");
    OK(!rule::has(people::fit(v, none).donor.core, 0x535c3858));  // none comes across of itself
    v.extra = {0x535c3858, 0xb233fc57, coat};                     // hair and a coat cannot be chosen this way
    const auto f = people::fit(v, none);
    OK(f.no.empty() && rule::has(f.donor.core, 0x535c3858) && !rule::has(f.donor.core, 0x9349b1d7) && !rule::has(f.donor.core, 0xb233fc57) && !rule::has(f.donor.core, coat));
    {  // the nude view keeps a layer of hers that was switched on: it is her body, not clothing
        const auto keep = g_donor.core;
        OK(garment(0x9349b1d7));
        g_donor.core.push_back({0x9349b1d7, people::BASE});
        OK(!garment(0x9349b1d7));
        g_donor.core = keep;
    }
    {  // a layer kept on every body: over whoever's donor, saved with her, off again when it is no longer kept
        const auto donor = g_donor;
        const Item head{g_donor.head, 1};
        const std::string said = active_text();
        g_kept.clear();
        keep_piece({coat, people::BASE, 0x3f50f104}), keep_piece({0x535c3858, people::BASE, 0}); OK(g_kept.empty());  // no clothes, nothing without a place
        keep_piece({0x11111111, people::BASE, 0x6a110f78}), keep_piece({0x535c3858, people::BASE, 0x6a110f78});
        OK(g_kept.size() == 1 && is_kept(0x535c3858));  // one a place: the newest
        kept_changed();
        const Row on = wanted({head});
        OK(rule::has(on, 0x535c3858) && !g_donor.off.count(0x535c3858) && g_worn_ever.count(0x535c3858) && !garment(0x535c3858));
        OK(same_pieces(wanted(on), on));                       // steady
        OK(rule::has(nude(on), 0x22a15897) == rule::has(nude(wanted({head})), 0x22a15897));
        OK(active_text().find("keep 535c3858:44e21c90 6a110f78") != std::string::npos);
        g_lucia_own.off.clear(), use_donor(g_lucia_own, 0);    // also on Lucia herself
        OK(rule::has(wanted({{LUCIA_WHO.head, 1}}), 0x535c3858));
        use_donor(donor, g_kit);
        g_donor.core.push_back({0x9187134f, people::BASE});    // a layer of this woman's own at a place goes before a kept one
        keep_piece({0x22222222, people::BASE, place_now(0x9187134f)});
        OK(!place_now(0x9187134f) || !rule::has(wanted({head}), 0x22222222));
        std::istringstream f(active_text());
        const auto kept = g_kept;
        settings_clear(); OK(g_kept.empty());
        for (std::string l; !!std::getline(f, l);) settings_in(l);
        OK(g_kept == kept && !g_kept.empty());
        g_kept.clear(), use_donor(donor, g_kit);
        OK(g_donor.off.count(0x535c3858) && !rule::has(wanted(on), 0x535c3858));
        OK(active_text() == said);
    }
    {  // names: a shape layer says what it does, the rest say what they are
        const auto name = [&](uint32_t h, uint32_t at) { return layer_names::name(v, {h, people::BASE, at}); };
        OK(name(0x535c3858, 0x6a110f78) == "Upper arm fat -20 %" && name(0x9c73231c, 0xe52a2d00) == "Breast size +70 %" && name(0x55bc168d, 0x6dd0c267) == "Hip fat -40 %");
        OK(name(0x12345678, 0x7bea1930) == "Breast height" && name(0x12345678, 1) == "Extra");  // no step known: the slider's name alone
        for (const auto& pl : shape_layers::PLACES)
            OK(std::any_of(std::begin(people::SLIDERS), std::end(people::SLIDERS), [&](const auto& s) { return s.up == pl.slider; }));
        for (size_t i = 1; i < std::size(shape_layers::STEPS); ++i)
            OK(shape_layers::STEPS[i - 1].piece < shape_layers::STEPS[i].piece);
        auto w = v;
        w.drawn[0x9349b1d7] = 0xc873c356;
        std::stringstream f;
        people::write(f, w);
        OK(f.str().find("drawn 9349b1d7 c873c356") != std::string::npos);
    }
    {  // a skin layer by where its details go: a scar on the legs, freckles on the face; unknown ones stay plain and are asked for again
        static uint8_t pre[2][0x60], refs[2][0x80 * 29];
        for (int i = 0; i < 2; ++i) {
            memset(pre[i] + 0x18, 0xff, 29);
            const uint8_t* r = refs[i];
            memcpy(pre[i] + 0x40, &r, 8);
        }
        int spot = 0;
        while (skin::group_of(spot) != skin::SPOT) ++spot;
        pre[0][0x50] = 2, pre[0][0x18 + 20] = 1, refs[0][0x80 + 0x75] = 1;
        pre[1][0x50] = 0, pre[1][0x18 + spot] = 0, refs[1][0x75] = 1;
        const auto was = skin::g_world.layer;
        static bool there = false;
        skin::g_world.layer = [](uint32_t id) -> uintptr_t { return there && id - 5 < 2 ? reinterpret_cast<uintptr_t>(pre[id - 5]) : 0; };
        people::Person g = v;
        g.file = "list", g.items.resize(7), g.groups.clear(), g.extra.clear();
        for (uint32_t i = 0; i < 22; ++i)
            g.items.push_back({0x70000001 + i, people::BASE, 0x4758f393}), g.groups[0x70000001 + i] = people::GROUP_SKIN, g.drawn[0x70000001 + i] = i ? 5 : 6;
        OK(layer_names::name(g, g.items[7]) == "Skin layer");
        there = true;
        OK(layer_names::name(g, g.items[7]) == "Freckles or moles, face" && layer_names::name(g, g.items[8]) == "Scar or mark, legs");
        // the page is a plain list: a heading and a row a layer, each with its own number when two are called the same
        g_people.push_back(g);
        auto& m = g_menu;
        const auto page = std::pair{m.page, m.cur};
        const bool open = m.open;
        m.open = true, m.page = Page::Others, m.file = "list", m.cur = 0, m.top = 0, menu_rows();
        const int n = static_cast<int>(m.rows.size());
        const auto has = [&](const char* s) { return std::count_if(m.rows.begin(), m.rows.end(), [&](const MenuRow& r) { return r.text == s && r.act == A_OTHER; }); };
        OK(n >= 23 && m.rows[0].head && m.cur == 1 && has("Freckles or moles, face") == 1 && has("Scar or mark, legs 1") == 1 && has("Scar or mark, legs 21") == 1);
        const auto key = [&](int k) { menu_key(k), menu_rows(), menu_show_cur(); return m.cur; };
        OK(key(VK_DOWN) == 2 && key(VK_UP) == 1 && key(VK_UP) == n - 1 && m.top == n - at::SHOWN && key(VK_HOME) == 1 && m.top == 0);
        key(VK_RETURN); OK(m.rows[1].tick == 1);
        key(VK_RETURN); OK(m.rows[1].tick == 2);
        key(VK_RETURN); OK(m.rows[1].tick == 0);
        m.dirty = true;
        g_kept.clear(), g_people.pop_back(), skin::g_world.layer = was;
        m.open = open, m.page = page.first, m.file.clear(), menu_rows(), m.cur = page.second;
        std::error_code ec; fs::remove(people_dir() / L"list.txt", ec);
    }
    {  // a woman saved by 0.9.5, whose file has a line of its own: she reads as before
        std::stringstream f;
        people::write(f, v), f << "looked 1\n";
        const auto back = people::read(f);
        OK(back.items.size() == v.items.size() && back.extra == v.extra && back.groups == v.groups && back.dofs.size() == v.dofs.size() && back.skin.size() == v.skin.size());
    }
    {  // who is loaded for a piece the game does not know: the outfits known to have it, then the women of the bucket
        const auto kits = owners::g_nude_kits;
        const auto people = g_people;
        owners::g_nude_kits = {{0x5238feaf, {0x1111, 0x11}}, {0x61428a5a, {0x2222, 0x22}}, {0x5a39a8a2, {0x3333, 0x33}}}, g_people.clear();
        const auto salon = owners::kits_with(0x2dd24e78);
        OK(salon.size() == 1 && salon[0].model == 0x1111 && salon[0].outfit == 0x11 && owners::kits_with(0x768f20fb).size() == 3);
        g_people = {v};
        g_people[0].model = tables::WOMEN[0].model, g_people[0].outfit = 7;
        OK(owners::kits_with(0x768f20fb).size() == 3);
        if (people::allowed(g_people[0]).empty()) {
            const auto scar = owners::kits_with(0x9349b1d7);
            OK(scar.size() == 1 && scar[0].model == tables::WOMEN[0].model && scar[0].outfit == 7);
        }
        owners::g_nude_kits = kits, g_people = people;
        owners::g_wants.clear();
        owners::need(0x768f20fb, false); OK(owners::g_wants.size() == 1 && !owners::g_wants[0x768f20fb].missed);
        owners::need(0x768f20fb, true); OK(owners::g_wants.size() == 1 && owners::g_wants[0x768f20fb].missed && !owners::g_wants[0x768f20fb].in);
        owners::g_wants.clear();
        // every nipple and vulva but Lucia's has an outfit that brings it
        for (const uint32_t h : anatomy::NIPPLES)
            OK(h == anatomy::LUCIA_NIPPLES || std::any_of(std::begin(anatomy::OUTFIT_WITH), std::end(anatomy::OUTFIT_WITH), [&](const auto& o) { return o.body == h; }));
        for (const uint32_t h : anatomy::LOWERS)
            OK(std::any_of(std::begin(anatomy::OUTFIT_WITH), std::end(anatomy::OUTFIT_WITH), [&](const auto& o) { return o.body == h; }));
    }
    {  // the switch in the menu: off, on with her, on every body
        g_people.push_back(v), g_people.back().extra.clear();
        g_menu.file = "x";
        MenuRow r;
        r.act = A_OTHER, r.arg = 0x535c3858, r.arg2 = 0;
        const auto has = [&] { return person("x")->extra.count(0x535c3858) != 0; };
        menu_adjust(r, 1); OK(has() && !is_kept(0x535c3858));
        menu_adjust(r, 1); OK(has() && is_kept(0x535c3858));
        menu_adjust(r, 1); OK(!has() && !is_kept(0x535c3858));
        menu_adjust(r, -1); OK(has() && is_kept(0x535c3858));
        menu_adjust(r, -1); OK(has() && !is_kept(0x535c3858));
        g_people.pop_back(), g_menu.file.clear();
        std::error_code ec; fs::remove(people_dir() / L"x.txt", ec);
    }
    std::stringstream io; people::write(io, v);
    { const auto back = people::read(io); OK(back.extra == v.extra && back.groups == v.groups); }
    // undo: a step per change, a drag is one step
    g_undo.clear(), g_said = active_text();
    const int was = skin::g_amount[skin::SPOTS];
    g_now += 5, skin::set(skin::SPOTS, 40), save_active();
    g_now += 5, skin::set(skin::SPOTS, 60), save_active();
    g_now += 0.3, skin::set(skin::SPOTS, 70), save_active();
    OK(g_undo.size() == 2);
    undo(); OK(skin::g_amount[skin::SPOTS] == 40 && g_undo.size() == 1);
    undo(); OK(skin::g_amount[skin::SPOTS] == was && g_undo.empty());
    undo(); OK(g_say == "Nothing to undo." && skin::g_amount[skin::SPOTS] == was);
    g_now += 5;
}
void shape_checks()  // Lucia's own fat (0.9.16: gone when dressed, there when bare)
{
    const auto donor = g_donor;
    uint32_t coat = tables::CLOTHES[0];
    const uint32_t own = 0x9d40f390, shower = 0x22a15897, build = 0xc0177e17, belly = 0xc91ce06d;
    const auto shapes = [](const Row& r) { return std::count_if(r.begin(), r.end(), [](const Item& i) { return rule::body_shape(i.h); }); };
    const auto strip = [&] { std::erase_if(g_donor.core, [](const Item& i) { return rule::body_shape(i.h) || i.h == 0xc0177e17u; }); };
    const Item head{g_donor.head, 1}, c{coat, 2};
    g_nude = {}, g_nude_now = false, g_her_shape = {}, strip();
    g_donor.off.erase(build), g_donor.off.erase(belly);
    OK(shapes(wanted({head, c})) == 0);  // never seen with one: nothing made up
    for (const uint32_t s : BODY_SHAPES) {  // each of the game's: she gets another when she puts on weight or muscle
        const Row w = wanted({head, c, {s, people::BASE}});
        OK(rule::has(w, s) && shapes(w) == 1 && rule::has(w, coat) && same_pieces(wanted(w), w));
    }
    const Row w = wanted({head, c, {own, people::BASE}});
    // the nude view: her undressed shape alone, then her dressed one again
    Ped p; p.ptr = 78, p.on = -1, g_nude_now = true;
    const Row bare = wanted(for_menu(p, true, w));
    OK(g_nude.on && rule::has(bare, shower) && shapes(bare) == 1 && !rule::has(bare, coat));
    g_nude.id = 5, p.on = 5;
    OK(same_pieces(wanted(for_menu(p, true, bare)), bare));
    g_nude_now = false;
    const Row back = wanted(for_menu(p, true, bare));
    OK(rule::has(back, own) && shapes(back) == 1 && rule::has(back, coat) && same_pieces(back, w));
    p.on = 6; OK(for_menu(p, true, back) == back && !g_nude.on);
    // a Lucia who trained or put on weight: the shape the game gave her for it stays through the view
    {
        const Row strong = wanted({head, c, {0x4eec8703, people::BASE}});
        g_nude = {}, p.on = -1, g_nude_now = true;
        const Row sn = wanted(for_menu(p, true, strong)); OK(g_nude.on && rule::has(sn, 0x4eec8703) && shapes(sn) == 1 && !rule::has(sn, coat));
        g_nude.id = 5, p.on = 5, g_nude_now = false;
        OK(same_pieces(wanted(for_menu(p, true, sn)), strong));
        g_nude = {}, g_her_shape = {}, wanted(w);
    }
    // a game that dresses her in the undressed shape itself keeps that one through the view
    const Row s = wanted({head, c, {shower, people::BASE}});
    p.on = -1, g_nude_now = true;
    const Row sb = wanted(for_menu(p, true, s)); OK(shapes(sb) == 1 && rule::has(sb, shower));
    g_nude.id = 5, p.on = 5, g_nude_now = false;
    OK(same_pieces(wanted(for_menu(p, true, sb)), s));
    g_nude = {};
    // "Her build": the woman's instead of Lucia's, and Lucia's again when it is switched off
    wanted(w);
    for (const uint32_t theirs : {build, belly}) {
        g_donor.core.push_back({theirs, people::BASE});
        const Row on = wanted(w);
        OK(rule::has(on, theirs) && !rule::has(on, own) && !rule::worn(w, g_donor, g_cfg.rule, g_kinds) && rule::worn(on, g_donor, g_cfg.rule, g_kinds));
        g_donor.core.pop_back(), g_donor.off.insert(theirs);
        const Row off = wanted(on);
        OK(rule::has(off, own) && !rule::has(off, theirs) && shapes(off) == 1);
        g_donor.off.erase(theirs);
    }
    {   // the kind of body the user chose goes before her shape, or the game draws the muscles of her shape; as she is: as the game has it
        const auto at = [](const Row& r, auto is) { return std::find_if(r.begin(), r.end(), is) - r.begin(); };
        const auto shape = [](const Item& i) { return rule::body_shape(i.h); };
        const auto kind = [](const Item& i) { return body_variants::known(i.h); };
        const int was = skin::g_body_variant.load();
        const Row game{head, {0x7a9cf563, people::BASE}, c, {0x806b7d17, people::BASE}, {0x2d338191, people::BASE}};
        skin::g_body_variant = 0; OK(choice_first(game) == game);
        for (int v = 1; v <= 3; ++v) {
            skin::g_body_variant = v;
            const Row r = choice_first(game); OK(same_pieces(r, game) && at(r, kind) < at(r, shape) && choice_first(r) == r && r[0] == game[0]);
        }
        OK(choice_first({head, {0x7a9cf563, people::BASE}, c}) == Row({head, {0x7a9cf563, people::BASE}, c}));  // a body of one kind only
        const Row menu = wanted({head, c, {0x7a9cf563, people::BASE}}); OK(rule::has(menu, 0x7a9cf563) && (std::none_of(menu.begin(), menu.end(), kind) || at(menu, kind) < at(menu, shape)));
        skin::g_body_variant = was;
        // a copy the mod made comes with the shape Lucia started with: it gets hers, and hers stays hers
        OK(g_her_shape.h == 0x7a9cf563u);
        const Row copy = wanted({head, c, {0x9d40f390, people::BASE}}, From::Copy); OK(rule::has(copy, 0x7a9cf563) && shapes(copy) == 1 && g_her_shape.h == 0x7a9cf563u);
        const Row old = wanted({head, c, {0x9d40f390, people::BASE}}, From::Old); OK(rule::has(old, 0x9d40f390) && shapes(old) == 1 && g_her_shape.h == 0x7a9cf563u);
        wanted({head, c, {0x4eec8703, people::BASE}}); OK(g_her_shape.h == 0x4eec8703u);  // she trained: hers is another now
        wanted(w);
    }
    g_cfg.rule.drop.insert(own); OK(shapes(wanted(w)) == 0); g_cfg.rule.drop.erase(own);  // the user's list still rules
    g_lucia_own.off.clear(), use_donor(g_lucia_own, 0);  // and on Lucia herself
    OK(rule::has(wanted({{LUCIA_WHO.head, 1}, c, {own, people::BASE}}), own));
    g_her_shape = {}, use_donor(donor, g_kit);
}
void nude_checks()
{
    const auto with_build = g_donor;
    OK(rule::brings_shape(g_donor) && !rule::has(nude({{g_donor.head, 1}}), NUDE_SKIN[1].h));  // a build of her own: not Lucia's undressed shape
    std::erase_if(g_donor.core, [](const Item& i) { return i.h == 0xc0177e17u; });
    uint32_t coat = 0, boots = 0;
    for (const uint32_t h : tables::CLOTHES) { if (!coat) coat = h; else if (!boots) { boots = h; break; } }
    const Item head{g_donor.head, 1}, c{coat, 2}, b{boots, 3};
    const Item nipples{anatomy::LUCIA_NIPPLES, 0x44e21c90}, hair{anatomy::LUCIA_BODY_HAIR, 0x44e21c90};
    const auto bare_of = [](const Row& r) { return std::any_of(r.begin(), r.end(), [](const Item& i) { return rule::anatomy_piece(i.h); }); };
    Ped p; p.ptr = 77;
    const Row hers{head, c, b}, bare{head, nipples, hair, NUDE_SKIN[0], NUDE_SKIN[1]};
    g_nude = {}, g_nude_now = false;
    OK(for_menu(p, true, hers) == hers && !g_nude.on);
    g_nude_now = true;  // her clothes come off; her nipples and pubic hair show
    OK((for_menu(p, true, hers) == bare) && g_nude.on && (g_nude.clothes == Row{c, b}) && g_nude.bare.empty());
    const Row want = wanted(bare);  // the rule makes the nipples the ones that fit the donor's body, and adds her vulva
    OK(rule::has(want, g_donor.bare.nipples) && !rule::has(want, anatomy::LUCIA_NIPPLES) && rule::has(want, anatomy::LUCIA_BODY_HAIR));
    OK(!g_donor.bare.lower || rule::has(want, g_donor.bare.lower));
    OK(rule::has(want, NUDE_SKIN[0].h) && rule::has(want, NUDE_SKIN[1].h));  // the skin of her undressed look stays on
    g_nude.id = 5; OK((for_menu(p, true, hers) == bare) && g_nude.id == 5);  // still loading
    p.on = 5; OK(for_menu(p, true, want) == nude(want) && same_pieces(wanted(for_menu(p, true, want)), want));  // ours is on: it stays as it is
    OK(same_pieces(garments(for_menu(p, false, want)), Row{c, b}) && !bare_of(for_menu(p, false, want)) && !rule::has(for_menu(p, false, want), NUDE_SKIN[0].h));  // the player is Jason now: her clothes back
    g_nude_now = false;  // the menu closes: her clothes come back and the anatomy goes again
    const Row back = for_menu(p, true, want);
    OK(same_pieces(garments(back), Row{c, b}) && !bare_of(back) && g_nude.on && !rule::has(back, NUDE_SKIN[0].h));
    p.on = 6; OK(for_menu(p, true, hers) == hers && !g_nude.on);
    // switching women while nude: the last look had no nipples (or another's); hers come all the same
    g_nude = {}, p.on = -1, g_nude_now = true, for_menu(p, true, hers), g_nude.id = 12, p.on = 12;
    const Row lost{head, hair, NUDE_SKIN[0], NUDE_SKIN[1]};
    OK(for_menu(p, true, lost) == bare && rule::has(wanted(for_menu(p, true, lost)), g_donor.bare.nipples));
    p.on = 13; OK(for_menu(p, true, lost) == bare);  // a new outfit of ours, still nude
    g_nude_now = false, g_nude = {}, p.on = -1;
    OK(g_lucia_own.bare.nipples == anatomy::LUCIA_NIPPLES);  // Lucia herself bare: her own nipples
    // what the game had bare (a topless dancer's own nipples) comes back with her clothes, and nothing more
    const Item own{0x768f20fb, 0x44e21c90};
    const Row topless{head, c, own};
    g_nude = {}, p.on = -1, g_nude_now = true;
    OK((for_menu(p, true, topless) == bare) && (g_nude.bare == Row{own}) && (g_nude.clothes == Row{c}));
    g_nude_now = false;
    const Row again = for_menu(p, true, want);
    OK(rule::has(again, own.h) && rule::has(again, c.h) && !rule::has(again, anatomy::LUCIA_NIPPLES) && !rule::has(again, anatomy::LUCIA_BODY_HAIR));
    // a piece under the clothes that no list of clothes has: off for the nude view, back after it
    const Item odd{0x41102f7b, 0x44e21c90};
    OK(garment(odd.h) && !garment(g_donor.head) && !garment(0x02b84ee7));
    const Row dressed{odd, head, c};
    g_nude = {}, p.on = -1, g_nude_now = true;
    OK((for_menu(p, true, dressed) == bare) && (g_nude.clothes == Row{odd, c}));
    g_nude.id = 3, p.on = 3; OK(for_menu(p, true, bare) == bare);
    g_nude_now = false; OK(same_pieces(garments(for_menu(p, true, bare)), Row{odd, c}));
    p.on = 4; OK(for_menu(p, true, dressed) == dressed && !g_nude.on);
    // a woman switched to while nude brings a layer that looks like clothes: her clothes stay the ones she took off, and come back
    g_nude = {}, p.on = -1, g_nude_now = true;
    for_menu(p, true, hers);
    const Row other{head, odd, nipples};
    OK(for_menu(p, true, other) == nude(other) && (g_nude.clothes == Row{c, b}));
    g_nude_now = false;
    const Row off = for_menu(p, true, other);
    OK(same_pieces(garments(off), Row{c, b}) && g_nude.on && !rule::has(off, odd.h));
    // clothes the game itself puts on her while nude take their place
    uint32_t third = 0;
    for (const uint32_t h : tables::CLOTHES) if (h != coat && h != boots) { third = h; break; }
    g_nude_now = true;
    const Row redressed{head, {third, 4}};
    OK(for_menu(p, true, redressed) == nude(redressed) && (g_nude.clothes == Row{{third, 4}}));
    g_nude_now = false, g_nude = {}, p.on = -1;
    // her own skin stays: a body skin of hers keeps Lucia's undressed one off; the nipple layer gives way to the freckle picker's top
    people::Person* lp = person(g_look);
    OK(lp != nullptr);
    if (lp) {
        g_donor.core.push_back(odd), lp->groups[odd.h] = people::GROUP_BODY_SKIN;
        const Row n = nude(Row{head, odd});
        OK(rule::has(n, odd.h) && !rule::has(n, NUDE_SKIN[1].h) && rule::has(n, NUDE_SKIN[0].h));
        lp->groups.erase(odd.h), g_donor.core.pop_back();
    }
    OK(rule::has(nude(Row{head}), NUDE_SKIN[0].h) && rule::has(nude(Row{head}), NUDE_SKIN[1].h));
    skin::pick(skin::PICK_SPOTS, 1, skin::choices(skin::PICK_SPOTS, 1).ids[0]); OK(rule::has(nude(Row{head}), NUDE_SKIN[0].h));  // freckles are no areolas
    skin::pick(skin::PICK_SPOTS, 1, 0), skin::pick(skin::PICK_AREOLA, 1, skin::choices(skin::PICK_AREOLA, 1).ids[0]);
    OK(!rule::has(nude(Row{head}), NUDE_SKIN[0].h) && rule::has(nude(Row{head}), NUDE_SKIN[1].h));
    skin::pick(skin::PICK_AREOLA, 1, 0);
    // the switch is kept; the bikini lines of before are read and forgotten
    {
        std::ofstream f(g_dir / "people/active.txt");
        f << "look salon\nshape salon\nbikini 1\nsuitname Red one\nsuit 2db3d228:44e21c90\n";
    }
    g_nude_on = true, read_people(); OK(!g_nude_on);
    g_nude_on = true, save_active(), g_nude_on = false, read_people(); OK(g_nude_on && slurp(g_dir / "people/active.txt").find("bikini") == std::string::npos);
    g_nude_on = false, save_active();
    g_nude = {}, g_nude_now = false, p.on = -1;
    OK(cover_of(0xa997270c) == 1 && cover_of(0x768bc00a) == 2 && cover_of(0x1fa32872) == 3 && !cover_of(0xb82d0dba));
    // a load: the hook's work without a game
    g_epoch = 4, g_nude.on = true, g_loading = false;
    g_base = 0x10000;
    HookRegs r{0, 0, 8, g_base + RVA_SESSION};
    r.rdx = 4, session_cb(&r); OK(g_epoch == 4);
    r.rdx = 8, session_cb(&r); OK(g_epoch == 5 && g_loading && !g_nude.on && iris::quiet > g_now && !g_faults);
    OK(TryAcquireSRWLockExclusive(&g_mx)); ReleaseSRWLockExclusive(&g_mx);
    g_base = 0, g_loading = false, g_donor = with_build;
}
// A made-up game image: at the places of the functions the mod calls there are jumps to ours.
struct FakeGame {
    uint8_t* at = nullptr;
    explicit FakeGame(std::initializer_list<std::pair<uint64_t, void*>> sites, uint64_t top = 0)
    {
        for (const auto& [rva, f] : sites) top = std::max(top, rva + 0x1000);
        at = static_cast<uint8_t*>(VirtualAlloc(nullptr, top + 0x1000, MEM_RESERVE, PAGE_EXECUTE_READWRITE));
        for (const auto& [rva, f] : sites) {
            VirtualAlloc(at + rva, 16, MEM_COMMIT, PAGE_EXECUTE_READWRITE);
            const uint8_t mov[2] = {0x48, 0xb8}, jmp[2] = {0xff, 0xe0};
            memcpy(at + rva, mov, 2), memcpy(at + rva + 2, &f, 8), memcpy(at + rva + 10, jmp, 2);
        }
        g_base = reinterpret_cast<uintptr_t>(at);
    }
    ~FakeGame() { g_base = 0, VirtualFree(at, 0, MEM_RELEASE); }
};
// The search over every woman, and one fetched: a made-up world with Jason in it, a woman beside him, and VISE's call.
struct World {
    struct alignas(16) Ped { uint8_t b[0x100]; } peds[4] = {};
    uint8_t arch[4][0x80] = {};
    uint32_t slots[4] = {}, turn = 0;  // (a slot's state is another one for each person who gets it)
    vise::Vec3 at[4] = {};
    RawPool pool{};
    RawPool* pool_at = &pool;
    int made = 0, gone = 0, released = 0, frozen = 0;
    bool loads = true, comes = true, nude = false;
    uint32_t says = 0;
    void put(int i, uint64_t model, vise::Vec3 v)
    {
        const auto a = reinterpret_cast<uintptr_t>(arch[i]);
        memcpy(peds[i].b + 0x20, &a, 8), memcpy(arch[i] + 0x60, &model, 8), slots[i] = ++turn << 1 | 1, at[i] = v;
    }
} g_world_now;
vise_status_t world_call(void*, uint64_t native, vise_native_ctx_v1* c)
{
    namespace V = vise::natives;
    auto& w = g_world_now;
    const auto ret = [&](uint64_t v) { c->returns[0] = v, c->return_count = 1; return VISE_OK; };
    const auto ped = [&](uint64_t p) { return static_cast<int>((p - reinterpret_cast<uintptr_t>(w.peds)) / sizeof(World::Ped)); };
    if (native == nat::DOES_ENTITY_EXIST) return ret(ped(c->args[0]) >= 0 && ped(c->args[0]) < 4 && w.slots[ped(c->args[0])]);
    if (native == nat::GET_ENTITY_COORDS) {
        const auto v = w.at[ped(c->args[0])];
        c->returns[0] = std::bit_cast<uint32_t>(v.x) | uint64_t(std::bit_cast<uint32_t>(v.y)) << 32, c->returns[1] = std::bit_cast<uint32_t>(v.z), c->return_count = 2;
        return VISE_OK;
    }
    if (native == V::PED::IS_PED_HUMAN) return ret(1);
    if (native == V::PED::IS_PED_MALE) return ret(0);
    if (native == V::STREAMING::HAS_MODEL_LOADED) return ret(w.loads);
    if (native == V::STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED) return ++w.released, ret(1);
    if (native == V::ENTITY::FREEZE_ENTITY_POSITION) return ++w.frozen, ret(1);
    if (native == VISE_CREATE_PED) {
        OK(c->arg_count == 4 && c->args[0] == tables::WOMEN[g_fetch.at].model && std::bit_cast<float>(static_cast<uint32_t>(c->args[2])) == 10 + FETCH_UP);
        ++w.made;
        if (w.comes) w.put(3, c->args[0], {1, 2, 10 + FETCH_UP});
        return ret(1);
    }
    if (native == V::PED::DELETE_PED) {
        OK(!(c->args[0] & 15) && ped(*reinterpret_cast<uint64_t*>(c->args[0])) == 3);  // never anybody but the one that was made
        w.slots[3] = 0, ++w.gone;
        return ret(1);
    }
    if (native == crowd::MATCHES) return ret(c->args[2] == crowd::NUDE && w.nude);
    if (native == crowd::SPEAKS) return ret(ped(c->args[0]) == 1 ? w.says : 0);
    if (native == crowd::RECEIVED) return ret(c->args[2] == 77 && c->args[3] == 5000);
    if (native == crowd::INSULTS) return ret(ped(c->args[0]) == 1 && ped(c->args[2]) == 0);
    return VISE_ERR_NOT_SUPPORTED;
}
// The pause menu's copy of her: the tick stands still, and she gets the woman's proportions after the game's pose routine.
struct Rig {  // from a person to her controls, as the game has them
    uint8_t ent[0x200] = {}, x[0x20] = {}, obj[0x200] = {}, part[0x40] = {}, comp[0x100] = {}, store[0x100] = {}, list[3][12] = {};
    float frame[3] = {};
    void link(float a, float b, float c)
    {
        const auto at = [](const void* q) { return reinterpret_cast<uintptr_t>(q); };
        const auto ptr = [](uint8_t* where, uintptr_t v) { memcpy(where, &v, 8); };
        ptr(ent + 0xA0, at(x)), ptr(x + 8, at(obj)), ptr(obj + 0xA0, at(part)), ptr(part + 0x18, at(comp)), ptr(comp + 0x10, at(store));
        ptr(store + 0x20, at(list)), ptr(store + 0x68, at(frame));
        const uint32_t n = 3, ids[3] = {0x07608fb2, 0x37e2fe88, 0x860a629a};  // two of the woman's, and Lucia's own belly muscle
        memcpy(store + 0x50, &n, 4);
        for (uint16_t i = 0; i < 3; ++i) memcpy(list[i], &ids[i], 4), memcpy(list[i] + 4, &DOF_BODY, 4), memcpy(list[i] + 10, &i, 2);
        frame[0] = a, frame[1] = b, frame[2] = c;
    }
} g_bodies[4];
int g_set = 0;
void pause_checks()
{
    OK(made_for_a_pause(5000, 5000, 5300) && made_for_a_pause(3100, 5000, 9000) && made_for_a_pause(60000, 5000, 90000));  // as the tick stopped, or later
    OK(!made_for_a_pause(5000, 5000, 5299) && !made_for_a_pause(3000, 5000, 9000) && !made_for_a_pause(0, 5000, 9000) && !made_for_a_pause(100, 0, 9000));
    static World w;
    const FakeGame game{{{S_ENTITY_FROM_ID.rva, reinterpret_cast<void*>(+[](uint32_t i) -> uintptr_t { return i < 4 ? reinterpret_cast<uintptr_t>(g_bodies[i].ent) : 0; })},
                         {S_SET_FLOAT_PARAM.rva, reinterpret_cast<void*>(+[](uintptr_t s, uint32_t id, float v) {
                              for (auto& b : g_bodies)
                                  if (reinterpret_cast<uintptr_t>(b.store) == s) b.frame[id == 0x07608fb2 ? 0 : id == 0x37e2fe88 ? 1 : 2] = v;
                              ++g_set;
                          })}}, 0x0ABC5000};
    for (const uint32_t rva : {RVA_PLAYER_PED, RVA_PED_POOL, RVA_TYPE1, RVA_TYPE2, RVA_TYPE3}) VirtualAlloc(game.at + rva, 64, MEM_COMMIT, PAGE_READWRITE);
    w.pool.storage = reinterpret_cast<uintptr_t>(w.peds), w.pool.stride = sizeof(World::Ped), w.pool.capacity = 4, w.pool.slots = reinterpret_cast<uintptr_t>(w.slots), w.pool.mask = 1;
    const auto who = [&](int i) { return reinterpret_cast<uintptr_t>(&w.peds[i]); };
    const uintptr_t me = who(0), pool = reinterpret_cast<uintptr_t>(&w.pool), her = reinterpret_cast<uintptr_t>(w.arch[0]);
    memcpy(game.at + RVA_PLAYER_PED, &me, 8), memcpy(game.at + RVA_PED_POOL, &pool, 8);
    const auto peds = g_peds;
    const auto shape = g_shape;
    const auto state = g_state;
    const auto tick = g_tick_ms.load();
    const uintptr_t lucia = g_lucia[0];
    const double now = g_now;
    const bool loading = g_loading, enabled = g_cfg.enabled;
    g_lucia[0] = her, g_peds.clear(), g_loading = false, g_cfg.enabled = true, g_state = State::Run;
    g_shape = {{0x07608fb2, 0.68f}, {0x37e2fe88, 0.f}};
    const ULONGLONG ms = GetTickCount64(), last = ms - 1000;
    for (uint32_t i = 0; i < 4; ++i) {  // the played one, the menu's copy, a Lucia of the world, somebody whose place the game took back
        w.put(static_cast<int>(i), 1, {}), memcpy(w.peds[i].b + 0x20, &her, 8), memcpy(w.peds[i].b + 0x9C, &i, 4), g_bodies[i].link(0.f, 1.f, 0.5f);
        g_peds.push_back({}), g_peds.back().ptr = who(static_cast<int>(i)), g_peds.back().ours = true, g_peds.back().dressed = i == 2 ? last - 60000 : ms - 500;
    }
    w.slots[3] = 0;
    const auto all = [&](std::initializer_list<float> a) { int i = 0; bool ok = true; for (const float v : a) ok = ok && g_bodies[i++].frame[0] == v; return ok; };
    g_tick_ms.store(ms), shapes_while_paused(); OK(!g_set);  // in play: the tick's own work
    g_tick_ms.store(last), g_loading = true, shapes_while_paused(); OK(!g_set);
    Sleep(130), g_loading = false, g_peds[1].ours = false, shapes_while_paused(); OK(!g_set);  // not in our clothes
    Sleep(130), g_peds[1].ours = true, shapes_while_paused();
    OK(g_set == 2 && all({0.f, 0.68f, 0.f, 0.f}) && g_bodies[1].frame[1] == 0.f && g_bodies[1].frame[2] == 0.5f);  // hers; Lucia's own muscle stays
    OK(g_bodies[0].frame[1] == 1.f && g_bodies[2].frame[1] == 1.f && g_bodies[3].frame[1] == 1.f && g_peds[1].told);
    shapes_while_paused(), Sleep(130), shapes_while_paused(); OK(g_set == 2);  // on already: nothing is written again
    g_bodies[1].link(0.f, 1.f, 0.5f), Sleep(130), shapes_while_paused(); OK(g_set == 4 && g_bodies[1].frame[0] == 0.68f);  // the game put its own back
    AcquireSRWLockExclusive(&g_mx);
    g_bodies[1].link(0.f, 1.f, 0.5f), Sleep(130);
    std::thread([] { shapes_while_paused(); }).join(); OK(g_set == 4);  // somebody else is at it: not waited for
    ReleaseSRWLockExclusive(&g_mx);
    std::thread([] { shapes_while_paused(); }).join(); OK(g_set == 6 && !g_faults);
    g_peds = peds, g_shape = shape, g_state = state, g_tick_ms.store(tick), g_lucia[0] = lucia, g_now = now, g_loading = loading, g_cfg.enabled = enabled;
}
// Lucia's copy for the menu while Jason is played: made, placed, shown, and always taken away again.
struct Stage {
    bool mission = false, answers = true, loads = true, comes = true, stubborn = false, car = false;
    int made = 0, asked_gone = 0, seen = -1, alpha = 0, frozen = 0, blocked = 0;  // blocked: how many places are behind a wall
    vise::Vec3 at{};
} g_stage;
World g_copy_world;
vise_status_t copy_call(void*, uint64_t native, vise_native_ctx_v1* c)
{
    namespace V = vise::natives;
    auto& w = g_copy_world;
    auto& s = g_stage;
    const auto ret = [&](uint64_t v) { c->returns[0] = v, c->return_count = 1; return VISE_OK; };
    const auto who = [&](uint64_t p) { return static_cast<int>((p - reinterpret_cast<uintptr_t>(w.peds)) / sizeof(World::Ped)); };
    const auto f = [](uint64_t v) { return std::bit_cast<float>(static_cast<uint32_t>(v)); };
    if (native == copy::MISSION_ACTIVE) return s.answers ? ret(s.mission) : VISE_ERR_NOT_SUPPORTED;
    if (native == nat::DOES_ENTITY_EXIST) return ret(who(c->args[0]) >= 0 && who(c->args[0]) < 4 && w.slots[who(c->args[0])]);
    if (native == nat::GET_ENTITY_COORDS) {
        const auto v = w.at[who(c->args[0])];
        c->returns[0] = std::bit_cast<uint32_t>(v.x) | uint64_t(std::bit_cast<uint32_t>(v.y)) << 32, c->returns[1] = std::bit_cast<uint32_t>(v.z), c->return_count = 2;
        return VISE_OK;
    }
    if (native == V::ENTITY::GET_ENTITY_HEADING) return ret(0);
    if (native == V::STREAMING::HAS_MODEL_LOADED) { OK(c->args[0] == rule::who->model); return ret(s.loads); }
    if (native == V::PED::GET_VEHICLE_PED_IS_USING) return c->returns[0] = s.car, c->returns[1] = s.car, c->return_count = 2, VISE_OK;
    if (native == VISE_CREATE_PED) {
        OK(c->args[0] == rule::who->model); ++s.made;
        s.at = {f(c->args[1]), f(c->args[1] >> 32), f(c->args[2])};
        const uintptr_t her = (g_side ? g_jason : g_lucia)[0];
        if (s.comes) w.put(3, 1, s.at), memcpy(w.peds[3].b + 0x20, &her, 8);
        return ret(1);
    }
    if (native == V::ENTITY::SET_ENTITY_COORDS_NO_OFFSET) { OK(c->arg_count == 8 && who(c->args[0]) == 3); return w.at[3] = s.at = {f(c->args[2]), f(c->args[2] >> 32), f(c->args[3])}, VISE_OK; }
    if (native == V::ENTITY::HAS_ENTITY_CLEAR_LOS_TO_ENTITY) { OK(c->arg_count == 6); return ret(s.blocked-- <= 0); }
    if (native == V::ENTITY::SET_ENTITY_VISIBLE) { OK(who(c->args[0]) == 3); return s.seen = c->args[2] != 0, VISE_OK; }
    if (native == V::ENTITY::SET_ENTITY_ALPHA) { OK(who(c->args[0]) == 3); return s.alpha = static_cast<int>(c->args[2]), VISE_OK; }
    if (native == V::ENTITY::FREEZE_ENTITY_POSITION) { OK(who(c->args[0]) == 3); return ++s.frozen, VISE_OK; }
    if (native == V::PED::DELETE_PED) {
        OK(!(c->args[0] & 15) && who(*reinterpret_cast<uint64_t*>(c->args[0])) == 3);  // never Jason, nor the game's own Lucia
        if (++s.asked_gone, !s.stubborn) w.slots[3] = 0;
        return VISE_OK;
    }
    return ret(0);
}
void copy_checks(const std::filesystem::path& out, int side)  // 0: Jason is played and Lucia is shown; 1: the other way round
{
    const Side one(side);
    const int menu_side = std::exchange(g_menu_side, side);
    g_stage = {}, g_copy_world = {}, g_copy = {}, g_leaving = {};
    uintptr_t &shown_model = (side ? g_jason : g_lucia)[0], &played_model = (side ? g_lucia : g_jason)[0];
    const uintptr_t played_was = played_model;
    for (int k = 0; k < copy::NSPOTS; ++k)  // always beside him, whichever way he looks
        for (float a = -3; a < 3.1f; a += 0.5f) {
            const auto p = copy::spot_at({10, 20, 5}, a, k);
            const float d = std::hypot(p.x - 10, p.y - 20);
            OK(d > 1.4f && d < 1.7f && p.z == 5);
        }
    OK(copy::spot_at({0, 0, 0}, 0, 0).x == -1.5f && copy::spot_at({0, 0, 0}, 0, 1).y == 1.6f);  // to his left; ahead of him
    static vise_host_api_v1 host{};
    host.size = sizeof host, host.abi_major = 1, host.abi_minor = VISE_ABI_MINOR, host.invoke_native = &copy_call;
    const auto before = g_host;
    const auto peds = g_peds;
    const auto photos = g_photos;
    const auto nude = g_nude;
    const uintptr_t lucia = shown_model;
    const bool loading = g_loading, saving = g_saving, plain = g_plain, enabled = g_cfg.enabled, camera = g_cfg.camera, tag = g_lower_tag;
    {
        const FakeGame game{{{S_ENTITY_TO_GUID.rva, reinterpret_cast<void*>(+[](void* p, vise::NativeHandle* h, int) { *h = {reinterpret_cast<uint64_t>(p), 1}; })}}, 0x0ABC5000};
        auto& w = g_copy_world;
        auto& s = g_stage;
        for (const uint32_t rva : {RVA_PLAYER_PED, RVA_PED_POOL}) VirtualAlloc(game.at + rva, 64, MEM_COMMIT, PAGE_READWRITE);
        w.pool.storage = reinterpret_cast<uintptr_t>(w.peds), w.pool.stride = sizeof(World::Ped), w.pool.capacity = 4, w.pool.slots = reinterpret_cast<uintptr_t>(w.slots), w.pool.mask = 1;
        const auto who = [&](int i) { return reinterpret_cast<uintptr_t>(&w.peds[i]); };
        const uintptr_t jason = who(0), pool = reinterpret_cast<uintptr_t>(&w.pool), her = reinterpret_cast<uintptr_t>(w.arch[1]);
        memcpy(game.at + RVA_PLAYER_PED, &jason, 8), memcpy(game.at + RVA_PED_POOL, &pool, 8);
        g_host = vise::Host(&host), shown_model = her, played_model = reinterpret_cast<uintptr_t>(w.arch[0]), g_loading = g_saving = false, g_plain = false, g_cfg.enabled = g_cfg.camera = true, g_peds.clear(), g_photos.clear(), g_nude = {}, g_lower_tag = false;
        w.put(0, 2, {10, 20, 5}), w.put(1, 1, {40, 20, 5});  // Jason; the game's own Lucia further off
        const auto run = [&](double t, bool open) { for (double e = g_now + t; g_now < e;) g_now += 0.05, copy::tick(open); };
        const auto dressed = [&] { if (!ped_of(who(3), false)) { g_peds.push_back({}); g_peds.back().ptr = who(3), g_peds.back().h = {who(3), 1}, g_peds.back().ours = true; } };
        // closed: nothing at all
        run(1, false); OK(!s.made && g_copy.step == Copy::Off && !shown());
        // open: she comes, hidden till she is dressed, and stands still beside him
        run(0.1, true); OK(g_copy.step == Copy::Come && from_of(who(3)) == From::Copy && from_of(who(1)) == From::Her && from_of(jason) == From::Her);
        run(0.5, true); OK(from_of(who(3)) == From::Copy && from_of(who(1)) == From::Her);
        OK(s.made == 1 && g_copy.ped == who(3) && s.seen == 0 && s.frozen == 1 && g_copy.step == Copy::Dress && !shown());
        dressed(), run(0.2, true); OK(g_copy.step == Copy::Here && shown() == who(3) && s.seen == 1 && s.alpha == 255 && s.at.x == 8.5f && s.at.y == 20);
        run(3, true); OK(s.made == 1 && !s.asked_gone);  // one, and she stays
        // closed again: gone, and nothing of her is left in the mod
        g_nude.on = true, g_nude.ped = who(3);
        run(0.1, false); OK(s.asked_gone == 1 && g_copy.step == Copy::Off && !shown() && !g_nude.on && !ped_of(who(3), false) && w.slots[0] && w.slots[1]);
        run(1, false); OK(s.asked_gone == 1 && !g_leaving.h.valid());
        // the game does not let her go at once: asked on, and no second one meanwhile
        run(0.5, true), dressed(), run(0.2, true); OK(s.made == 2 && shown());
        s.stubborn = true, run(1, false); OK(s.asked_gone >= 3 && g_leaving.h.valid());
        run(1, true); OK(s.made == 2 && g_copy.step == Copy::Off);
        s.stubborn = false, run(1, true); OK(!g_leaving.h.valid() && s.made == 3);
        run(0.1, false), run(1, false); OK(!w.slots[3]);
        // a wall on his left: the next place; walls all round: said, and gone
        s.blocked = 1, run(0.8, true), dressed(), run(0.2, true); OK(shown() && g_copy.spot == 1 && s.at.x == 10 && s.at.y == 21.6f);
        run(1, false), s.blocked = 9, run(2, true); OK(g_copy.step == Copy::Failed && !w.slots[3] && g_say.find("no room") != std::string::npos);
        int made = s.made;
        run(3, true); OK(s.made == made);  // not again and again
        s.blocked = 0, run(1, false); OK(g_copy.step == Copy::Off);
        // Lucia herself is with him, on his left: the copy goes to another place, and she is left alone
        w.at[1] = {8.6f, 20.1f, 5}, run(0.8, true), dressed(), run(0.2, true); OK(shown() == who(3) && g_copy.spot == 1 && s.at.y == 21.6f && w.at[1].x == 8.6f);
        run(1, false); OK(!w.slots[3] && w.slots[1]); w.at[1] = {40, 20, 5};
        // a mission, a car, no answer: she is not made
        made = s.made, s.mission = true, run(1, true); OK(s.made == made && g_say.find("mission") != std::string::npos); s.mission = false, run(0.1, false);
        s.answers = false, run(1, true); OK(s.made == made && g_copy.step == Copy::Failed); s.answers = true, run(0.1, false);
        s.car = true, run(1, true); OK(s.made == made && g_say.find("vehicle") != std::string::npos); s.car = false, run(0.1, false);
        // a mission begins while she stands there: gone
        run(0.5, true), dressed(), run(0.2, true); OK(shown());
        s.mission = true, run(0.5, true); OK(!shown() && !w.slots[3] && g_copy.step == Copy::Failed); s.mission = false, run(1, false);
        // closed before she came: she is caught and sent away
        s.comes = false, run(0.5, true); OK(g_copy.step == Copy::Come);
        run(0.2, false); OK(g_copy.step == Copy::Late);
        const uintptr_t late = shown_model;
        w.put(3, 1, {8.5f, 20, 5}), memcpy(w.peds[3].b + 0x20, &late, 8), run(0.5, false); OK(!w.slots[3] && g_copy.step == Copy::Off);
        // closed and opened again before she came: the same one is waited for, and she stays
        run(0.3, true), run(0.2, false); OK(g_copy.step == Copy::Late && g_say_until <= g_now);  // ("on her way" is not left standing)
        const int asked = s.made;
        run(0.2, true); OK(g_copy.step == Copy::Come && s.made == asked);
        w.put(3, 1, {8.5f, 20, 5}), memcpy(w.peds[3].b + 0x20, &late, 8), run(0.4, true), dressed(), run(0.2, true); OK(shown() == who(3));
        run(1, false); OK(!w.slots[3]);
        // the place is full: somebody of the street goes and she gets that very slot (seen in the game, 2026-12-26)
        s.comes = true, w.put(3, 7, {30, 30, 5}), run(0.5, true), dressed(), run(0.2, true); OK(shown() == who(3) && s.seen == 1);
        run(1, false); OK(!w.slots[3] && g_copy.step == Copy::Off); s.comes = false;
        // one of the game's own that comes into the world further off is not taken for her
        run(0.5, true), w.put(3, 1, {14, 20, 5}), memcpy(w.peds[3].b + 0x20, &late, 8), run(1, true); OK(g_copy.step == Copy::Come && w.slots[3]);
        run(30, false); OK(w.slots[3] && g_copy.step == Copy::Off); w.slots[3] = 0, s.comes = true;
        // a load: she is forgotten, never touched; and with the setting off nothing is made
        run(0.5, true), dressed(), run(0.2, true); OK(shown());
        const int gone = s.asked_gone;
        g_loading = true, run(0.2, true), g_loading = false; OK(!shown() && s.asked_gone == gone && g_copy.step == Copy::Off);
        w.slots[3] = 0, g_cfg.camera = false; const int all = s.made; run(1, true); OK(s.made == all); g_cfg.camera = true;
        // "Test in game" is grey while Jason is played, and there for Lucia
        const auto page = g_menu.page;
        const auto test_row = [&] { g_menu.page = Page::Main, menu_rows(); for (const auto& r : g_menu.rows) if (r.text == "Test in game") return r; return MenuRow{}; };
        OK(!selectable(test_row()) && test_row().value == "requires playing as character");
        {
            const bool was = g_menu.open;
            g_cfg.camera = false, g_menu.open = g_menu.dirty = true, menu_tick();  // (the page only: no copy is made for it)
            picture((out / (side ? "menu_lucia_plays.txt" : "menu_jason.txt")).string().c_str());
            g_menu.open = was, g_menu.dirty = true, menu_tick(), g_cfg.camera = true;
        }
        // Lucia is played: no copy, the menu is about her
        memcpy(w.peds[0].b + 0x20, &her, 8); OK(test_row().act == A_TRY && test_row().value == "play as shown"); g_menu.page = page; run(1, true); OK(s.made == all && shown() == who(0));
        run(0.1, false), g_copy = {}, g_leaving = {};
    }
    g_host = before, g_peds = peds, g_photos = photos, g_nude = nude, shown_model = lucia, played_model = played_was, g_menu_side = menu_side, g_loading = loading, g_saving = saving, g_plain = plain, g_cfg.enabled = enabled, g_cfg.camera = camera, g_lower_tag = tag;
}
std::map<std::string, std::string> files_of(const fs::path& dir)
{
    std::map<std::string, std::string> v;
    std::error_code ec;
    for (const auto& e : fs::recursive_directory_iterator(dir, ec))
        if (e.is_regular_file() && e.path().string().find("jason") == std::string::npos) v[e.path().string()] = slurp(e.path());
    return v;
}
skin::Set& g_set_of(int side) { return skin::g_set[side]; }
void jason_checks(const std::filesystem::path& out)
{
    // the words
    const std::string lucias = worded("Lucia's own: her head is on her now.");
    OK(lucias == "Lucia's own: her head is on her now.");
    const auto hers = files_of(g_dir);
    const std::string her_text = active_text(), her_look = g_look;
    const auto her_people = g_people.size();
    const auto her_donor = g_donor.core;
    const int skin_was = skin::g_amount[skin::TONE], eyes_was = iris::want;
    const auto near_was = g_near;
    {
        const Side one(1);
        OK(worded("Lucia's own: her head is on her now.") == "Jason's own: his head is on him now." && worded("Save her as a new character") == "Save him as a new character");
        OK(worded("The women she likes herself, hers. Turn her   wheel") == "The men he likes himself, his. Turn him   wheel" && worded("other, there, hermit") == "other, there, hermit");
        read_memory(), read_people(), set_shape();
        OK(g_people.size() == 1 && g_people[0].plain && g_people[0].name == "Jason himself" && g_look == "jason" && g_shape_of == "jason" && untouched() && g_plain && g_worn_ever.empty());
        // his row as the game has it: Jason himself is all the game's, not a piece more or less
        const Row game{{0x025f155a,0x44e21c90},{0x0a10293e,0x44e21c90},{0x1aa4451f,0x44e21c90},{0x1f9f4954,0x44e21c90},{0x1ffa54dc,0x44e21c90},{0x25789079,0x44e21c90},{0x32fe9e34,0x44e21c90},{0x33e43138,0x44e21c90},{0x38c92bd2,0x44e21c90},{0x3d95302f,0x44e21c90},{0x404369b4,0x44e21c90},{0x4763f298,0x44e21c90},{0x55a08b23,0x44e21c90},{0x5d08bce5,0x44e21c90},{0x6042df35,0x44e21c90},{0x683e9b0a,0x44e21c90},{0x6f26d753,0x44e21c90},{0x76978833,0x44e21c90},{0x7d49e472,0x339ebdba},{0x879757f2,0x44e21c90},{0x90355d25,0x44e21c90},{0x9092f625,0x44e21c90},{0x97cea2b6,0x44e21c90},{0x9b355f82,0x44e21c90},{0x9bb292b4,0x44e21c90},{0xaf03009b,0x44e21c90},{0xaf85056d,0x44e21c90},{0xb543c553,0x44e21c90},{0xb9bab173,0x44e21c90},{0xbb795106,0x44e21c90},{0xbdbfef4d,0x44e21c90},{0xbf43d9dd,0x44e21c90},{0xc8c73da0,0x44e21c90},{0xca00e972,0x44e21c90},{0xcce8414e,0x44e21c90},{0xddad5194,0x44e21c90},{0xf454bfe1,0x6d3254dc},{0xfd3a4de7,0x1e2f0834}};
        OK(same_pieces(wanted(game), game) && !rule::foreign(game) && rule::foreign({{0x144e6ee3, 1}}));
        OK(rule::own_whole(game));
        // who can be used
        const uint32_t up = tables::UPPER[5];
        uint32_t low = 0, head = tables::HEADS[7];
        for (const uint32_t h : tables::BODY_MESHES) if (!low && !rule::in(tables::UPPER, h) && !rule::has(JASON_ALL, h) && !rule::has(LUCIA_BODY, h) && anatomy::man_piece_for(h) != anatomy::JASON_PIECE) low = h;  // (a skin colour not his: his piece changes)
        people::Person man;
        man.file = "man-1", man.name = "Vince", man.model = tables::MEN[3].model, man.stature = 1.44f;
        man.items = {{head, people::BASE, people::P_HEAD}, {up, people::BASE, people::P_UPPER}, {low, people::BASE, people::P_LOWER}, {0x11110001, people::BASE, people::P_FACE}, {0x9bb292b4, people::BASE, people::P_TEETH},
                     {0x83675bce, people::BASE, 0x775184b7}, {0x11110002, people::BASE, 0xc551e613}, {0x11110003, people::BASE, 0x44d2709f}, {0x11110004, people::BASE, 0x435c1aa9}, {tables::CLOTHES[9], people::BASE, 0x1b3e549c}};
        OK(people::allowed(man).empty());
        // a man of no list: the game has said that he is one, and all the rest is asked of him as of any
        { auto x = man; x.model = 0x1234567890ull, x.male = true; OK(people::allowed(x).empty()); std::ostringstream o; people::write(o, x); std::istringstream i(o.str()); OK(people::read(i).male); x.stature = 1.2f; OK(!people::allowed(x).empty()); x.stature = 0; OK(!people::allowed(x).empty()); x.stature = 1.44f, x.items.push_back({tables::CHILD[4], 1, 0}); OK(!people::allowed(x).empty()); }
        for (const uint64_t m : tables::MEN_UNSURE) { auto x = man; x.model = m, x.male = true; OK(!people::allowed(x).empty() && !people::listed(m, true)); }
        for (const uint64_t m : tables::CHILD_MODELS) { auto x = man; x.model = m, x.male = true; OK(!people::allowed(x).empty()); }
        { auto x = man; x.model = 0x1234567890ull; OK(!people::allowed(x).empty()); x.model = tables::WOMEN[3].model; OK(!people::allowed(x).empty()); x.female = true; OK(!people::allowed(x).empty()); }
        { auto x = man; x.model = tables::CHILD_MODELS[2]; OK(!people::allowed(x).empty()); x = man, x.items.push_back({tables::CHILD[4], 1, 0}); OK(!people::allowed(x).empty()); }
        for (const float tall : {0.f, 1.1f, 1.28f, 2.f, NAN}) { auto x = man; x.stature = tall; OK(!people::allowed(x).empty()); }
        for (const auto& w : tables::MEN) { OK(!std::binary_search(std::begin(tables::CHILD_MODELS), std::end(tables::CHILD_MODELS), w.model) && !people::woman(w.model)); }
        OK(std::is_sorted(std::begin(tables::MEN), std::end(tables::MEN), [](const auto& a, const auto& b) { return a.model < b.model; }));
        { std::ostringstream o; people::write(o, man); std::istringstream i(o.str()); const auto x = people::read(i); OK(x.items == man.items && people::allowed(x).empty()); }
        man.skin = {{skin_tables::FLUSH_1[1], 1, 40}}, man.bring[3] = false, g_people.push_back(man);
        // his head and body on Jason; hair, beard, body hair, brows, clothes and a tattoo stay Jason's
        const auto d = donor_of(man, false);
        OK(d.ready() && d.head == head && d.upper == up && d.lower == low && d.face == 0x11110001 && rule::has(d.core, 0xbf43d9dd) && !rule::has(d.core, 0xadb206b7) && !rule::has(d.core, 0x83675bce) && !rule::has(d.core, 0x11110003));
        use_donor(d, 1), g_look = g_shape_of = man.file, g_have.ready = true; OK(!untouched() && !g_plain && g_worn_ever.count(head));
        uint32_t ink = 0;
        for (size_t i = 0; i < std::size(tables::LOOK); ++i) if (!ink && tables::LOOK_KIND[i] == 21) ink = tables::LOOK[i];
        Row dressed = game; dressed.push_back({ink, 1});
        Row w = wanted(dressed);
        for (const uint32_t h : JASON_WHOLE) OK(!rule::has(w, h));
        for (const uint32_t h : {head, up, low, 0x11110001u, ink, 0x025f155au, 0x5d08bce5u, 0xc8c73da0u, 0x38c92bd2u, 0x9092f625u, 0xbb795106u, 0xca00e972u, 0x7d49e472u}) OK(rule::has(w, h));
        for (const auto& i : game) if (rule::clothing(i.h)) OK(rule::has(w, i.h));
        OK(!rule::has(w, 0x83675bce) && !rule::has(w, 0x11110003) && !rule::has(w, tables::CLOTHES[9]) && same_pieces(wanted(w), w) && hair_right(w, wanted(w)));
        // his body hair by its switch; the beard is the barber's, whatever is switched on
        const auto count = [](const Row& r, int z) { return hair_in(r, z).size(); };
        const Row chest = hair_in(game, people::CHEST_HAIR), legs = hair_in(game, people::LEG_HAIR);
        OK(chest.size() == 2 && legs.size() == 2 && !count(game, people::ARMPIT_HAIR));
        g_marks_of = man.file; Row b = wanted(w);
        OK(rule::has(b, 0x83675bce) && rule::has(b, 0x11110002) && count(b, people::CHEST_HAIR) == 2 && !count(b, people::LEG_HAIR) && !rule::has(b, 0x11110003) && !hair_right(w, b) && hair_right(b, wanted(b)));
        g_tints_of = man.file; b = wanted(b); OK(!rule::has(b, 0x11110003) && !rule::has(b, 0x11110004));
        // Jason's own over them, none at all, and back: just what he had
        g_hair.mode[people::CHEST_HAIR] = Hair::OWN; b = wanted(b); OK(same_pieces(hair_in(b, people::CHEST_HAIR), chest) && !rule::has(b, 0x83675bce));
        g_hair.mode[people::CHEST_HAIR] = Hair::NONE; b = wanted(b); OK(!count(b, people::CHEST_HAIR));
        g_marks_of.clear(), g_tints_of.clear(), std::fill(std::begin(g_hair.mode), std::end(g_hair.mode), 0);
        b = wanted(b); OK(same_pieces(b, w)); b = wanted(b); OK(same_pieces(b, w) && !g_hair.any());
        // a beard from the barber, or none: always as the game has it
        const uint32_t beard = [] { for (size_t i = 0; i < std::size(tables::LOOK); ++i) if (tables::LOOK_KIND[i] == 3) return tables::LOOK[i]; return 0u; }();
        const auto beards = [](const Row& r) { Row v; for (const auto& i : r) if (people::hair_zone(place_now(i.h)) == people::BEARD || (g_kinds.of(i.h) >= 3 && g_kinds.of(i.h) <= 6)) v.push_back(i); return v; };
        Row barber = w; for (const auto& i : beards(w)) std::erase_if(barber, [&](const Item& x) { return x.h == i.h; });
        OK(beards(wanted(barber)).empty() && zone_of(beard) < 0);
        barber.push_back({beard, 3}); OK(rule::has(wanted(barber), beard) && hair_right(barber, wanted(barber)));
        OK(!rule::salon(3) && !rule::salon(6) && rule::salon(0));
        OK(!rule::Learner::looks(barber, g_donor, g_kinds).count(3));
        // the nude view: all but his clothes, his own piece kept (or the one of another man's skin colour), nothing of Lucia's
        // undressed skin; and Lucia keeps her clothes on meanwhile, the other way round too
        {
            OK(anatomy::man_piece_for(0x25789079) == anatomy::JASON_PIECE && anatomy::man_piece_for(0x316cc30d) == 0x557eea34);
            OK(anatomy::man_piece_for(0x2199dbd1) == anatomy::JASON_PIECE && anatomy::man_piece_for(0x53a75c53) == anatomy::JASON_PIECE);  // Donnie, Randy, Cal: a little lighter than him, his own (the light one was far too light)
            OK(anatomy::man_piece_for(0x117e020c) == 0x0e675c06 && anatomy::man_piece_for(0x02548130) == 0x0e675c06);  // a body as light as the light piece: that one
            OK(anatomy::man_piece_for(0x12345678) == anatomy::JASON_PIECE && rule::anatomy_piece(0x1d30f999) && !garment(anatomy::JASON_PIECE));
            g_nude = {}, g_nude_now = true, g_nude_side = 1;
            Ped p; p.ptr = 91, p.on = -1;
            const Row bare = wanted(for_menu(p, true, w));
            const uint32_t his = anatomy::man_piece_for(low);  // that man's skin colour is not Jason's: another piece
            OK(his != anatomy::JASON_PIECE && g_nude.on && rule::has(bare, his) && !rule::has(bare, anatomy::JASON_PIECE) && rule::has(bare, head) && rule::has(bare, low) && rule::has(bare, ink) && rule::has(bare, 0xc8c73da0));
            {   // switched to that man while bare: the row has Jason's body and piece yet, his piece is the new man's colour
                Row jr; for (const auto& i : w) jr.push_back(i.h == low ? Item{0x25789079, i.v} : i);
                jr.push_back({anatomy::JASON_PIECE, 0x2a7a13a4});
                const Row nb = wanted(for_menu(p, true, jr));
                OK(rule::has(nb, his) && !rule::has(nb, anatomy::JASON_PIECE) && rule::has(nb, low));
            }
            for (const auto& i : w) if (rule::clothing(i.h)) OK(!rule::has(bare, i.h));
            for (const uint32_t h : {anatomy::LUCIA_NIPPLES, anatomy::LUCIA_BODY_HAIR, 0x7998a2d4u, 0x22a15897u}) OK(!rule::has(bare, h));
            { const Side her(0); Ped q; q.ptr = 92, q.on = -1; const Row r{{0x144e6ee3, 1}, {tables::CLOTHES[0], 2}}; OK(for_menu(q, true, r) == r && !g_nude.on); }
            g_nude.id = 5, p.on = 5;
            OK(same_pieces(wanted(for_menu(p, true, bare)), bare));
            g_nude_now = false;
            const Row back = wanted(for_menu(p, true, bare));
            OK(same_pieces(back, w));
            p.on = 6; OK(for_menu(p, true, back) == back && !g_nude.on);
            g_nude_now = true, g_nude_side = 0; OK(for_menu(p, true, w) == w && !g_nude.on);  // her tab's view: he stays dressed
            g_nude = {}, g_nude_now = false;
        }
        // the copy is made with a fresh Jason's hair: his own goes on it
        g_hair.own[people::CHEST_HAIR] = {{0x83675bce, 3}}; OK(rule::has(wanted(game, From::Copy), 0x83675bce)); g_hair = {};
        // what is kept of it is in his own folder, with an eye colour of his own (0.10.0) and nothing of bounce
        g_hair.mode[people::LEG_HAIR] = Hair::NONE, g_sliders[0x5a502ae2] = 0.4f, skin::set(skin::TONE, 25), skin::set(skin::CELLULITE, 35), skin::pick(skin::PICK_SPOTS, 0, skin_tables::SPOT_0[2]), skin::set(skin::SPOTS, 60), set_shape(), save_active();
        OK(g_set_of(0).amount[skin::TONE] == skin_was && g_set_of(1).amount[skin::TONE] == 25);
        const std::string text = slurp(g_dir / "jason/people/active.txt");
        OK(text.find("look man-1") != std::string::npos && text.find("hair 1 1") != std::string::npos && text.find("slider 5a502ae2") != std::string::npos);
        OK(text.find("\ncolour 25 0") != std::string::npos && text.find("\nlayers 0 60") != std::string::npos && text.find("\nhair 3") == std::string::npos);
        for (const char* no : {"jiggle", "areola", "vein", "body "}) OK(text.find(std::string("\n") + no) == std::string::npos);
        OK(text.find("\neyes none") != std::string::npos);
        const std::string saved = character_save("Big Vince");
        OK(!saved.empty() && fs::exists(g_dir / "jason/characters" / (saved + ".txt")) && g_characters.size() == 1);
        settings_clear(); OK(!g_hair.any() && g_sliders.empty() && !skin::any());
        g_look = man.file, g_have.ready = true;
        { std::istringstream f(slurp(g_dir / "jason/characters" / (saved + ".txt"))); OK(state_use(f, "Big Vince", saved) && !g_change.on && g_hair.mode[people::LEG_HAIR] == Hair::NONE && g_sliders.size() == 1 && skin::g_amount[skin::TONE] == 25 && skin::g_amount[skin::SPOTS] == 60 && skin::g_pick[skin::PICK_SPOTS][0] == skin_tables::SPOT_0[2]); }
        { std::istringstream f("look man-1\nshape man-1\neyes 112233\ncolour 50 40\njiggle 0 70\nhair 9 1\nhair 3 1\nhair 0 7\nveinbars 50 50 50 50 1\nareola 40\n"); OK(state_use(f, "Odd", "") && !g_hair.any() && skin::g_amount[skin::TONE] == 50 && !skin::g_amount[skin::VEINS] && !skin::g_amount[skin::AREOLA] && g_set_of(0).amount[skin::TONE] == skin_was && iris::want == 0x112233); }
        { const Side her(0); OK(iris::want == eyes_was); }  // his eye colour is his: hers stays
        {   // a colour of his: in his file, and his own again from a file of his that has none
            iris::wish(0x336699), save_active(); OK(slurp(g_dir / "jason/people/active.txt").find("\neyes 336699") != std::string::npos);
            { const Side her(0); OK(iris::want == eyes_was && slurp(g_dir / "people/active.txt").find("eyes 336699") == std::string::npos); }
            std::istringstream f("look man-1\nshape man-1\ncolour 50 40\n"); OK(state_use(f, "Old", "") && iris::want == -1);
        }
        // his pages
        g_menu_side = 1, g_menu.page = Page::Main, g_menu.back.clear(), g_menu.cur = 0, g_cfg.camera = false;
        const bool was_open = std::exchange(g_menu.open, true);
        menu_tick();
        const auto words = [](const char* page) {
            for (const auto& r : g_menu.rows) {
                std::string t = " " + r.text + " | " + r.value + " ";
                printf("    [%s] %s%s\n", page, r.text.c_str(), r.value.empty() ? "" : (" -- " + r.value).c_str());
                for (char& c : t) c = isalpha(static_cast<unsigned char>(c)) ? static_cast<char>(tolower(c)) : ' ';
                for (const char* no : {" her ", " hers ", " she ", " lucia ", " woman ", " women ", " areola", " vein", " breast", " beard", " bounce "})
                    OK(t.find(no) == std::string::npos);
            }
            if (*row_help(g_menu.rows[g_menu.cur])) printf("    [%s] help: %s\n", page, worded(row_help(g_menu.rows[g_menu.cur])).c_str());
        };
        words("main"), picture((out / "menu_j_main.txt").string().c_str());
        OK(std::any_of(g_menu.rows.begin(), g_menu.rows.end(), [](const MenuRow& r) { return r.act == A_EYES && r.value == "his own"; }));
        to(A_EYES), keys({VK_RETURN}); OK(g_menu.page == Page::Eyes); words("eyes"), picture((out / "menu_j_eyes.txt").string().c_str());
        {   // his colour changes as often as it is changed: the bars, a ready-made one, his own and back
            const float s2 = at::scale(g_view_h);
            int seen[6] = {}, n = 0;
            for (const float x : {300.f, 0.f, 150.f}) {
                push_mouse(In::Down, (at::BAR + x) * s2 / g_view_w, (at::ROWS + at::LINE * 2 + 12) * s2 / g_view_h), menu_tick();
                push_mouse(In::Up, 0, 0), menu_tick(); seen[n++] = iris::want;
            }
            OK(seen[0] != seen[1] && seen[1] != seen[2] && seen[2] == g_menu.rgb);
            keys({VK_RIGHT}); OK(iris::want == g_menu.rgb && iris::want != seen[2]);
            to(A_PRESET), keys({VK_RETURN}); OK(iris::want == PRESETS[0].rgb);
            to(A_EYES_OFF), keys({VK_RETURN}); OK(iris::want == -1);
            keys({VK_RETURN}); OK(iris::want == PRESETS[0].rgb);
            to(A_MIX), keys({VK_LEFT}); OK(iris::want == g_menu.rgb && iris::want != PRESETS[0].rgb);
            { const Side her(0); OK(iris::want == eyes_was); }
            iris::wish(-1);
            {  // the presets of his own eyes piece: emptied for a colour, given back as they were, everything else left alone
                struct Prop { uint32_t key, type, cap, count; const uint32_t* v; };
                static_assert(sizeof(Prop) == 0x18);
                const uint32_t eye = 0xa1c395d3, other = 1;
                Prop p[4] = {{0x2d497cdb, 0, 1, 1, &other}, {0x60a7ec66, 0, 1, 1, &eye}, {0xa9473ab4, 0, 1, 1, &other}, {0xc5984846, 0, 2, 2, &eye}};
                uint8_t rec[0x58]{};
                const Prop* at = p;
                const uint16_t n = 4;
                memcpy(rec + 0x30, &at, 8), memcpy(rec + 0x38, &n, 2);
                const auto r = reinterpret_cast<uintptr_t>(rec);
                namespace pre = iris::preset;
                OK(pre::put(r, false) == 0 && p[1].count == 1 && p[3].count == 2);  // nothing was hidden: nothing to give back
                OK(pre::put(r, true) == 2 && !p[1].count && !p[3].count && p[0].count == 1 && p[2].count == 1);
                OK(pre::put(r, true) == 0);  // twice: what it had is not forgotten
                OK(pre::put(r, false) == 2 && p[1].count == 1 && p[3].count == 2 && p[1].v == &eye && p[1].key == 0x60a7ec66);
                OK(pre::put(r, false) == 0);
                OK(pre::put(0, true) == -1 && pre::put(0x10, true) == -1);
                pre::had[0] = pre::had[1] = 0;
                iris::wish(0x112233), pre::tick(); OK(!pre::hidden && !pre::owed);  // no game: nothing is done, and it is tried again
                iris::wish(-1);
            }
        }
        keys({VK_ESCAPE}); OK(g_menu.page == Page::Main);
        to(A_PEOPLE), keys({VK_RETURN}), words("men"), picture((out / "menu_j_people.txt").string().c_str());
        to(A_OPEN, "man-1"), keys({VK_RETURN}), words("man"), picture((out / "menu_j_man.txt").string().c_str());
        for (int part = 0; part < 4; ++part) to_arg(A_COPY, part), printf("    help: %s\n", row_help(g_menu.rows[g_menu.cur]));
        g_tints_of.clear(), to_arg(A_COPY, 3), keys({VK_RETURN}); g_change = {}; OK(g_tints_of == "man-1" && person("man-1")->bring[3] && skin::g_amount[skin::FLUSH] == 40 && !g_set_of(0).amount[skin::FLUSH]);
        keys({VK_RETURN}); OK(g_tints_of.empty());
        to_arg(A_COPY, 2), keys({VK_RETURN}), keys({VK_RETURN}); OK(g_marks_of == "man-1");
        keys({VK_ESCAPE, VK_ESCAPE}), to(A_BODY), keys({VK_RETURN}); OK(g_menu.page == Page::Sliders); g_menu.tab = 0, menu_rows();
        for (int k = 0; k < tabs(); ++k) words(tab_name(k)), keys({VK_TAB});
        OK(g_menu.tab == 0 && g_menu.page == Page::Sliders);  // round, over all of them
        g_menu.tab = BOUNCE_TAB, menu_rows(), to_arg(A_HAIR, people::CHEST_HAIR); OK(g_menu.rows[g_menu.cur].value == "Vince");
        picture((out / "menu_j_hair.txt").string().c_str());
        keys({VK_RIGHT}); OK(g_hair.mode[people::CHEST_HAIR] == Hair::OWN && g_menu.rows[g_menu.cur].value == "Jason's own");
        keys({VK_RIGHT}); OK(g_hair.mode[people::CHEST_HAIR] == Hair::NONE && g_menu.rows[g_menu.cur].value == "none");
        keys({VK_DELETE}); OK(g_hair.mode[people::CHEST_HAIR] == Hair::AS_IS);
        g_menu.tab = SKIN_TAB, menu_rows(), to_arg(A_SKIN_SET, skin::WARM), keys({VK_RIGHT}); OK(skin::g_amount[skin::WARM] == 45 && !g_set_of(0).amount[skin::WARM]);  // (40 of the file above)
        picture((out / "menu_j_skin.txt").string().c_str());
        {   // each tab has its button, and the mouse gets to the one that is drawn
            const std::string drawn = slurp(out / "menu_j_skin.txt");
            const float s = at::scale(g_view_h);
            for (int k = 0; k < tabs(); ++k) {
                std::string t = tab_name(k);
                for (char& c : t) c = static_cast<char>(toupper(c));
                OK(drawn.find(" " + t + "\n") != std::string::npos);
                const float x = at::X + 8 + (at::W - 16) / tabs() * (k + 0.5f);
                for (const In what : {In::Move, In::Down, In::Up}) push_mouse(what, x * s / g_view_w, (at::ROWS + at::LINE / 2) * s / g_view_h);
                g_now += 0.05, menu_tick(); OK(g_menu.tab == k);
            }
            g_menu.tab = SKIN_TAB, menu_rows(), to_arg(A_SKIN_SET, skin::WARM);
        }
        keys({VK_DELETE}); OK(!skin::g_amount[skin::WARM]);
        keys({VK_ESCAPE}); OK(g_menu.page == Page::Main);
        to(A_PEOPLE), keys({VK_RETURN}), to(A_FIND), keys({VK_RETURN}); OK(g_menu.rows.size() == 5);
        words("find"), type("vince"), words("vince"), keys({VK_BACK, VK_BACK, VK_BACK, VK_BACK, VK_BACK});
        { int n = 0; for (int g = 0; g < women::GROUPS; ++g) n += static_cast<int>(women::of(g, true).size()); OK(n == static_cast<int>(std::size(tables::MEN))); }
        // the giant tabs: with the Tab key, and with the mouse
        keys({VK_ESCAPE, VK_ESCAPE}); OK(g_menu.page == Page::Main && g_menu_side == 1);
        keys({VK_TAB}); OK(g_menu_side == 0);
        { const Side now(0); OK(g_look == her_look && g_people.size() == her_people && g_menu.rows[1].text == "Saved women"); }
        const auto click = [&](float x) { const float s = at::scale(g_view_h); for (const In what : {In::Move, In::Down, In::Up}) push_mouse(what, x * s / g_view_w, (at::WHO_Y + 40) * s / g_view_h); g_now += 0.05, menu_tick(); };
        enter(0), click(at::X + at::WHO_STEP + 90); OK(g_menu_side == 1); enter(1); OK(g_menu.rows[1].text == "Saved men");
        click(at::X + 90); OK(g_menu_side == 0); enter(0), click(at::X + 90); OK(g_menu_side == 0); enter(1);
        // back to himself: everything of the man comes off again
        g_menu_side = 1, g_menu.page = Page::Main, menu_rows(), to(A_RESET), keys({VK_RETURN, VK_RETURN});
        OK(g_look == "jason" && g_plain && all_plain() && !g_hair.any() && !skin::any() && !untouched() && iris::want == -1);
        OK(same_pieces(wanted(w), dressed));
        g_menu.open = was_open, g_menu_side = 0, g_menu.page = Page::Main, g_menu.back.clear(), g_menu.cur = 0, g_change = {}, g_cfg.camera = true;
    }
    // nothing of Lucia's was touched by any of it
    OK(!g_side && rule::who == &LUCIA_WHO && active_text() == her_text && g_people.size() == her_people && g_donor.core == her_donor && files_of(g_dir) == hers && skin::g_amount[skin::TONE] == skin_was && g_near.name == near_was.name);
    menu_rows();
}
void find_checks(const std::filesystem::path& out)
{
    OK(finds("Pearl House Salon woman", "") && finds("Pearl House Salon woman", "SALON pearl") && !finds("Pearl House Salon woman", "salon beach"));
    on_key(nullptr, VK_F9, 1, 0), menu_tick();
    to(A_PEOPLE), keys({VK_RETURN}), to(A_FIND), keys({VK_RETURN}); OK(g_menu.page == Page::Find);
    const auto count = [](int act) { return std::count_if(g_menu.rows.begin(), g_menu.rows.end(), [&](const MenuRow& r) { return r.act == act; }); };
    // the search box, and the four lists closed
    OK(g_menu.rows.size() == 5 && g_menu.rows[0].field && g_menu.cur == 0 && count(A_FOLD) == 4 && !count(A_FETCH));
    OK(women::group_of("Vicki") == women::STORY && women::group_of("M MNY Party woman 01") == women::MISSION && women::group_of("Tourist woman 03") == women::AMBIENT);
    OK(women::group_of("IE Copsc woman 00") == women::REST && women::group_of("csc-stu-party woman 00") == women::REST && women::group_of("M7 Mara Gang - Woman") == women::AMBIENT);
    size_t all = 0;
    for (int g = 0; g < women::GROUPS; ++g) {
        const auto n = static_cast<ptrdiff_t>(women::of(g).size());
        all += women::of(g).size();
        keys({VK_HOME});
        while (g_menu.rows[g_menu.cur].act != A_FOLD || g_menu.rows[g_menu.cur].arg != g) keys({VK_DOWN});  // past the list that is open
        keys({VK_RETURN});
        OK(n > 20 && count(A_FETCH) == n && count(A_FOLD) == 4 && g_menu.rows[g_menu.cur].arg == g && g_menu.rows[g_menu.cur].fold == 1 && g_menu.rows[g_menu.cur + 1].act == A_FETCH && g_menu.top == 0);
    }
    OK(all == std::size(tables::WOMEN));  // everybody is in one list
    picture((out / "menu_lists.txt").string().c_str());
    keys({VK_RETURN}); OK(g_menu.fold == -1 && !count(A_FETCH) && g_menu.rows[g_menu.cur].arg == women::REST);
    for (const char* s = "Salon"; *s; ++s) keys({toupper(*s), 0x10000 + *s});  // Windows sends the key and the letter
    OK(g_menu.find == "Salon" && g_menu.open && count(A_OPEN) == 1 && count(A_FETCH) > 0 && count(A_FETCH) < 20);
    for (const auto& r : g_menu.rows) OK(r.head || r.field || finds(r.text, "salon"));
    OK(g_menu.rows[0].text == "Salon" && g_menu.cur == 0); keys({VK_RETURN}); OK(g_menu.rows[g_menu.cur].act == A_OPEN); keys({VK_HOME}); OK(g_menu.cur == 0);
    picture((out / "menu_find.txt").string().c_str());
    type(" zzz"); OK(!count(A_FETCH) && !count(A_OPEN) && g_menu.find == "Salon zzz");
    for (int i = 0; i < 4; ++i) keys({VK_BACK});
    OK(g_menu.find == "Salon" && g_menu.page == Page::Find);
    for (int i = 0; i < 6; ++i) keys({VK_BACK});
    OK(g_menu.page == Page::People);  // nothing left to take back: the page before
    // a woman who is not here
    static vise_host_api_v1 host{};
    host.size = sizeof host, host.abi_major = 1, host.abi_minor = VISE_ABI_MINOR, host.invoke_native = &world_call;
    const auto before = g_host;
    g_host = vise::Host(&host);
    const auto people = g_people;
    {
        const FakeGame game{{{S_ENTITY_TO_GUID.rva, reinterpret_cast<void*>(+[](void* p, vise::NativeHandle* h, int) { *h = {reinterpret_cast<uint64_t>(p), 1}; })},
                            {S_ENTITY_FROM_ID.rva, reinterpret_cast<void*>(+[](uint32_t) -> uintptr_t { return 0; })}}, 0x0ABC5000};
        auto& w = g_world_now;
        for (const uint32_t rva : {RVA_PLAYER_PED, RVA_PED_POOL, RVA_TYPE1, RVA_TYPE2, RVA_TYPE3}) VirtualAlloc(game.at + rva, 64, MEM_COMMIT, PAGE_READWRITE);
        w.pool.storage = reinterpret_cast<uintptr_t>(w.peds), w.pool.stride = sizeof(World::Ped), w.pool.capacity = 4, w.pool.slots = reinterpret_cast<uintptr_t>(w.slots), w.pool.mask = 1;
        const uintptr_t me = reinterpret_cast<uintptr_t>(&w.peds[0]), pool = reinterpret_cast<uintptr_t>(&w.pool);
        memcpy(game.at + RVA_PLAYER_PED, &me, 8), memcpy(game.at + RVA_PED_POOL, &pool, 8);
        w.put(0, 0x1a50, {1, 2, 10}), w.put(1, tables::WOMEN[5].model, {2, 2, 10});
        OK(!is_lucia(me));
        look_near(); OK(g_near.ok && g_near.name == tables::WOMEN[5].name && std::fabs(g_near.away - 1) < 0.01f);  // Jason can save her too
        const auto run = [](double s) { for (const double end = g_now + s; g_now < end; g_now += 0.1) grab_tick(), fetch_tick(); };
        w.put(2, tables::WOMEN[9].model, {1, 2, 10});  // one of the street with the same model: never touched
        fetch_start(9); OK(g_fetch.step == Fetch::Load);
        fetch_start(8); OK(g_fetch.at == 9 && g_say.find("One at a time") == 0);
        run(0.5); OK(w.made == 1 && w.frozen == 1 && g_fetch.step == Fetch::Settle && g_fetch.ped == reinterpret_cast<uintptr_t>(&w.peds[3]));
        run(8); OK(g_fetch.step == Fetch::Off && w.gone == 1 && w.released == 1 && w.slots[2] && w.slots[1] && g_people.size() == people.size());  // nothing to read off her here: said, and she is gone
        OK(g_say.find("could not be read") != std::string::npos);
        w.comes = false, fetch_start(9), run(7); OK(g_fetch.step == Fetch::Late && g_say.find("did not come") != std::string::npos);
        w.put(3, tables::WOMEN[9].model, {1, 2, 10 + FETCH_UP}), run(1); OK(g_fetch.step == Fetch::Off && w.gone == 2);  // she came late: away with her
        w.loads = false, fetch_start(9), run(12); OK(g_fetch.step == Fetch::Off && w.made == 2 && g_say.find("did not load") != std::string::npos);
        w.loads = w.comes = true, w.put(3, 7, {30, 30, 10}), fetch_start(9), run(0.5); OK(g_fetch.step == Fetch::Settle);  // in the slot of one who had to go for her
        run(8); OK(g_fetch.step == Fetch::Off && !w.slots[3]);
        fetch_start(9), run(0.5), g_loading = true, fetch_tick(), g_loading = false; OK(g_fetch.step == Fetch::Off);
    }
    g_host = before, g_near = {}, g_grab = {}, g_people = people;
    // one that was fetched opens on her page
    to(A_FIND), keys({VK_RETURN}), g_fetch.done = "salon", menu_tick(); OK(g_menu.page == Page::Person && g_menu.file == "salon" && g_fetch.done.empty());
    menu_close(), menu_tick();
}
void crowd_checks()  // who shouts at her, and the game's own word on whether she is dressed: read from a made-up game, nothing written to it
{
    {   // the tags of a piece and what they add up to
        struct Prop { uint32_t key, type, cap, count; const uint32_t* v; };
        const uint32_t tags[3] = {0x69685eda, 0x43f93ca4, 0x69685eda}, other = 7;
        const Prop pr[3] = {{0x2d497cdb, 0, 1, 1, &other}, {crowd::TAGS, 0, 3, 3, tags}, {crowd::TAGS, 0, 1, 1, nullptr}};
        uint8_t rec[0x58]{};
        const Prop* at = pr;
        const uint16_t n = 3;
        std::vector<uint32_t> v;
        crowd::values_of(reinterpret_cast<uintptr_t>(rec), crowd::TAGS, v); OK(v.empty());  // a piece without properties
        memcpy(rec + 0x30, &at, 8), memcpy(rec + 0x38, &n, 2);
        crowd::values_of(reinterpret_cast<uintptr_t>(rec), crowd::TAGS, v); OK(v == std::vector<uint32_t>({0x69685eda, 0x43f93ca4}));
        crowd::values_of(0x10, crowd::TAGS, v); OK(v.size() == 2);
        crowd::nude_points = {{0x69685eda, 1, {}}, {0xe960d617, 10, {}}, {0x43f93ca4, -1, {}}};
        int sum = 0;
        OK(crowd::points_of(v, sum) == " nude_upper:+1 covered_breasts:-1" && sum == 0);
        OK(crowd::points_of({0xe960d617}, sum) == " nude_genitals:+10" && sum == 10 && crowd::points_of({}, sum).empty() && sum == 10);
        crowd::nude_points.clear();
    }
    OK(!g_cfg.log_reactions);  // off unless asked for
    {   // the switch, read again while the game runs, and back
        const std::string was_ini = slurp(g_dir / "soulswapper.ini");
        const auto put = [](const std::string& t, int later) { { std::ofstream f(g_dir / "soulswapper.ini", std::ios::binary); f << t; } std::filesystem::last_write_time(g_dir / "soulswapper.ini", std::filesystem::file_time_type::clock::now() + std::chrono::seconds(later)); read_ini(false); };
        put("log_reactions = 1\n" + was_ini, 5); OK(g_cfg.log_reactions);
        put(was_ini, 10); OK(!g_cfg.log_reactions);
    }
    static vise_host_api_v1 host{};
    host.size = sizeof host, host.abi_major = 1, host.abi_minor = VISE_ABI_MINOR, host.invoke_native = &world_call;
    const auto before = g_host;
    const uintptr_t was = g_lucia[0];
    g_host = vise::Host(&host);
    crowd::tick(0, true), crowd::tick(0x1234, true); OK(crowd::rules.empty());  // no game: nothing
    OK(crowd::kept_flag(0) == crowd::NO_BRAIN);
    {
        const FakeGame game{{{S_ENTITY_TO_GUID.rva, reinterpret_cast<void*>(+[](void* p, vise::NativeHandle* h, int) { *h = {reinterpret_cast<uint64_t>(p), 1}; })}}, 0x0ABC5000};
        auto& w = g_world_now;
        w = {};
        for (const uint32_t rva : {RVA_PLAYER_PED, RVA_PED_POOL, crowd::RVA_RULES, crowd::RVA_BRAIN_STRIDE, crowd::RVA_BRAIN_INDEX, crowd::RVA_BRAIN_POOL}) VirtualAlloc(game.at + rva, 64, MEM_COMMIT, PAGE_READWRITE);
        w.pool.storage = reinterpret_cast<uintptr_t>(w.peds), w.pool.stride = sizeof(World::Ped), w.pool.capacity = 4, w.pool.slots = reinterpret_cast<uintptr_t>(w.slots), w.pool.mask = 1;
        const uintptr_t me = reinterpret_cast<uintptr_t>(&w.peds[0]), pool = reinterpret_cast<uintptr_t>(&w.pool);
        memcpy(game.at + RVA_PED_POOL, &pool, 8);
        w.put(0, 1, {1, 2, 10}), w.put(1, 2, {2, 2, 10}), w.put(2, 3, {50, 2, 10});
        g_lucia[0] = reinterpret_cast<uintptr_t>(w.arch[0]);
        crowd::next_look = crowd::next_ears = 0;
        crowd::tick(me, true); OK(crowd::rules.empty());  // the rules are not there yet: asked again a second later
        const crowd::Weight pts[2] = {{0x69685eda, 1, {}}, {0x43f93ca4, -2, {}}};
        crowd::Rule r[2]{};
        r[0].h = crowd::NUDE, r[0].weights = reinterpret_cast<uintptr_t>(pts), r[0].n = 2, r[0].needs = 1, r[1].h = 5;
        const uintptr_t at = reinterpret_cast<uintptr_t>(r);
        const uint16_t n = 2;
        memcpy(game.at + crowd::RVA_RULES, &at, 8), memcpy(game.at + crowd::RVA_RULES + 8, &n, 2);
        // the place where the game keeps its answer
        static uint8_t brains[2][0x7000];
        static uint16_t index[0x100];
        static uint8_t head[0x200];
        const uint32_t id = 0x60003, stride = 0x20;
        const uintptr_t first = reinterpret_cast<uintptr_t>(brains), idx = reinterpret_cast<uintptr_t>(index), hd = reinterpret_cast<uintptr_t>(head);
        const uint64_t size = sizeof brains[0];
        memset(index, 0xff, sizeof index), index[3 * 0x20 + 0x1a] = 1, memcpy(head + 0x1a0, &first, 8), memcpy(head + 0x1a8, &size, 8), memcpy(w.peds[0].b + 0x9c, &id, 4);
        memcpy(game.at + crowd::RVA_BRAIN_STRIDE, &stride, 4), memcpy(game.at + crowd::RVA_BRAIN_INDEX, &idx, 8), memcpy(game.at + crowd::RVA_BRAIN_POOL, &hd, 8);
        OK(crowd::kept_flag(me) == 0);
        brains[1][0x69ac] = 1; OK(crowd::kept_flag(me) == 1);
        OK(crowd::kept_flag(reinterpret_cast<uintptr_t>(&w.peds[1])) == crowd::NO_BRAIN);
        w.nude = true, g_now += 2;
        const World still = w;
        crowd::tick(me, true);
        OK(crowd::rules.size() == 2 && crowd::rules[0] == crowd::NUDE && crowd::was_flag == 1 && crowd::was_true == std::vector<uint32_t>{crowd::NUDE});
        OK(!crowd::counts[1].lines && crowd::nude_points.size() == 2 && crowd::nude_needs == 1 && crowd::outfits == 1);
        brains[1][0x69ac] = 0, crowd::tick(me, true); OK(crowd::was_flag == 0 && crowd::outfits == 2);  // seen at the very next tick, not a second later
        brains[1][0x69ac] = 1, crowd::tick(me, true); OK(crowd::was_flag == 1 && crowd::outfits == 3);
        crowd::tick(me, true); OK(crowd::outfits == 3);  // the same again: no new line
        w.says = 0xabc, g_now += 0.6, crowd::tick(me, true); OK(crowd::counts[1].lines == 1 && crowd::counts[1].insults == 1 && crowd::counts[1].said[0xabc] == 1 && std::fabs(crowd::counts[1].time - 0.6) < 0.01);
        g_now += 0.6, crowd::tick(me, true); OK(crowd::counts[1].lines == 1);  // the same line still being said
        w.says = 0, g_now += 0.6, crowd::tick(me, true), w.says = 0xabc, g_now += 0.6, crowd::tick(me, false); OK(crowd::counts[1].lines == 1 && crowd::counts[0].lines == 1);  // the swap is off: counted apart
        OK(!memcmp(still.peds, w.peds, sizeof w.peds) && brains[1][0x69ac] == 1);  // reads only
        crowd::summary();
        g_loading = true, crowd::tick(me, true), g_loading = false; OK(crowd::speaking.empty() && crowd::was_flag == -1);
        w = {};
    }
    g_host = before, g_lucia[0] = was;
    for (auto& c : crowd::counts) c = {};
    crowd::rules.clear(), crowd::nude_points.clear(), crowd::outfits = crowd::told = 0, crowd::forget();
}
void owners_checks()
{
    static struct { uint32_t zero = 0, n = 2; const uint8_t* data; } list;
    static uint8_t data[0x40] = {};
    const uint32_t kits[2] = {0x1111, 0x2222};
    memcpy(data, &kits[0], 4), memcpy(data + 0x20, &kits[1], 4), list.data = data;
    const FakeGame game{
        {S_PED_OUTFIT_LIST.rva, reinterpret_cast<void*>(+[](uint64_t m) -> uintptr_t { return m == tables::WOMEN[700].model ? reinterpret_cast<uintptr_t>(&list) : 0; })},
        {S_ARCHETYPE_FROM_HASH.rva, reinterpret_cast<void*>(+[](uint64_t, uint32_t* id, uint8_t) -> uintptr_t { *id = 77; return 1; })},
        {S_PED_OUTFIT_ID.rva, reinterpret_cast<void*>(+[](IdOut* o, uint32_t, uint32_t kit) -> uintptr_t { *o = {{1, kit == 0x2222 ? 0x5238feafu : 5u, 0, 0}}; return 0; })}};
    // the nude body's outfits are known by the name the game gives them, not by the one in the model's list
    for (int i = 0; i < 40 && !owners::nude_kits(); ++i) {}
    OK(owners::g_nude_kits.size() == 1 && owners::g_nude_kits[0].kit.outfit == 0x2222 && owners::g_nude_kits[0].kit.model == tables::WOMEN[700].model);
    const auto k = owners::kits_with(0x2dd24e78);
    OK(!k.empty() && k[0].model == tables::WOMEN[700].model && k[0].outfit == 0x2222);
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
    // the nude view is the user's, not the character's: an old file's line is not heard, and neither is undo's
    {
        OK(slurp(file).find("nude") == std::string::npos);
        const auto whole = slurp(file);
        { std::ofstream f(file, std::ios::app); f << "nude 1\n"; }
        g_nude_on = false, character_use("character-1"); OK(!g_nude_on);
        g_nude_on = true, character_use("character-1"), undo(); OK(g_nude_on);
        g_nude_on = false;
        { std::ofstream f(file); f << whole; }
        character_use("character-1");
    }
    // a file of before 0.9.8 had its areolas and marks among the freckles, under one bar
    {
        const auto whole = slurp(file);
        const uint32_t a = 0xedfdc91f, a_was = 0x12406d6b, k = skin_tables::MARK_0[3], fr = skin_tables::SPOT_2[1];
        char q[200];
        snprintf(q, sizeof q, "name Character 1\nlook salon\nshape salon\nmarksof salon\ntintsof none\nlayers 0 80\npick 2 0 %08x\npick 2 1 %08x\npick 2 2 %08x\nshare 2 1 50\n", k, a_was, fr);
        { std::ofstream f(file); f << q; }
        g_char_text_of.clear(), character_use("character-1");
        OK(skin::g_pick[skin::PICK_AREOLA][1] == a && skin::g_pick[skin::PICK_MARK][0] == k && skin::g_pick[skin::PICK_SPOTS][2] == fr && !skin::g_pick[skin::PICK_SPOTS][1] && !skin::g_pick[skin::PICK_SPOTS][0]);
        OK(skin::g_amount[skin::AREOLA] == 80 && skin::g_amount[skin::MARKS] == 80 && skin::g_amount[skin::SPOTS] == 80 && skin::g_share[skin::PICK_AREOLA][1] == 50 && skin::g_share[skin::PICK_SPOTS][1] == 100 && skin_is(skin_own()));
        skin::set(skin::MARKS, 20), save_active(), read_people();  // and back as they are now
        OK(skin::g_amount[skin::MARKS] == 20 && skin::g_amount[skin::AREOLA] == 80 && skin::g_pick[skin::PICK_AREOLA][1] == a && skin::g_share[skin::PICK_AREOLA][1] == 50);
        // the marks of 0.9.8 that no piece of the game has are gone, their strength too; one pulled up by its bar is on the face alone
        { std::ofstream f(file); f << "name Character 1\nlook salon\nshape salon\nmarksof salon\ntintsof none\npick 4 0 5754b3a5\npick 4 1 4775658e\npick 4 2 456e1b5d\nconditions 75\n"; }
        g_char_text_of.clear(), character_use("character-1");
        OK(!skin::g_amount[skin::MARKS] && !skin::g_pick[skin::PICK_MARK][0] && !skin::g_pick[skin::PICK_MARK][1] && !skin::g_pick[skin::PICK_MARK][2] && skin_is(skin_own()));
        OK(skin::listed(0x954d48de) < 0 && !skin::blotch(0x954d48de));  // a woman's own faint one still comes with her
        skin::set(skin::MARKS, 30), strength_shown(skin::MARKS);
        OK(skin::g_pick[skin::PICK_MARK][0] && !skin::g_pick[skin::PICK_MARK][1] && !skin::g_pick[skin::PICK_MARK][2]);
        { std::ofstream f(file); f << whole; }
        g_char_text_of.clear(), character_use("character-1");
    }
    // reset goes back to the character's own skin; with another woman's on, to hers
    {
        const uint32_t spot = skin_tables::SPOT_1[2], flush = skin_tables::FLUSH_2[1];
        OK(skin_is(skin_own()) && skin_own().amount[skin::SPOTS] == 40);
        skin::set(skin::SPOTS, 90), skin::set(skin::CELLULITE, 0), skin::set(skin::VEINS, 70), skin::set(skin::ARM_VEINS, 11), skin::set(skin::BELLY_VEINS, 12), skin::set(skin::LEG_VEINS, 13), skin::set(skin::BLUE_VEINS, 45), skin::leg_kind(2), skin::chest_kind(1), skin::set(skin::TONE, -50), skin::pick(skin::PICK_SPOTS, 1, 0); OK(!skin_is(skin_own()));
        save_active(); OK(slurp(g_dir / "people/active.txt").find("veinbars 70 11 12 13 1\nveinlook 45 2\n") != std::string::npos);
        skin::set(skin::ARM_VEINS, 0), skin::set(skin::LEG_VEINS, 0), skin::set(skin::BLUE_VEINS, 0), skin::leg_kind(0), skin::chest_kind(0), read_people(); OK(skin::g_chest_kind == 1 && skin::g_amount[skin::BLUE_VEINS] == 45 && skin::g_leg_kind == 2);
        menu_adjust({.act = A_VEIN_KIND, .arg = 1}, 1); OK(!skin::g_chest_kind && skin::g_leg_kind == 2); skin::chest_kind(1), menu_reset({.act = A_VEIN_KIND, .arg = 1});
        {   // a file till 0.9.12: its bars went five times as far, and Fine was the fifth kind
            int b[5];
            OK(veins_of("veins 15", b) && b[0] == 75 && b[1] == -1 && b[4] == -1 && veins_of("veins 60", b) && b[0] == 100);
            OK(veins_of("veinparts 15 10 20", b) && b[0] == -1 && b[1] == 75 && b[2] == 50 && b[3] == 100);
            OK(veins_of("veinchest 4", b) && b[4] == 1 && b[0] == -1 && veins_of("veinchest 2", b) && !b[4]);
            OK(veins_of("veinbars 15 300 -3 20 1", b) && b[0] == 15 && b[1] == 100 && !b[2] && b[3] == 20 && b[4] == 1 && !veins_of("veinlook 45 2", b) && !veins_of("areola 5", b));
        }
        OK(!skin::g_chest_kind && skin::g_leg_kind == 2);
        menu_reset({.act = A_VEIN_KIND}); OK(!skin::g_leg_kind); menu_adjust({.act = A_VEIN_KIND}, 1); OK(skin::g_leg_kind == 1 && skin::g_amount[skin::LEG_VEINS] == 13);
        OK(skin::g_amount[skin::ARM_VEINS] == 11 && skin::g_amount[skin::BELLY_VEINS] == 12 && skin::g_amount[skin::LEG_VEINS] == 13);
        menu_reset({.act = A_SKIN_SET, .arg = skin::SPOTS}); OK(skin::g_amount[skin::SPOTS] == 40 && skin::g_amount[skin::VEINS] == 70);
        menu_reset({.act = A_PICK, .arg = skin::PICK_SPOTS, .arg2 = 1}); OK(skin::g_pick[skin::PICK_SPOTS][1] == spot);
        g_menu.sure = A_SKIN_CLEAR, menu_enter({.act = A_SKIN_CLEAR});
        OK(skin_is(skin_own()) && skin::g_amount[skin::CELLULITE] == 35 && !skin::g_amount[skin::VEINS] && !skin::g_amount[skin::ARM_VEINS] && !skin::g_amount[skin::BELLY_VEINS] && !skin::g_amount[skin::LEG_VEINS] && !skin::g_amount[skin::BLUE_VEINS] && !skin::g_leg_kind && !skin::g_amount[skin::TONE]);
        people::Person& s = *person("salon");
        const auto skin = s.skin;
        s.skin = {{flush, 2, 30}, {spot, 1, 60}}, g_tints_of = "salon";
        OK(skin_own().amount[skin::FLUSH] == 30 && skin_own().amount[skin::SPOTS] == 60 && !skin_own().amount[skin::CELLULITE] && skin_own().pick[skin::PICK_FLUSH][2] == flush);
        s.skin = skin, g_tints_of.clear();
        skin_back(skin_own()), save_active();
    }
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
    OK(g_shape[0x377b0101] == 0.6938f && g_mine.count(0x377b0101) && g_donor.off.count(0xa187dec1) && g_donor.core.size() == 13 && !g_build);  // 17 with her build, which the folder does not name
    for (const uint32_t h : GAME_OWNED) OK(!g_shape.count(h));
    for (const uint32_t h : OUTFIT_OWNED) OK(!g_shape.count(h));
    menu_tick();
    OK(!g_pic_any);
    on_key(nullptr, VK_F9, 1, VISE_KEY_MOD_REPEAT), menu_tick(); OK(!g_menu.open);
    on_key(nullptr, VK_F9, 1, 0), menu_tick();
    OK(g_menu.open && g_grabbed && g_pic_any && g_menu.rows.size() == 15);
    picture((out / "menu_main.txt").string().c_str());
    const std::string taco = "8d09b19ac63a62be-1";
    to(A_PEOPLE), keys({VK_RETURN}); OK(g_menu.page == Page::People);
    to(A_ADD), keys({VK_RETURN});  // nobody there
    OK(g_say.find("Nobody") == 0);
    picture((out / "menu_people.txt").string().c_str());
    to(A_OPEN, taco.c_str()), keys({VK_RETURN});
    OK(g_menu.page == Page::Person && g_menu.file == taco);
    picture((out / "menu_person.txt").string().c_str());
    OK(g_menu.rows[0].act == A_PUT && g_menu.rows[0].value.empty());
    // what comes across is switched on her own page: nothing, then only the proportions
    to_arg(A_COPY, 0), keys({VK_RETURN}), to_arg(A_COPY, 1), keys({VK_RIGHT}), to_arg(A_COPY, 2), keys({VK_RETURN}), to_arg(A_COPY, 3), keys({VK_RETURN});
    OK(!person(taco)->bring[0] && !person(taco)->bring[3] && g_menu.rows[0].value == "nothing switched on" && slurp(g_dir / "people" / (taco + ".txt")).find("bring 0 0 0 0") != std::string::npos);
    OK(person("salon")->bring[0] && g_look == "salon" && g_shape_of == "salon");  // (nothing changes on Lucia, and the others keep their own)
    to(A_PUT), keys({VK_RETURN}); OK(g_say.find("Nothing of hers") == 0 && g_shape_of == "salon" && !g_change.on);
    to_arg(A_COPY, 1), keys({VK_RETURN});
    OK(g_menu.rows[0].value.empty() && g_menu.rows[g_menu.cur].tick == 1);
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
    to_arg(A_COPY, 0), keys({VK_RETURN}), person(taco)->bring[1] = false, save_person(*person(taco)); OK(person(taco)->bring[0] && g_change.on && g_change.file == taco && g_change.keep_shape == taco);  // some of her is on Lucia: at once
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
        skin::set(skin::COLD, 75), skin::set(skin::TONE, -20);  // a character's cold tint: gone with her complexion
        only(tp, 2), put_on(taco); OK(skin::g_amount[skin::COLD] == 75);
        only(tp, 3), put_on(taco);  // and her tan: she has none the pickers know, so theirs is off
        OK(!skin::g_amount[skin::COLD] && !skin::g_amount[skin::TONE]);
        OK(!skin::g_pick[skin::PICK_TAN][0] && !skin::g_pick[skin::PICK_TAN][1] && !skin::g_pick[skin::PICK_TAN][2] && !skin::g_pick[skin::PICK_FLUSH][2]);  // none of hers: nobody's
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
    keys({VK_ESCAPE}), to(A_OPEN, "salon"), keys({VK_RETURN}), person("salon")->bring[0] = false, to(A_PUT), keys({VK_RETURN});
    OK(g_shape_of == "salon" && g_shape[0x377b0101] == 0.6938f && !g_change.on && g_look == "salon");
    to_arg(A_COPY, 0), keys({VK_RETURN}); OK(person("salon")->bring[0] && slurp(g_dir / "people/salon.txt").find("bring") == std::string::npos);
    {   // her build has a switch of its own, off at first: Lucia keeps her own fat and muscle
        constexpr uint32_t ALL = 0xc0177e17, BUTT = 0x715e8f1f, THIGHS = 0xca9a0cef, CALVES = 0xba26c63b;
        const auto has = [](const rule::Donor& d, uint32_t h) { return rule::has(d.core, h); };
        const auto s = *person("salon");
        const auto on = donor_of(s, true), off = donor_of(s, false);
        OK(!s.build && brings_build(s) && !brings_build(*person("lucia")) && off.ready() && on.core.size() == off.core.size() + 4);
        for (const uint32_t h : {ALL, BUTT, THIGHS, CALVES}) OK(has(on, h) && !has(off, h));
        const std::string look = g_look, shape = g_shape_of;
        const auto person_file = g_dir / "people/salon.txt";
        const auto act = [] { return slurp(g_dir / "people/active.txt"); };
        const auto stop = [&] { g_change = {}, g_look = look, g_shape_of = shape; };
        g_build = false, save_active(); OK(act().find("build 0") != std::string::npos);
        to_arg(A_COPY, 4); OK(g_menu.rows[g_menu.cur].tick == 0);
        keys({VK_RETURN}); OK(person("salon")->build && g_menu.rows[g_menu.cur].tick == 1 && slurp(person_file).find("build 1") != std::string::npos && !g_build && g_change.on && g_change.build && g_change.keep_shape == shape);  // she is on Lucia: at once
        keys({VK_RETURN}); OK(!person("salon")->build && g_change.on && !g_change.build);  // and back, while she still loads
        stop(), person("salon")->build = true;
        put_on("salon"); OK(g_change.on && g_change.build && !g_build && bring_text(*person("salon")).find("build") != std::string::npos);
        stop(), person("salon")->bring[0] = false, put_on("salon"); OK(!g_change.on);  // without her body nothing of it changes
        person("salon")->bring[0] = true;
        // the look says it, not the woman: a character stays as saved, and one of 0.9.15 or before, which says nothing, has Lucia's own
        for (const int now : {0, 1})
            for (const char* line : {"", "build 1\n", "build 0\n"}) {
                const bool want = line[0] && line[6] == '1';
                stop(), g_build = now, person("salon")->build = !want;
                std::istringstream f(std::string("look salon\n") + line + "shape salon\n" + "marksof " + (g_marks_of.empty() ? "none" : g_marks_of) + "\ntintsof none\n");
                OK(state_use(f, "Somebody", "") && g_change.on == (want != (now != 0)) && (g_change.on ? g_change.build : g_build) == want);
            }
        stop(), person("salon")->build = false, save_person(*person("salon"));
        // at the start: only a look that says so has it; a folder of 0.9.15 and a new one have Lucia's own
        const std::string was = act();
        const auto start = [&](const std::string& text) { std::ofstream(g_dir / "people/active.txt") << text; read_people(); return rule::has(g_donor.core, ALL); };
        const auto donor = g_donor;
        use_donor(donor_of(s, true), 2);  // 0.9.15 had it on her, and wrote so in worn.txt
        g_worn_ever.clear(), g_donor = donor_of(*person("salon"), true); OK(!start("look salon\nshape salon\nmarksof none\ntintsof none\n") && !g_build && g_donor.off.count(ALL));
        g_donor = donor_of(*person("salon"), true); OK(start("look salon\nbuild 1\nshape salon\nmarksof none\ntintsof none\n") && g_build);
        g_donor = donor; g_donor = donor_of(s, true); OK(!start("look salon\nbuild 0\nshape salon\nmarksof none\ntintsof none\n") && !g_build && g_donor.off.count(ALL));  // and what was on her comes off
        g_donor = donor_of(*person("salon"), true); std::filesystem::remove(g_dir / "people/active.txt"), read_people(); OK(!g_build && !rule::has(g_donor.core, ALL));
        g_donor = on; start(was); menu_rows();
    }
    {   // a woman's switches: at once while something of hers is on Lucia, else for the next "Put on Lucia"
        const std::string look = g_look, shape = g_shape_of, marks = g_marks_of, tints = g_tints_of;
        const auto sliders = g_sliders;
        const bool build = g_build;
        const auto undo = g_undo;
        const auto on = g_donor;
        const auto page = g_menu.page;
        const auto file = g_menu.file, chr = g_menu.chr;
        const auto back = g_menu.back;
        const int cur = g_menu.cur;
        people::Person &t = *person(taco), &s = *person("salon");
        const auto t0 = t, s0 = s;
        const auto turn = [](const char* f, int part) { menu_go(Page::Person, f), menu_rows(), to_arg(A_COPY, part), keys({VK_RETURN}); };
        const auto value = [](const char* f, int act, int arg) { menu_go(Page::Person, f), menu_rows(); for (const auto& r : g_menu.rows) if (r.act == act && r.arg == arg) return r.value; return std::string("?"); };
        for (int i = 0; i < 4; ++i) t.bring[i] = s.bring[i] = true;
        t.build = s.build = false, g_change = {}, g_build = false, g_live.clear();
        g_look = g_shape_of = g_marks_of = g_tints_of = "salon", g_donor = donor_of(s, false), g_sliders = {{0x5a502ae2, 0.3f}}, set_shape();
        OK(value("salon", A_PUT, 0) == "on her now" && value(taco.c_str(), A_PUT, 0).empty() && !live(t) && live(s) && !live(*person("lucia")));
        turn(taco.c_str(), 1); OK(!t.bring[1] && g_shape_of == "salon" && !g_change.on);  // nothing of hers is on Lucia
        turn(taco.c_str(), 1); OK(t.bring[1] && g_shape_of == "salon" && !g_change.on);
        turn("salon", 1); OK(g_shape_of == "lucia" && g_look == "salon" && g_sliders.size() == 1 && g_shape.size() == 1);  // off: Lucia's own; the sliders stay
        OK(slurp(g_dir / "people/active.txt").find("shape lucia") != std::string::npos);
        turn("salon", 1); OK(g_shape_of == "salon" && g_shape.size() > 1);
        turn("salon", 3); OK(g_tints_of.empty() && g_marks_of == "salon"); turn("salon", 3); OK(g_tints_of == "salon");
        turn("salon", 2); OK(g_marks_of.empty() && g_tints_of == "salon"); turn("salon", 2); OK(g_marks_of == "salon");
        // her head and body off: Lucia's own, with the proportions that were on; and on again
        turn("salon", 0); OK(g_look == "lucia" && g_shape_of == "salon" && g_donor.head == LUCIA_WHO.head && !g_change.on);
        turn("salon", 1), turn("salon", 2), turn("salon", 3); OK(g_shape_of == "lucia" && g_marks_of.empty() && g_tints_of.empty() && live(s));  // nothing left of her, but her page is still open
        turn("salon", 0); OK(g_change.on && g_change.file == "salon" && g_change.keep_shape == "lucia");
        turn("salon", 1); OK(g_change.on && g_change.keep_shape == "salon" && g_shape_of == "salon");  // another switch while she loads
        turn("salon", 4); OK(g_change.on && g_change.build && g_change.keep_shape == "salon");
        g_change = {}, g_look = g_shape_of = "lucia", g_marks_of.clear(), g_tints_of.clear();
        menu_go(Page::Main, ""), menu_rows(); OK(g_live.empty() && !live(s));
        turn("salon", 0); OK(g_look == "lucia" && !g_change.on);
        // another's part is not taken off by her switch
        g_look = "salon", g_shape_of = taco, turn("salon", 1); OK(g_shape_of == taco);
        OK(value("salon", A_COPY, 4) != "" || s.bring[0]);
        s.bring[0] = false; OK(value("salon", A_COPY, 4) == "only with her body");
        t.skin.clear(); OK(value(taco.c_str(), A_COPY, 3) == (has_own(t, 3) ? "" : "she has none"));
        t.skin = {{skin_tables::FLUSH_2[1], 2, 40}}; OK(has_own(t, 3) && value(taco.c_str(), A_COPY, 3).empty());
        t = t0, s = s0, save_person(t), save_person(s);
        g_change = {}, g_live.clear(), g_look = look, g_shape_of = shape, g_marks_of = marks, g_tints_of = tints, g_sliders = sliders, g_build = build, g_donor = on;
        wear_skin(), set_shape(), save_active(), g_undo = undo, g_menu.page = page, g_menu.file = file, g_menu.chr = chr, g_menu.back = back, menu_rows(), g_menu.cur = cur;
    }
    {   // one switch over all of it: Lucia's own weight and muscle
        constexpr uint32_t ALL = 0xc0177e17;
        const auto act = [] { return slurp(g_dir / "people/active.txt"); };
        const auto on_her = [&] { return rule::has(donor_of(*person(g_look), g_build).core, ALL); };
        const people::Slider* fat = nullptr;
        for (const auto& x : people::SLIDERS) if (!fat && x.game()) fat = &x;
        const std::string look = g_look, shape = g_shape_of;
        const auto sliders = g_sliders;
        const bool build = g_build;
        const size_t undo_n = g_undo.size();
        g_look = g_shape_of = "salon", g_build = true, g_sliders[fat->up] = 0.5f, set_shape();
        OK(!g_own_weight && on_her() && g_shape.count(fat->up) && !games_own(*fat));
        own_weight_set(true);
        OK(g_own_weight && g_build && !on_her() && g_change.on && g_change.build && !g_shape.count(fat->up) && g_sliders.count(fat->up) && games_own(*fat) && !shape_now().count(fat->up));
        OK(act().find("ownweight 1") != std::string::npos && active_text().find("ownweight") == std::string::npos);
        g_change = {};
        slide_to(*fat, 0.9f); OK(g_sliders[fat->up] == 0.5f && g_say.find("switch it off") != std::string::npos);
        menu_go(Page::Person, "salon"), menu_rows();
        for (const auto& r : g_menu.rows) if (r.act == A_COPY && r.arg == 4) { const bool b = person("salon")->build; OK(!r.tick && r.value == "Lucia's is on"); menu_adjust(r, 1); OK(person("salon")->build == b); break; }
        menu_back();
        {   // a character saved with her build: Lucia's own all the same
            std::istringstream f("look salon\nbuild 1\nshape salon\nmarksof none\ntintsof none\n");
            const auto undo = g_undo; OK(state_use(f, "Somebody", "") && g_own_weight); g_undo = undo, g_change = {}, g_build = true, g_look = "salon";
        }
        g_donor = donor_of(*person("salon"), g_build);
        g_kept.push_back({0x0badf00d, 1, people::P_BUILD}), kept_off();  // a layer for every body that makes her fat or slim
        OK(!rule::has(with_kept({{1, 1}, {0x0badf00d, 1}}), 0x0badf00d) && g_donor.off.count(0x0badf00d));
        g_own_weight = false, kept_off(); OK(rule::has(with_kept({{1, 1}}), 0x0badf00d) && !g_donor.off.count(0x0badf00d));
        g_kept.pop_back(), g_worn_ever.erase(0x0badf00d), kept_off();
        g_own_weight = true, g_sliders = sliders, save_active(), g_donor = g_salon, read_people(); OK(g_own_weight);  // the next start of the game
        g_look = "salon", g_build = true, g_sliders[fat->up] = 0.5f;
        own_weight_set(false); OK(!g_own_weight && on_her() && g_shape.count(fat->up) && act().find("ownweight 0") != std::string::npos);  // nothing of theirs was forgotten
        g_change = {}, g_look = look, g_shape_of = shape, g_sliders = sliders, g_build = build, set_shape(), save_active(), g_undo.resize(std::min(undo_n, g_undo.size())), menu_rows();
    }
    // what a change does once the pieces are there
    const auto fit = people::fit(*person(taco), g_kinds);
    OK(fit.no.empty());
    const auto salon_head = g_donor.head;
    use_donor(fit.donor, 1);
    OK(g_donor.head == 0xde78ce50 && g_donor.off.count(salon_head) && g_donor.off.count(0xa187dec1) && g_kit == 1 && slurp(g_dir / "people/worn.txt").find("de78ce50") != std::string::npos);
    use_donor(g_salon, 2);
    OK(g_donor.head == salon_head && !g_donor.off.count(salon_head) && g_donor.off.count(0xde78ce50));
    {   // the women that come with the mod: a folder of their own, only read; whatever the user has of the same name goes first
        const fs::path mine = g_dir / "people", theirs = g_dir / "default_people";
        const std::string mine_before = slurp(mine / (taco + ".txt")), a = "8d09b19ac63a62be-7", b = "8d09b19ac63a62be-8";
        fs::create_directories(theirs);
        const auto put = [&](const std::string& file, const char* name) { people::Person p = *person(taco); p.name = name; std::ofstream f(theirs / (file + ".txt")); people::write(f, p); };
        put(taco, "Not hers"), put(a, "Shipped A"), put(b, "Shipped B");
        const std::string a_before = slurp(theirs / (a + ".txt"));
        const auto count = [] { return g_people.size(); };
        const size_t n = count();
        const auto again = [&] { g_undoing = true, read_people(), g_undoing = false; };
        again();
        OK(count() == n + 2 && person(taco)->name == "Taco lady" && !person(taco)->shipped && person(a)->shipped && person(b)->shipped);
        keep_learned(*person(a)); OK(person(a)->shipped && !fs::exists(mine / (a + ".txt")));  // what the mod reads by itself makes no file
        person(a)->bring[2] = false; OK(save_person(*person(a)) && !person(a)->shipped && fs::exists(mine / (a + ".txt")));  // the user's change does
        remove_person(b); OK(!person(b) && fs::exists(theirs / (b + ".txt")) && fs::exists(mine / "removed" / (b + ".txt")));
        put(a, "New A"), put(b, "New B");  // an update brings new files: hers stay, and who was taken out stays out
        again(); OK(count() == n + 1 && person(a)->name == "Shipped A" && !person(a)->bring[2] && !person(b));
        OK(person_back(b) && !person(b)->shipped && person(b)->name == "Shipped B");
        OK(slurp(mine / (taco + ".txt")) == mine_before && a_before.find("Shipped A") != std::string::npos && slurp(theirs / (a + ".txt")).find("New A") != std::string::npos);
        fs::remove_all(theirs), fs::remove(mine / (a + ".txt")), fs::remove(mine / (b + ".txt"));
        again(); OK(count() == n && !person(a) && person(taco));
        menu_tick();
    }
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
    const auto has_row = [] { menu_rows(); return std::any_of(g_menu.rows.begin(), g_menu.rows.end(), [](const auto& r) { return r.act == A_BODY_VARIANT; }); };
    std::string look_was = g_look, seen_known;
    for (const auto& q : g_people) {  // always there, and says so where there is nothing to choose
        const bool known = q.file == "salon" || std::any_of(q.items.begin(), q.items.end(), [](const auto& i) { return body_variants::known(i.h); });
        g_look = q.file; OK(has_row() && body_choice(q) == known);
        to(A_BODY_VARIANT); OK((g_menu.rows[g_menu.cur].value == "one kind only") == !known);
        if (!known) { keys({VK_RIGHT}); OK(!skin::g_body_variant.load() && !g_change.on && g_say.find("one kind of skin") != std::string::npos); }
        if (known && !q.builtin) seen_known = q.file;
    }
    {   // the salon woman, who is not in a file: all three, whole, and her build still by its switch
        const uint32_t up[] = {0x806b7d17, 0x806b7d17, 0xa6577e3d, 0xbc717a02}, low[] = {0x2d338191, 0x2d338191, 0x085575a3, 0xa1137023};
        const size_t n = donor_of(*person("salon"), true).core.size();
        for (int v = 0; v < 4; ++v) {
            skin::body_variant(v);
            const auto d = donor_of(*person("salon"), true);
            OK(d.ready() && d.upper == up[v] && d.lower == low[v] && rule::has(d.core, up[v]) && rule::has(d.core, low[v]) && d.core.size() == n && d.head == g_salon.head);
        }
        // one that is not in memory: waited for, then given up for her own
        const double was = g_now;
        skin::body_variant(2); OK(body_wait(0x12345678) == Body::Other && body_wait(up[2]) == Body::Wait && owners::g_wants.count(up[2]));
        for (int i = 0; i < 9; ++i) { g_now += 1; OK(body_wait(up[2]) == Body::Wait); }
        g_now += 1.1; OK(body_wait(up[2]) == Body::Lost && !skin::g_body_variant.load() && body_wait(up[2]) == Body::Other);
        owners::g_wants.erase(up[2]), g_now = std::max(was, g_now);
    }
    OK(!seen_known.empty()); g_look = seen_known, menu_rows();
    to(A_BODY_VARIANT); OK(g_menu.rows[g_menu.cur].value == "as she is");
    keys({VK_RIGHT, VK_RIGHT}); OK(skin::g_body_variant.load() == 2 && g_menu.rows[g_menu.cur].value == "toned" && slurp(g_dir / "people/active.txt").find("body 2") != std::string::npos);
    keys({VK_LEFT, VK_LEFT}); OK(skin::g_body_variant.load() == 0 && g_menu.rows[g_menu.cur].value == "as she is");
    g_look = look_was, menu_rows();
    to_arg(A_SKIN_SET, skin::TONE);
    keys({VK_RIGHT, VK_RIGHT, VK_DOWN, VK_RIGHT, VK_DOWN, VK_RIGHT, VK_DOWN, VK_RIGHT, VK_DOWN, VK_RIGHT});  // darker, redder, areola colour, tan strength, the next ready-made tan set
    OK(skin::g_amount[skin::TONE] == 10 && skin::g_amount[skin::HUE] == 5 && skin::g_amount[skin::WARM] == 5 && skin::g_amount[skin::TAN] == 5 && skin::tan_set() == 1 && skin::g_pick[skin::PICK_TAN][1] == skin::TAN_SETS[1][1]);
    keys({VK_DOWN, VK_RIGHT}); OK(g_menu.rows[g_menu.cur].act == A_PICK && skin::tan_set() != 1 && skin::g_pick[skin::PICK_TAN][0] && g_menu.rows[g_menu.cur - 1].value == "your own mix");
    keys({VK_DELETE}); OK(!skin::g_pick[skin::PICK_TAN][0] && g_menu.rows[g_menu.cur].value == "none");
    to_arg(A_SKIN_SET, skin::CELLULITE), keys({VK_RIGHT, VK_RIGHT});
    {
        const auto a = slurp(g_dir / "people/active.txt");
        char q[40];
        snprintf(q, sizeof q, "pick 0 1 %08x", skin::TAN_SETS[1][1]);
        OK(a.find("colour 10 5") != std::string::npos && a.find("hue 5") != std::string::npos && a.find("cold 0") != std::string::npos && a.find(q) != std::string::npos && a.find("pick 0 0 00000000") != std::string::npos && a.find("skin 0 10 5") != std::string::npos && a.find("layers 0 0") != std::string::npos);
    }
    picture((out / "menu_skin.txt").string().c_str());
    keys({VK_DELETE}); OK(!skin::g_amount[skin::CELLULITE]);
    to(A_SKIN_CLEAR), keys({VK_RETURN}); OK(skin::any() && g_menu.sure == A_SKIN_CLEAR);
    keys({VK_RETURN}); OK(!skin::any() && !skin::g_pick[skin::PICK_TAN][0]);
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
        // the lock another mod has put its own on (pull request 2): the build's bytes or a jump are fine, anything else is not
        const auto near_at = reinterpret_cast<uintptr_t>(near_jump), plain_at = reinterpret_cast<uintptr_t>(plain);
        const Site here{0, S_LOCK_ENTER.bytes};
        uint8_t own[16];
        memcpy(own, S_LOCK_ENTER.bytes.data(), 16);
        OK(site_or_jump(near_at, here) && site_or_jump(reinterpret_cast<uintptr_t>(own), here) && !site_or_jump(plain_at, here) && !site_or_jump(reinterpret_cast<uintptr_t>(nowhere), here));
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
    shape_checks();
    nude_checks();
    character_checks(out);
    owners_checks();
    crowd_checks();
    others_checks();
    pause_checks();
    copy_checks(out, 0), copy_checks(out, 1), jason_checks(out);
    find_checks(out);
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
