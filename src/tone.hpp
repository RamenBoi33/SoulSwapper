// Her skin colour, by layers of ours entered in the game's table of layers.
//  - Redder / paler: one layer per body zone (head, upper, lower) in the first place of a zone's list, which holds a tint
//    without a mask, two numbers. The second is blood. The first turned skin blue when tried (0.5.0, where it was offered
//    under a wrong name): it is the "Cold / blue tint" bar. The game's own people have 0.1 to 0.92 there.
//  - Darker / lighter: one layer per zone (all five) in the skin's colour group, as tans are: melanin, through a mask. The
//    game has none that covers a zone evenly, so ours names no mask but leaves the mask switched ON: for a texture that is
//    not there the game hands out one of four stand-ins by the byte after the switch (0x144F4C6F0: white, black, clear, flat
//    normal - made at 0x145BFE5xx), and 0 is the white one. (0.4.0 and Modmee switch the mask OFF: then the shader is given
//    texture number 0 of the game's whole table, whatever that is - the pattern 0.4.0 drew.)
//    The material has a second pigment number beside melanin, which Modmee calls the melanin blend (+0x84 of the
//    material): the "Pigment mix" bar (to 0.7.10, back in 0.9.1 at the owner's ask). Seen in the game (the mod's owner):
//    it works on her areolas, freckles and moles, and can lighten the skin around freckles; with her skin made lighter it
//    works on all of her; with it made darker the number has to be the game's -2 (see second_of), so the bar gives way.
// They live in memory of their own that is never given back: the game's lists may point there.
// The way in (the table, the shape of its records) is Modmee's skin.inc (KLVS, Z-ROX).
// Included inside skin.hpp's namespace. SPDX-License-Identifier: GPL-3.0-or-later
namespace tone {
inline const Site S_ALLOC16{0x04F97130, {0xba, 0x10, 0x00, 0x00, 0x00, 0xe9, 0x36, 0x50, 0xe0, 0xff}};
constexpr uintptr_t RVA_BUCKETS = 0x0A9D6368, RVA_NBUCKETS = 0x0A9D6370, RVA_COUNT = 0x0A9D6378, RVA_RECORDS = 0x0A9D7548;
constexpr int REDS = 3, DARKS = 5, VEIN = REDS + DARKS, LEG_KINDS = 5, CHEST_KINDS = 2, CHEST_MORE = 3 + LEG_KINDS, VEIN_PARTS = CHEST_MORE + CHEST_KINDS - 1, ALL = VEIN + VEIN_PARTS, TEMPLATES = REDS + 1;
// an even tint and nothing else, one per zone; then a flush on the head: one layer of the colour group that only tints
constexpr uint32_t TEMPLATE[TEMPLATES] = {0xCFF7F1F3, 0xA0518DFE, 0x86E788E1, 0xA4EEE66A};
// The veins of the chest, the arms and the belly. The game has one drawing of veins for all of the upper body; each of ours is
// that layer behind the mask of another of the game's: an oval over the chest, the lines of the arms' veins, the belly.
// The chest's are twice as strong as the game's (the owner's wish); the drawing is fainter on the belly, which has more.
// The legs have five drawings of their own, one layer each: the picker has one of them on.
constexpr int VEINS_PLACE = 4;
struct Part {
    uint32_t veins;  // the game's layer that is copied
    uint32_t mask;   // the one whose mask it gets; 0: it stays as it is
    int place;       // ... and that mask's place there
    int zone;
    float opacity;   // the game's is 0.6 on the upper body
    float strength;  // the layer's own, on top of it: 1 here, up to 5 in others of the game's
    uint32_t pattern = 0;  // one of the game's repeating pictures instead of the drawing: the layer that has it, and its place there
    int pattern_place = 0;
    float times = 1, relief = 0;  // so often over the whole of the skin's picture; how much it is raised
};
constexpr Part PARTS[VEIN_PARTS] = {{0xADD67646, 0x877BEF8B, 19, 1, 1.f, 1.2f}, {0xADD67646, 0x66A30EDA, 20, 1, 0.6f, 1.f}, {0xADD67646, 0xE67BAC16, 19, 1, 1.f, 2.f},
                                      {0xB2727846, 0, 0, 2, 0.4f, 1.f}, {0xAA27F34F, 0, 0, 2, 0.6f, 1.f}, {0xC7D62C21, 0, 0, 2, 0.6f, 1.f}, {0x875DED96, 0, 0, 2, 0.5f, 1.f}, {0xDFF1D722, 0, 0, 2, 0.4f, 1.f},
                                      // the breasts themselves: the drawing's lines end above them (0.028 of that oval, most of it at its upper edge)
                                      {0xADD67646, 0x877BEF8B, 19, 1, 1.f, 1.f, 0x2E3B6F6B, 4, 3.f, 0.f}};
// A bar at 100: a fifth of the strengths above. Till 0.9.12 it was all of them, and the owner kept every bar at about 15.
constexpr float VEINS_FULL = 0.2f;
constexpr int veins_now(int before) { return std::clamp(before * 5, 0, 100); }  // a bar of then
constexpr const char* PART_NAMES[VEIN_PARTS] = {"chest", "arms", "belly", "legs, thin", "legs, bold", "legs, web", "legs, branching", "legs, spider", "chest, fine"};
// Their colour: red, green and blue at 0x8C of the material, how much of the drawing it takes at 0x78, and 0x90, which is 1 in
// every coloured one of the game's (c207af86 is its own in blue: 0, 101, 138). Most have next to none, so only the relief shows.
constexpr uint8_t BLUE[3] = {0, 80, 190};
constexpr float BLUE_DRAWN = 3.f;
constexpr int DARK_PLACE = 13;  // the three places of the skin's colour are alike
constexpr size_t PRE = 0x58, REF = 0x80, LAY = 0x60, MAT = 0xB0, BLOCK = 0x10000;
// At 100 %: redder, paler (the game's own go from -0.3 to 0.25); darker or lighter (0.5 is the whole width of the shader's
// melanin axis, Modmee).
constexpr float RED = 0.40f, PALE = -0.30f, MELANIN = 0.5f;
constexpr uint32_t name(int i, int part, int side = 0) { return 0x4d560000u + static_cast<uint32_t>(side * 0x1000 + part * 0x100 + i); }  // Jason has layers of his own
constexpr std::array<uint32_t, REDS> RED_ID = {name(0, 0), name(1, 0), name(2, 0)};
constexpr std::array<uint32_t, DARKS> DARK_ID = {name(3, 0), name(4, 0), name(5, 0), name(6, 0), name(7, 0)};
constexpr uint32_t vein_id(int part) { return name(VEIN + part, 0); }
constexpr uint32_t id_at(int i, int side = 0) { return name(i, 0, side); }
constexpr uint32_t red_id(int zone, int side) { return name(zone, 0, side); }
constexpr uint32_t dark_id(int zone, int side) { return name(REDS + zone, 0, side); }
// Darker above 0. Lighter goes twice as far at its end: the game's own layers that bleach go down to -1. The way there is
// bent, so that a little lighter stays about what it was.
constexpr float melanin_of(int tone)
{
    const float t = static_cast<float>(tone < -100 ? -100 : tone > 100 ? 100 : tone) / 100.f;
    return MELANIN * (t < 0 ? t * (1 - t) : t);
}
// The second pigment number of a layer that darkens: -2, as in every layer of the game's that puts melanin over a whole
// part of the skin (its 64 tans: 0.19, -2, 0). With 0 there and anything above, her skin darkened and a pale ring stood
// around the areolas. A layer without melanin, or one that lightens, has 0 as the game's have.
// Otherwise the user's "Pigment mix", 0 to -1 as the game's own spots have it.
constexpr float second_of(float melanin, int areola = 0) { return melanin > 0 ? -2.f : -static_cast<float>(areola < 0 ? 0 : areola > 100 ? 100 : areola) / 100.f; }
constexpr float cold_of(int cold) { return static_cast<float>(cold < 0 ? 0 : cold > 100 ? 100 : cold) / 100.f; }
constexpr float blood_of(int warm) { return warm > 0 ? RED * static_cast<float>(warm) / 100.f : -PALE * static_cast<float>(warm) / 100.f; }

constexpr uint64_t MAGIC = 0x384e4f5450415753ull;
struct Block {
    uint64_t magic;
    uintptr_t base;      // the game's array of records when ours were placed
    uintptr_t pre[ALL];  // 0: not written
    alignas(16) uint8_t ref[ALL][REF];
    alignas(16) uint8_t lay[ALL][LAY];
    alignas(16) uint8_t mat[ALL][MAT];
    struct Look {
        uint8_t rgb[3];
        float drawn, full;
    } look[VEIN_PARTS];  // the veins' colour as the game has it
    alignas(16) uint8_t area[1];
};
struct Ours {
    Block* block = nullptr;
    std::string failed;  // for the menu; empty: fine, or not tried yet
    double next = 0;
    std::atomic<float> melanin{0}, blood{0}, cold{0}, blend{0};  // what ours hold
    std::atomic<int> blue{0};
} g_ours[2];
Ours& here() { return g_ours[g_side]; }

// The game finds a record as its array + a 32-bit number * 0x58: ours have to lie above the array, a whole number of records on.
Block* block_above(uintptr_t base)
{
    MEMORY_BASIC_INFORMATION m{};
    uintptr_t a = (base + 0x100000 + 0xffff) & ~uintptr_t(0xffff);
    const uintptr_t end = base + PRE * 0xffff0000ull;
    for (int n = 0; n < 200000 && a < end && VirtualQuery(reinterpret_cast<const void*>(a), &m, sizeof m); ++n) {
        const uintptr_t to = reinterpret_cast<uintptr_t>(m.BaseAddress) + m.RegionSize;
        const uintptr_t at = (std::max(a, reinterpret_cast<uintptr_t>(m.BaseAddress)) + 0xffff) & ~uintptr_t(0xffff);
        if (m.State == MEM_FREE && at + BLOCK <= to)
            if (void* p = VirtualAlloc(reinterpret_cast<void*>(at), BLOCK, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE))
                return static_cast<Block*>(p);
        if (to <= a)
            break;
        a = to;
    }
    return nullptr;
}
template <class T>
void put(uint8_t* at, T v) { memcpy(at, &v, sizeof v); }
// Our numbers into our layers: the game reads them when it next puts her skin together.
void values(float melanin, float blood, float cold, float blend)
{
    auto& o = here();
    o.melanin.store(melanin), o.blood.store(blood), o.cold.store(cold), o.blend.store(blend);
    if (o.block)
        for (int i = 0; i < VEIN; ++i)
            if (o.block->pre[i]) {
                if (i < REDS)
                    put(o.block->mat[i] + 0x78, cold), put(o.block->mat[i] + 0x88, blood);
                else
                    put(o.block->mat[i] + 0x80, melanin), put(o.block->mat[i] + 0x84, blend);
            }
}
struct Copy {
    uint8_t p[PRE], f[REF], l[LAY], m[MAT];
};
std::string copy_of(uintptr_t from, int place, Copy& c)
{
    uint8_t slot[29];
    uintptr_t refs = 0, lay = 0, mat = 0;
    if (!from || !safe_read(from + 0x18, slot, sizeof slot) || slot[place] > 28 || !rd(from + 0x40, refs) || refs < 0x10000)
        return "the game's layer to copy is not there";
    const uintptr_t ref = refs + size_t(slot[place]) * REF;
    if (!rd(ref + 0x60, lay) || lay < 0x10000 || !rd(lay + 0x40, mat) || mat < 0x10000)
        return "the game's layer to copy is not whole";
    if (!safe_read(from, c.p, PRE) || !safe_read(ref, c.f, REF) || !safe_read(lay, c.l, LAY) || !safe_read(mat, c.m, MAT))
        return "the game's layer to copy cannot be read";
    return "";
}
// Record i: its layer, material and entry are ours, its place in the game's array is first + i.
void place(Block& B, uintptr_t first, int i, Copy& c, int zone, int at)
{
    put(c.m + 0x74, name(i, 2, g_side));
    put(c.l + 0x40, reinterpret_cast<uintptr_t>(B.mat[i])), put(c.l + 0x48, name(i, 1, g_side)), put(c.l + 0x4C, name(i, 2, g_side));
    put(c.f + 0x60, reinterpret_cast<uintptr_t>(B.lay[i])), put(c.f + 0x68, name(i, 1, g_side)), put(c.f + 0x6C, 1.f), c.f[0x75] = 1;
    memset(c.p + 0x18, 0xff, 29), c.p[0x18 + at] = 0;
    put(c.p + 0x38, uint32_t{1}), put(c.p + 0x3C, uint32_t{1}), put(c.p + 0x40, reinterpret_cast<uintptr_t>(B.ref[i])), put(c.p + 0x48, name(i, 0, g_side));
    c.p[0x50] = static_cast<uint8_t>(zone);
    memcpy(B.mat[i], c.m, MAT), memcpy(B.lay[i], c.l, LAY), memcpy(B.ref[i], c.f, REF);
    B.pre[i] = first + size_t(i) * PRE;
    memcpy(reinterpret_cast<void*>(B.pre[i]), c.p, PRE);
}
// from: the game's own whole-zone tints of the three zones, then its layer of the colour group. "" or why not.
std::string write(Block& B, uintptr_t base, const uintptr_t* from)
{
    const uintptr_t area = reinterpret_cast<uintptr_t>(B.area), end = reinterpret_cast<uintptr_t>(&B) + BLOCK;
    const uintptr_t first = base + (area - base + PRE - 1) / PRE * PRE;
    if ((base & 7) || area <= base || first + ALL * PRE > end || (first - base) / PRE + ALL > 0xffffffffull)
        return "no place for our layers";
    Copy c;
    for (int z = 0; z < REDS; ++z) {
        if (const auto why = copy_of(from[z], 0, c); !why.empty())
            return why;
        uint64_t names[4];
        memcpy(&names[0], c.l, 8), memcpy(&names[1], c.m, 8), memcpy(&names[2], c.m + 0x10, 8), memcpy(&names[3], c.m + 0x20, 8);
        if (c.p[0x50] != z || c.f[0x75] != 1 || names[0] || names[1] || names[2] || names[3])  // no mask, no texture
            return "the game's layer to copy is not an even tint";
        put(c.m + 0x78, here().cold.load()), put(c.m + 0x88, here().blood.load());
        place(B, first, z, c, z, 0);
    }
    for (int z = 0; z < DARKS; ++z) {
        if (const auto why = copy_of(from[REDS], 12, c); !why.empty())
            return why;
        for (int t = 0; t < 3; ++t)  // the material: no textures, our shift, full strength
            put(c.m + 0x10 * t, uint64_t{0}), c.m[0x10 * t + 8] = 0;
        put(c.m + 0x78, 1.f), put(c.m + 0x7C, 0.f), put(c.m + 0x80, here().melanin.load()), put(c.m + 0x84, here().blend.load()), put(c.m + 0x88, 0.f), put(c.m + 0xA0, 1.f), c.m[0xA8] = 4;
        put(c.l, uint64_t{0}), c.l[8] = 1, c.l[9] = 0;  // the layer's mask: no name, switched on, stand-in 0 - the game's white texture
        put(c.l + 0x50, 1.f), c.l[0x5C] = 4, c.l[0x5D] = static_cast<uint8_t>(z);
        put(c.f + 0x18, uint64_t{0}), c.f[0x20] = 0;  // the entry: no mask of its own
        c.f[0x74] = DARK_PLACE;
        place(B, first, REDS + z, c, z, DARK_PLACE);
    }
    B.base = base;
    return "";
}
void blue_put(Block& B, int part, int blue)  // 0: as the game has it, 100: BLUE
{
    const float t = static_cast<float>(std::clamp(blue, 0, 100)) / 100.f;
    const auto& was = B.look[part];
    uint8_t* const m = B.mat[VEIN + part];
    for (int i = 0; i < 3; ++i)
        m[0x8C + i] = static_cast<uint8_t>(was.rgb[i] + (BLUE[i] - was.rgb[i]) * t + 0.5f);
    put(m + 0x78, was.drawn + (std::max(BLUE_DRAWN, was.drawn) - was.drawn) * t), put(m + 0x90, was.full + (1 - was.full) * t);
}
void blue_all(int blue)
{
    here().blue.store(blue);
    for (int i = 0; here().block && i < VEIN_PARTS; ++i)
        if (here().block->pre[VEIN + i])
            blue_put(*here().block, i, blue);
}
// The veins of one part, beside the colours: without them the rest works all the same.
std::string write_veins(Block& B, uintptr_t base, int part, uintptr_t veins, uintptr_t masked, uintptr_t patterned = 0)
{
    Copy c, m, t;
    if (auto why = copy_of(veins, VEINS_PLACE, c); !why.empty())
        return why;
    const Part& p = PARTS[part];
    if (c.p[0x50] != p.zone || c.f[0x75] != 1)
        return "the game's vein layer is another";
    if (p.mask) {
        if (auto why = copy_of(masked, p.place, m); !why.empty())
            return why;
        uint64_t mask = 0;
        memcpy(&mask, m.l, 8);
        if (m.p[0x50] != p.zone || !mask || m.l[8] != 1)
            return "the mask is another";
        memcpy(c.l, m.l, 0x10);  // the mask: its name, switched on
    }
    if (p.pattern) {  // its picture and that one's relief, in the colour of the veins
        if (auto why = copy_of(patterned, p.pattern_place, t); !why.empty())
            return why;
        uint64_t picture = 0;
        memcpy(&picture, t.m, 8);
        if (!picture || t.m[8] != 1)
            return "the pattern is another";
        memcpy(c.m, t.m, 0x20);
        c.m[0x18] = p.relief > 0 && t.m[0x18] == 1;
        for (int at = 0x30; at < 0x40; at += 4)
            put(c.m + at, p.times);
        put(c.m + 0x7C, p.relief);
    }
    put(c.l + 0x50, p.strength);
    const uintptr_t area = reinterpret_cast<uintptr_t>(B.area);
    place(B, base + (area - base + PRE - 1) / PRE * PRE, VEIN + part, c, p.zone, VEINS_PLACE);
    put(B.ref[VEIN + part] + 0x6C, p.opacity * VEINS_FULL);
    auto& look = B.look[part];
    memcpy(look.rgb, c.m + 0x8C, 3), memcpy(&look.drawn, c.m + 0x78, 4), memcpy(&look.full, c.m + 0x90, 4);
    if (!std::isfinite(look.drawn + look.full))
        look.drawn = look.full = 1;
    blue_put(B, part, here().blue.load());
    return "";
}
uintptr_t game_alloc(size_t n)  // the game's own, as its table takes its nodes from: its own clearing gives them back
{
    __try {
        return reinterpret_cast<uintptr_t (*)(size_t)>(g_base + S_ALLOC16.rva)(n);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}
// On the tick, once a second and after a load: ours are in the game's table. True when they had to be put there.
bool keep()
{
    auto& o = here();
    const char* const kept = g_side ? "SOULSWAPPER_TONE_JASON" : "SOULSWAPPER_TONE";
    if (g_loading || g_now < o.next || !o.failed.empty())
        return false;
    o.next = g_now + 1;
    const auto fail = [&](const std::string& why) {
        o.failed = "not possible (" + why + ").";
        logf("skin colour: %s", why.c_str());
        return false;
    };
    if (!site_ok(S_ALLOC16))
        return fail("the game's code is not 1.0.2.1's");
    uintptr_t base = 0, buckets = 0;
    uint32_t nb = 0;
    if (!rd(g_base + RVA_RECORDS, base) || !rd(g_base + RVA_BUCKETS, buckets) || !rd(g_base + RVA_NBUCKETS, nb) || base < 0x10000 || buckets < 0x10000 || !nb || nb > 0x100000)
        return false;  // not filled yet
    if (!o.block) {  // one of an earlier run of this DLL
        char v[32] = {};
        uint64_t magic = 0;
        if (GetEnvironmentVariableA(kept, v, sizeof v))
            if (const auto a = static_cast<uintptr_t>(_strtoui64(v, nullptr, 16)); a >= 0x10000 && rd(a, magic) && magic == MAGIC)
                o.block = reinterpret_cast<Block*>(a);
    }
    if (!o.block || o.block->base != base) {  // the first time, or the game's array is another now
        uintptr_t from[TEMPLATES];
        for (int z = 0; z < TEMPLATES; ++z)
            if (!(from[z] = g_world.layer(TEMPLATE[z])))
                return false;
        Block* b = block_above(base);
        if (!b)
            return fail("no memory near the game's");
        b->magic = MAGIC;
        if (const auto why = write(*b, base, from); !why.empty()) {
            VirtualFree(b, 0, MEM_RELEASE);  // nobody has seen it
            return fail(why);
        }
        for (int i = 0; !g_side && i < VEIN_PARTS; ++i)  // (no veins for Jason)
            if (const auto why = write_veins(*b, base, i, g_world.layer(PARTS[i].veins), PARTS[i].mask ? g_world.layer(PARTS[i].mask) : 0, PARTS[i].pattern ? g_world.layer(PARTS[i].pattern) : 0); !why.empty())
                logf("skin: no veins (%s: %s)", PART_NAMES[i], why.c_str());
        o.block = b, blue_all(here().blue.load());
        char v[32];
        snprintf(v, sizeof v, "%llx", static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(b)));
        SetEnvironmentVariableA(kept, v);
    }
    int added = 0;
    for (int i = 0; i < ALL; ++i) {
        const uint32_t h = id_at(i, g_side);
        const uintptr_t there = g_world.layer(h);
        if (there == o.block->pre[i])
            continue;
        if (there)
            return fail("the game has a layer of the same number");
        uintptr_t head = 0;
        const uintptr_t bucket = buckets + size_t(h % nb) * 8, node = game_alloc(0x10);
        if (!node || !rd(bucket, head))
            return fail("the game's table cannot be added to");
        put(reinterpret_cast<uint8_t*>(node), h), put(reinterpret_cast<uint8_t*>(node) + 4, static_cast<uint32_t>((o.block->pre[i] - base) / PRE));
        put(reinterpret_cast<uint8_t*>(node) + 8, head);
        // at the front of its chain in one step: who reads meanwhile sees the old chain or the new one
        InterlockedExchangePointer(reinterpret_cast<void* volatile*>(bucket), reinterpret_cast<void*>(node));
        InterlockedIncrement(reinterpret_cast<volatile LONG*>(g_base + RVA_COUNT));
        if (g_world.layer(h) != o.block->pre[i])
            return fail("the game does not find our layers");
        ++added;
    }
    if (added)
        logf("skin colour: %d layers of ours entered in the game's table (3 for redness, 5 for darker / lighter, the rest for veins)", added);
    return added > 0;
}
}  // namespace tone
