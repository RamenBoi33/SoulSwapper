// Stretch marks, cellulite and tan lines on whatever body Lucia has: the game's own skin layers, each at a strength of 0 to
// 100 %, tans, flushes and freckles of the user's choice; and her skin colour, by whole-zone tints of ours (tone.hpp). The game puts such layers on by lists: every body piece brings the layers whose textures are to be loaded,
// and when a person's skin is put together the wanted layers and their strengths are sorted by body zone. We add to both
// lists, for Lucia and Jason only. The lists are ours (the game's are read, never written).
//
// Read in build 1.0.2.1 for this file: a layer whose texture is not loaded gets a stand-in texture and would colour the whole
// body, so each layer goes in only when its textures are there; and a zone has a few places per sort of layer, first come,
// first served, three for skin colour. A person's own colours can fill those: then their weakest flush gives way, never their
// tan, and if there is none ours stays out and the menu says so.
//
// The layers' numbers: fxceless/VICBBE and Modmee. Included inside soulswapper.cpp's namespace.
// SPDX-License-Identifier: GPL-3.0-or-later
namespace skin {
enum What { STRETCH, CELLULITE, TAN, TONE, WARM, FLUSH, SPOTS, COLD, HUE, VEINS, AREOLA, MARKS, ARM_VEINS, BELLY_VEINS, LEG_VEINS, BLUE_VEINS, COUNT };  // TONE, WARM and HUE: -100..100, darker and redder above 0. COLD: the whole-zone tint's other number. HUE: the pigment's second number
inline constexpr const char* NAMES[COUNT] = {"Stretch marks", "Cellulite", "Tan lines", "Lighter / darker skin", "Paler / redder skin", "Sunburn and flush", "Freckles and moles", "Cold / blue tint", "Pigment mix", "Chest veins", "Areolas", "Marks", "Arm veins", "Belly veins", "Leg veins", "Blue veins"};
constexpr bool two_way(int what) { return what == WARM || what == TONE; }
struct Detail {
    uint32_t id;  // 0: from the tan's set, or a layer of ours
    int zone;     // 0 head, 1 upper body, 2 lower body, 3 and 4 the game's other two
    What what;
};
// In the order they go in. The colour comes first and as a whole: a head and a body of two colours is worse than none.
// id 0: the user's choice, or a layer of ours.
constexpr Detail DETAILS[] = {{0, 0, TONE}, {0, 1, TONE}, {0, 2, TONE}, {0, 3, TONE}, {0, 4, TONE}, {0, 0, WARM}, {0, 1, WARM}, {0, 2, WARM}, {0, 0, TAN}, {0, 1, TAN}, {0, 2, TAN}, {0, 0, FLUSH}, {0, 1, FLUSH}, {0, 2, FLUSH},
                              {0, 1, AREOLA}, {0, 0, SPOTS}, {0, 1, SPOTS}, {0, 2, SPOTS}, {0, 0, MARKS}, {0, 1, MARKS}, {0, 2, MARKS}, {0xa4c3f474, 2, CELLULITE}, {0xad9c3ca0, 1, STRETCH}, {0x4aecc0c7, 2, STRETCH},
                              {0, 1, VEINS}, {0, 1, ARM_VEINS}, {0, 1, BELLY_VEINS}, {0, 2, LEG_VEINS}};
constexpr int N = static_cast<int>(std::size(DETAILS));
static_assert(N <= 32);  // a bit each
// A tan is a set of three layers, head, upper and lower body, that belong together: these are worn together by the game's own
// people (read from the running game, the most common first). One from another set gives edges at the neck and waist.
constexpr uint32_t TAN_SETS[][3] = {
    {0xfb868ab3, 0xfe4bcde8, 0xefbf598b}, {0xfb868ab3, 0x8fba6434, 0x0c729411}, {0xfb868ab3, 0x7d36bf2d, 0xfd2a7461}, {0x722e7801, 0xfbdc3c6a, 0xb45062ae},
    {0x2d696e78, 0x7d36bf2d, 0x1ac830bc}, {0xfb868ab3, 0x5b4607df, 0xfd2a7461}, {0x601353cb, 0x6a8019c0, 0x361e4085}, {0x2d696e78, 0x9ff79141, 0x3167b718},
    {0xfb868ab3, 0x844c4d58, 0x48c68b9c}, {0x722e7801, 0x48fed6ae, 0x0c729411}};
constexpr int TAN_SHAPES = static_cast<int>(std::size(TAN_SETS));

// Every layer of the game's that is a tan and nothing else: a person's own goes when the user wants one.
constexpr uint32_t TANS[] = {
    0x033adabf, 0x077b22ac, 0x0c036957, 0x0c729411, 0x19cf4744, 0x1ac830bc, 0x1ad889fa, 0x232e8b0e, 0x2d696e78, 0x3167b718,
    0x328129b3, 0x32df30d7, 0x361e4085, 0x43979ad4, 0x48c68b9c, 0x48fed6ae, 0x4c826d4d, 0x55f8a600, 0x5922ad74, 0x5b4607df,
    0x5e5b87d3, 0x601353cb, 0x6103bd36, 0x6a8019c0, 0x6bd122be, 0x70e4b0ae, 0x722e7801, 0x75550ca1, 0x7b74f0f8, 0x7d36bf2d,
    0x7f23d293, 0x844c4d58, 0x8672dbca, 0x8861b04b, 0x8fba6434, 0x9014eb45, 0x93fd41ad, 0x956679b1, 0x9ff79141, 0xa1803d0e,
    0xa29c3e75, 0xa3fec20b, 0xa56043fd, 0xa5c47afd, 0xaf5ad9e3, 0xb026d47e, 0xb08ddb41, 0xb0c432da, 0xb45062ae, 0xc5f850af,
    0xd51a8526, 0xdb4a87e6, 0xe78da06c, 0xe7de2406, 0xeb279b01, 0xefbf598b, 0xf9368623, 0xfb868ab3, 0xfbdc3c6a, 0xfd2a7461,
    0xfe4bcde8};

inline const Site S_TEXTURES{0x0278AA20, {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0xb8, 0x48, 0x17, 0x00, 0x00}};
inline const Site S_SORT{0x027BF6C0, {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x81, 0xec, 0x78, 0x07, 0x00, 0x00}};
inline const Site S_LAYER{0x00ECA500, {0x44, 0x8b, 0x05, 0x69, 0xbe, 0xb0, 0x09, 0x45, 0x85, 0xc0, 0x74, 0x29, 0x89, 0xc8, 0x31, 0xd2}};
inline const Site S_GROUP{0x0278C020, {0x44, 0x8b, 0x05, 0x61, 0xa3, 0x24, 0x08, 0x45, 0x85, 0xc0, 0x74, 0x29, 0x89, 0xc8, 0x31, 0xd2}};
inline const Site S_IN_LIST{0x000BCA50, {0x56, 0x57, 0x53, 0x48, 0x83, 0xec, 0x20, 0x85, 0xd2, 0x0f, 0x84, 0xa7, 0x00, 0x00, 0x00, 0x89}};

struct List {  // the game's: room, count, data
    uint32_t cap = 0, count = 0;
    uint32_t* data = nullptr;
};
struct Slice {  // ... and its other sort
    const uint32_t* data = nullptr;
    uint32_t count = 0, pad = 0;
};

// ---- What the game knows, behind three pointers so that the tests can stand in for it
using Find = uintptr_t (*)(uint32_t);
using Texture = bool (*)(uint64_t name, uintptr_t list);
struct World {
    Find layer = nullptr, group = nullptr;
    Texture loaded = nullptr;
} g_world;

// What the user chose of the game's own, by sort (PICK_TAN...) and zone: a layer's number, 0 none.
enum { PICK_TAN, PICK_FLUSH, PICK_SPOTS, PICK_AREOLA, PICK_MARK, PICKS };  // (saved by number: new ones go last)
constexpr bool of_marks(int pick) { return pick >= PICK_SPOTS; }  // they come with a woman's freckles, the others with her tan
constexpr What PICK_WHAT[PICKS] = {TAN, FLUSH, SPOTS, AREOLA, MARKS};
constexpr const char* PICK_NAMES[PICKS] = {"Tan line", "Sunburn", "Freckles", "Areolas", "Marks"};
constexpr const char* ZONE_NAMES[3] = {"face", "top", "legs and hips"};
constexpr int OWN = 16;
struct Hers {  // a list as the game made it, before ours: for the log (id, strength, bit 31: a texture of it is not loaded)
    uint32_t n = 0, ids[48], pct[48];
    bool paired = false;
};
// All of it once for Lucia and once for Jason. The game's threads are told whose skin it is and go to that one; the menu and the tick
// have the names below, which are those of the one the mod is about at the moment (g_side).
struct Set {
    std::atomic<int> amount[COUNT]{};           // 0..100, the colour's two -100..100
    std::atomic<int> body_variant{0};           // 0 as she is, 1 classic, 2 toned, 3 heavy: body skin normal variant, same tone
    std::atomic<int> tan{0};                    // which of TAN_SETS was last asked for
    std::atomic<int> leg_kind{0}, chest_kind{0};  // which of the drawings of the legs' veins, and of the chest's
    std::atomic<uint32_t> pick[PICKS][3]{};
    // ... and how much of the bar's strength each zone has, in hundredths: a woman's face may have her freckles at 30 and
    // her body at 100. The user's own choice of a layer has the whole bar.
    std::atomic<int> share[PICKS][3] = {{100, 100, 100}, {100, 100, 100}, {100, 100, 100}, {100, 100, 100}, {100, 100, 100}};
    std::atomic<uint64_t> body{0};              // the upper and lower body piece now
    std::atomic<uint32_t> head{0};              // ... and the head
    std::atomic<uint64_t> models[2]{};
    std::atomic<uint32_t> on{0}, missing{0}, crowded{0}, unknown{0};  // a bit per DETAILS entry, as last put together
    std::atomic<uint32_t> built{0}, gave{0}, theirs{0};
    // The complexion of the person she looks like: flushes and tans of theirs the game has put on them, but not on Lucia with
    // their pieces. id << 32 | zone << 8 | strength; 0 ends it.
    std::atomic<uint64_t> own[OWN]{};
    Hers hers;
    std::atomic<uint32_t> hers_seen{0};
    std::string note, said_hers;                // the tick's: for the menu, and what the log has already
    std::array<uint32_t, 31> said{0xffffffffu};
    double settle = 0;                          // a change waits till the slider rests
    bool dirty = false, used = false;           // used: something of it was on since the start
    uint32_t told = 0, told_hers = 0;
} g_set[2];
inline int side_of_set(const Set& s) { return static_cast<int>(&s - g_set); }
template <class T>
struct Plain {
    using type = T;
};
template <class T>
struct Plain<std::atomic<T>> {
    using type = T;
};
template <class T, int N>
struct Plain<T[N]> {
    using type = const void*;  // (a list is no number)
};
template <auto M>
struct Of {
    using Value = typename Plain<std::remove_reference_t<decltype(g_set[0].*M)>>::type;
    auto& operator*() const { return g_set[g_side].*M; }
    auto& operator[](int i) const { return (**this)[i]; }
    auto* begin() const { return std::begin(**this); }
    auto* end() const { return std::end(**this); }
    auto load() const { return (**this).load(); }
    template <class T>
    void store(T v) const { (**this).store(v); }
    template <class T>
    auto exchange(T v) const { return (**this).exchange(v); }
    template <class T>
    const Of& operator=(const T& v) const { return **this = v, *this; }
    operator Value() const { return **this; }
};
inline constexpr Of<&Set::amount> g_amount;
inline constexpr Of<&Set::body_variant> g_body_variant;
inline constexpr Of<&Set::tan> g_tan;
inline constexpr Of<&Set::leg_kind> g_leg_kind;
inline constexpr Of<&Set::chest_kind> g_chest_kind;
inline constexpr Of<&Set::pick> g_pick;
inline constexpr Of<&Set::share> g_share;
inline constexpr Of<&Set::own> g_own;
inline constexpr Of<&Set::on> g_on;
inline constexpr Of<&Set::missing> g_missing;
inline constexpr Of<&Set::crowded> g_crowded;
inline constexpr Of<&Set::theirs> g_theirs;
inline constexpr Of<&Set::dirty> g_dirty;
struct Choice {
    const uint32_t* ids;
    int n;
};
constexpr Choice choices(int pick, int zone)
{
    using namespace skin_tables;
    constexpr Choice ALL[PICKS][3] = {{{TAN_0, static_cast<int>(std::size(TAN_0))}, {TAN_1, static_cast<int>(std::size(TAN_1))}, {TAN_2, static_cast<int>(std::size(TAN_2))}},
                                      {{FLUSH_0, static_cast<int>(std::size(FLUSH_0))}, {FLUSH_1, static_cast<int>(std::size(FLUSH_1))}, {FLUSH_2, static_cast<int>(std::size(FLUSH_2))}},
                                      {{SPOT_0, static_cast<int>(std::size(SPOT_0))}, {SPOT_1, static_cast<int>(std::size(SPOT_1))}, {SPOT_2, static_cast<int>(std::size(SPOT_2))}},
                                      {{nullptr, 0}, {AREOLA_1, static_cast<int>(std::size(AREOLA_1))}, {nullptr, 0}},
                                      {{MARK_0, static_cast<int>(std::size(MARK_0))}, {MARK_1, static_cast<int>(std::size(MARK_1))}, {nullptr, 0}}};
    return ALL[pick][zone];
}
// Which of the pickers' lists a layer is in (PICK_TAN...) and for which zone; -1: none, the pickers cannot show it.
// The game's all-over blotch pattern. Some spawns of a person get it by chance; it is not hers to keep.
constexpr bool blotch(uint32_t id)
{
    for (const uint32_t b : skin_tables::BLOTCH)
        if (b == id)
            return true;
    return false;
}
// The game has each look of the areolas at four heights, and its nipple pieces fit one of them: that one, for a copy.
constexpr uint32_t in_place(uint32_t id)
{
    for (const auto& m : skin_tables::AREOLA_MOVED)
        if (m.layer == id)
            return m.at;
    return id;
}
constexpr int listed(uint32_t id, int* zone = nullptr)
{
    id = in_place(id);
    for (int k = 0; k < PICKS; ++k)
        for (int z = 0; z < 3; ++z) {
            const Choice c = choices(k, z);
            for (int i = 0; i < c.n; ++i)
                if (c.ids[i] == id) {
                    if (zone)
                        *zone = z;
                    return k;
                }
        }
    return -1;
}
static_assert(blotch(0xa7700795) && blotch(0x7c2a96a1) && listed(0xa7700795) < 0 && listed(0x7c2a96a1) < 0 && listed(0xa29a54c8) >= 0 && !blotch(0xa29a54c8));
// Where a choice stands in its list: 1.., 0 for none or for a number that is not the game's.
int choice_at(int pick, int zone, uint32_t id)
{
    id = in_place(id);
    const Choice c = choices(pick, zone);
    const auto* at = id ? std::find(c.ids, c.ids + c.n, id) : c.ids + c.n;
    return at == c.ids + c.n ? 0 : static_cast<int>(at - c.ids) + 1;
}
// What a mark looks like; "" for a layer that is none.
constexpr const char* mark_name(uint32_t id)
{
    for (const auto& m : skin_tables::MARK_KIND)
        if (m.layer == id)
            return skin_tables::MARK_KINDS[m.kind];
    return "";
}
#include "tone.hpp"
// which of the parts whose veins are layers of ours, -1: none of them
int vein_part(int what, const Set& s = g_set[g_side]) { return what == VEINS ? (s.chest_kind.load(std::memory_order_relaxed) ? tone::CHEST_MORE - 1 + s.chest_kind.load(std::memory_order_relaxed) : 0) : what == ARM_VEINS ? 1 : what == BELLY_VEINS ? 2 : what == LEG_VEINS ? 3 + s.leg_kind.load(std::memory_order_relaxed) : -1; }
uint32_t id_of(const Detail& d, const Set& s = g_set[g_side])
{
    for (int k = 0; k < PICKS; ++k)
        if (d.what == PICK_WHAT[k])
            return s.pick[k][d.zone].load(std::memory_order_relaxed);
    return d.what == TONE ? tone::dark_id(d.zone, side_of_set(s)) : d.what == WARM ? tone::red_id(d.zone, side_of_set(s)) : vein_part(d.what, s) >= 0 ? tone::vein_id(vein_part(d.what, s)) : d.id;
}
int strength_of(const Detail& d, const Set& s = g_set[g_side])
{
    if (d.what == WARM)  // ours: the amounts are in the layer itself, and the whole-zone tint holds two
        return s.amount[WARM].load(std::memory_order_relaxed) || s.amount[COLD].load(std::memory_order_relaxed) ? 100 : 0;
    if (d.what == TONE)
        return s.amount[TONE].load(std::memory_order_relaxed) || s.amount[HUE].load(std::memory_order_relaxed) ? 100 : 0;
    if (d.what == COLD || d.what == HUE)
        return 0;
    if (!id_of(d, s))
        return 0;
    const int v = std::min(std::abs(s.amount[d.what].load(std::memory_order_relaxed)), 100);
    for (int k = 0; k < PICKS; ++k)
        if (d.what == PICK_WHAT[k] && d.zone >= 0 && d.zone < 3)
            return std::max(1, v * s.share[k][d.zone].load(std::memory_order_relaxed) / 100) * (v > 0);
    return v;
}
std::atomic<uint32_t> g_asked{0}, g_faults{0}, g_full{0};
struct Complexion {
    uint32_t id = 0;
    int zone = 0, pct = 0;
    int only = 0;  // 1: only if it tints (a tan, a flush), 2: only if it spots (freckles): they can be two women's
};
Complexion own_at(int i, const Set& s = g_set[g_side])
{
    const uint64_t v = s.own[i].load(std::memory_order_relaxed);
    return {static_cast<uint32_t>(v >> 32), static_cast<int>(v >> 8 & 0xff), static_cast<int>(v & 0xff), static_cast<int>(v >> 16 & 3)};
}

constexpr int GROUPS = 10;
constexpr int ROOM[GROUPS] = {1, 3, 4, 4, 3, 4, 4, 1, 4, 1};
constexpr int COLOUR = 4;  // the group that tints the skin
constexpr int SPOT = 5;    // ... and the one that spots it: freckles, moles, sunburn
constexpr int group_of(int slot) { return slot == 0 ? 0 : slot < 4 ? 1 : slot < 8 ? 2 : slot < 12 ? 3 : slot < 15 ? 4 : slot < 19 ? 5 : slot < 23 ? 6 : slot == 23 ? 7 : slot < 28 ? 8 : 9; }
struct Layer {
    int zone = -1;
    int uses[GROUPS] = {};
    bool pigment = false;  // a tan; otherwise a flush
    float weight = 0;      // how far it moves the skin at full strength
    bool only_colour = true;
    bool only_skin = true;  // tints and spots, nothing that can be a drawing
    bool loaded = true;    // every texture it names is in the list
};
struct Tex {
    uint64_t name;
    uint8_t on;
};
bool texture_ok(uintptr_t at, uintptr_t list, bool& there)  // false: not readable
{
    Tex t{};
    there = true;
    if (!rd(at, t.name) || !rd(at + 8, t.on))
        return false;
    if (t.on && t.name)
        there = list && g_world.loaded(t.name, list);
    return true;
}
bool read_layer(uint32_t id, uintptr_t list, Layer& l)
{
    l = {};
    const uintptr_t pre = id && g_world.layer ? g_world.layer(id) : 0;  // (before the game is found there is nothing to ask)
    int8_t slot[29];
    uintptr_t refs = 0;
    uint8_t zone = 0xff;
    if (!pre || !rd(pre + 0x50, zone) || zone > 4 || !safe_read(pre + 0x18, slot, sizeof slot) || !rd(pre + 0x40, refs))
        return false;
    l.zone = zone;
    for (int s = 0; s < 29; ++s) {
        if (slot[s] < 0)
            continue;
        const uintptr_t ref = refs + size_t(slot[s]) * 0x80;
        uint8_t on = 0;
        uintptr_t lay = 0, mat = 0;
        if (refs < 0x10000 || !rd(ref + 0x75, on) || !rd(ref + 0x60, lay))
            return false;
        if (on != 1 || !lay)
            continue;
        if (!rd(lay + 0x40, mat))
            return false;
        if (!mat)
            continue;
        const int g = group_of(s);
        ++l.uses[g];
        if (g != COLOUR && g != SPOT && g != 0)
            l.only_skin = false;
        if (g != COLOUR)
            l.only_colour = false;
        else {
            float opacity = 1, d[3] = {};
            if (!rd(ref + 0x6C, opacity) || !safe_read(mat + 0x80, d, sizeof d) || !std::isfinite(opacity + d[0] + d[1] + d[2]))
                return false;
            const float k = std::clamp(opacity, 0.f, 1.f);
            l.weight = std::max(l.weight, k * std::sqrt(4 * d[0] * d[0] + d[1] * d[1] + d[2] * d[2]));
            l.pigment |= d[0] != 0 || d[1] != 0;
        }
        if (!list)
            continue;
        uint8_t own = 0;  // the entry's own mask goes before the layer's
        uint64_t name = 0;
        bool there = true;
        if (!rd(ref + 0x20, own) || !rd(ref + 0x18, name) || !texture_ok(own && name ? ref + 0x18 : lay, list, there))
            return false;
        l.loaded &= there;
        for (int t = 0; t < 3; ++t) {
            if (!texture_ok(mat + 0x10 * t, list, there))
                return false;
            l.loaded &= there;
        }
    }
    return true;
}
// The lists of one skin, with ours in them. Returns false when nothing is to be added.
struct Lists {
    uint32_t ids[260], pct[260];
    uint32_t n = 0;
};
SRWLOCK g_hers_mx = SRWLOCK_INIT;
bool put_in(const List* groups, const List* layers, const List* pcts, uintptr_t textures, Lists& out, Set& s = g_set[g_side])
{
    int want[N] = {}, any = 0;
    uint32_t id[N] = {};
    for (int i = 0; i < N; ++i)
        any += want[i] = strength_of(DETAILS[i], s), id[i] = id_of(DETAILS[i], s);
    out.n = layers && layers->data ? layers->count : 0;
    if (out.n > 240)
        return false;
    if (out.n && !safe_read(reinterpret_cast<uintptr_t>(layers->data), out.ids, out.n * 4))
        return false;
    // the game takes the strengths only when there are as many as layers; otherwise each is at 100 %
    const bool paired = pcts && pcts->data && pcts->count == out.n;
    if (paired && out.n && !safe_read(reinterpret_cast<uintptr_t>(pcts->data), out.pct, out.n * 4))
        return false;
    if (!paired)
        std::fill_n(out.pct, out.n, 100u);
    if (TryAcquireSRWLockExclusive(&g_hers_mx)) {
        Hers& h = s.hers;
        h.n = std::min(out.n, 48u), h.paired = paired;
        for (uint32_t i = 0; i < h.n; ++i) {
            Layer x;
            h.ids[i] = out.ids[i], h.pct[i] = std::min(out.pct[i], 1000u) | (textures && read_layer(out.ids[i], textures, x) && !x.loaded ? 0x80000000u : 0u);
        }
        ReleaseSRWLockExclusive(&g_hers_mx);
        s.hers_seen.fetch_add(1);
    }
    const bool shifted = &s == g_set && std::any_of(out.ids, out.ids + out.n, [](uint32_t h) { return in_place(h) != h; });
    if (!any && !shifted && !s.own[0].load(std::memory_order_relaxed) && !s.pick[PICK_AREOLA][1].load(std::memory_order_relaxed))
        return false;
    uint32_t theirs = 0;
    for (int i = 0; i < OWN; ++i) {
        const auto c = own_at(i, s);
        if (!c.id)
            break;
        Layer x;
        if (std::find(out.ids, out.ids + out.n, c.id) != out.ids + out.n || !textures || !read_layer(c.id, textures, x) || !x.loaded || !x.only_skin || x.zone != c.zone)
            continue;
        if (const bool tint = x.uses[COLOUR] > 0 || x.uses[0] > 0; c.only && c.only != (tint ? 1 : 2))
            continue;  // her tan was brought over, not her freckles, or the other way round
        out.ids[out.n] = c.id, out.pct[out.n++] = static_cast<uint32_t>(c.pct), ++theirs;
    }
    const auto drop = [&](uint32_t at) {
        for (uint32_t k = at; k + 1 < out.n; ++k)
            out.ids[k] = out.ids[k + 1], out.pct[k] = out.pct[k + 1];
        --out.n;
    };
    if (std::any_of(DETAILS, DETAILS + N, [&](const Detail& d) { return d.what == TAN && want[&d - DETAILS]; }))  // one tan at a time: the user's
        for (uint32_t i = 0; i < out.n;)
            std::binary_search(std::begin(TANS), std::end(TANS), out.ids[i]) ? drop(i) : void(++i);
    // one drawing of the areolas at a time, the picker's: some women have one from a piece of theirs and one from the game,
    // and two of them do not lie on each other
    const uint32_t before = out.n;
    for (uint32_t i = 0; shifted && i < out.n;) {  // a copy that misses the nipples (Cleo's own piece has one): the one that fits
        const uint32_t at = in_place(out.ids[i]);
        const bool twice = at != out.ids[i] && std::find(out.ids, out.ids + out.n, at) != out.ids + out.n;
        twice ? drop(i) : void(out.ids[i++] = at);
    }
    if (const uint32_t mine = s.pick[PICK_AREOLA][1].load(std::memory_order_relaxed))
        for (uint32_t i = 0; i < out.n;)
            choice_at(PICK_AREOLA, 1, out.ids[i]) && (out.ids[i] != mine || !s.amount[AREOLA].load(std::memory_order_relaxed)) ? drop(i) : void(++i);
    const bool fewer = shifted || out.n != before;
    struct Seen {
        int zone = -1, places = 0;
        bool may_go = false;
        float weight = 0;
    };
    Seen seen[260];
    int used[5][GROUPS] = {};
    const auto count = [&](const Layer& l) {
        for (int g = 0; g < GROUPS; ++g)
            used[l.zone][g] += l.uses[g];
    };
    Layer l;
    if (groups && groups->data)
        for (uint32_t i = 0; i < std::min(groups->count, 256u); ++i) {
            uint32_t h = 0;
            uint16_t n = 0;
            uintptr_t data = 0;
            const uintptr_t g = rd(reinterpret_cast<uintptr_t>(groups->data + i), h) && h ? g_world.group(h) : 0;
            if (!g || !rd(g + 0x10, n) || !rd(g + 8, data))
                continue;
            for (uint32_t k = 0; k < std::min<uint32_t>(n, 64); ++k)
                if (rd(data + 8 * size_t(k), h) && read_layer(h, 0, l))
                    count(l);
        }
    for (uint32_t i = 0; i < out.n; ++i)
        if (read_layer(out.ids[i], 0, l)) {
            count(l);
            seen[i] = {l.zone, l.uses[COLOUR], l.uses[COLOUR] > 0 && l.only_colour && !l.pigment, l.weight * std::min(out.pct[i], 100u)};
        }
    uint32_t on = 0, gave = 0, missing = 0, crowded = 0, unknown = 0, front = 0, added[N] = {}, strength[N] = {};
    const auto may_go = [&](int zone) {  // her weakest flush there, or -1
        int weakest = -1;
        for (uint32_t k = 0; k < out.n; ++k)
            if (seen[k].zone == zone && seen[k].may_go && (weakest < 0 || seen[k].weight < seen[weakest].weight))
                weakest = static_cast<int>(k);
        return weakest;
    };
    int spots[5] = {};  // the places for spots ours take: the ones that come first have them
    // One sort of detail after the other. The colour and the tan go in whole or not at all.
    for (int i = 0, end; i < N; i = end) {
        const What what = DETAILS[i].what;
        for (end = i; end < N && DETAILS[end].what == what; ++end) {}
        if (std::none_of(want + i, want + end, [](int w) { return w != 0; }))
            continue;
        const bool whole = what == TAN || what == TONE || what == WARM;
        Layer l[5];
        uint32_t no = 0;  // the ones that stay out, a bit each
        for (int k = i; k < end; ++k) {
            const Detail& d = DETAILS[k];
            Layer& x = l[k - i];
            uint32_t* why = nullptr;
            if (!want[k])
                continue;
            if (!read_layer(id[k], textures, x) || x.zone != d.zone)
                why = &unknown;
            else if (!textures || !x.loaded)
                why = &missing;
            else if (x.uses[COLOUR]) {
                int room = ROOM[COLOUR] - used[d.zone][COLOUR];
                for (uint32_t q = 0; q < out.n; ++q)
                    room += seen[q].zone == d.zone && seen[q].may_go;
                if (room < x.uses[COLOUR])
                    why = &crowded;
            }
            else if (spots[d.zone] + x.uses[SPOT] > ROOM[SPOT])
                why = &crowded;
            if (why)
                *why |= 1u << k, no |= 1u << k;
        }
        if (whole && no)
            continue;
        for (int k = i; k < end; ++k) {
            if ((no >> k & 1) || !want[k])
                continue;
            const Detail& d = DETAILS[k];
            on |= 1u << k, spots[d.zone] += l[k - i].uses[SPOT];
            if (auto* at = std::find(out.ids, out.ids + out.n, id[k]); at != out.ids + out.n) {  // the person has it: at the user's strength
                out.pct[at - out.ids] = static_cast<uint32_t>(want[k]), seen[at - out.ids].may_go = false;
                continue;
            }
            for (int w; used[d.zone][COLOUR] + l[k - i].uses[COLOUR] > ROOM[COLOUR] && l[k - i].uses[COLOUR] && (w = may_go(d.zone)) >= 0;) {
                used[d.zone][COLOUR] -= seen[w].places, ++gave;
                drop(static_cast<uint32_t>(w));
                for (uint32_t q = static_cast<uint32_t>(w); q < out.n; ++q)
                    seen[q] = seen[q + 1];
            }
            count(l[k - i]);
            added[front] = id[k], strength[front++] = static_cast<uint32_t>(want[k]);
        }
    }
    if (front) {  // ahead of the person's own: first come, first served
        memmove(out.ids + front, out.ids, out.n * 4), memmove(out.pct + front, out.pct, out.n * 4);
        memcpy(out.ids, added, front * 4), memcpy(out.pct, strength, front * 4);
        out.n += front;
    }
    s.on.store(on), s.missing.store(missing), s.crowded.store(crowded), s.unknown.store(unknown), s.gave.store(gave), s.theirs.store(theirs);
    s.built.fetch_add(1);
    return on != 0 || theirs != 0 || fewer;
}

// ---- The two hooks. Their lists live outside this DLL and are used again after 64 more: the game copies them at once.
struct Shelf {
    struct A {
        Slice s;
        uint32_t ids[160];
    } asked[64];
    struct B {
        List ids, pct;
        Lists l;
    } sorted[64];
};
Shelf* g_shelf = nullptr;
std::atomic<uint32_t> g_shelf_a{0}, g_shelf_b{0};
Hook *g_textures = nullptr, *g_sort = nullptr;

// What the game puts on everybody's skin, kept for the last people it did: a person of the bucket gets theirs from here.
struct Record {
    uint64_t model = 0;
    uint32_t n = 0, ids[96], pct[96];
};
constexpr uint32_t RECORDS = 384;
Record g_records[RECORDS];
uint32_t g_record = 0;
SRWLOCK g_records_mx = SRWLOCK_INIT;
void remember(uint64_t model, const List& groups, const List& gpct, const List& layers, const List& pcts)
{
    Record r;
    r.model = model;
    const auto add = [&](uint32_t id, uint32_t pct) {
        if (id && r.n < 96 && std::find(r.ids, r.ids + r.n, id) == r.ids + r.n)
            r.ids[r.n] = id, r.pct[r.n++] = std::min(pct, 100u);
    };
    uint32_t h = 0;
    if (layers.data)
        for (uint32_t i = 0; i < std::min(layers.count, 96u); ++i) {
            uint32_t p = 100;
            if (pcts.data && pcts.count == layers.count)
                rd(reinterpret_cast<uintptr_t>(pcts.data + i), p);
            if (rd(reinterpret_cast<uintptr_t>(layers.data + i), h))
                add(h, p);
        }
    if (groups.data)
        for (uint32_t i = 0; i < std::min(groups.count, 64u); ++i) {
            uint32_t p = 100;
            uint16_t n = 0;
            uintptr_t data = 0;
            if (gpct.data && gpct.count == groups.count)
                rd(reinterpret_cast<uintptr_t>(gpct.data + i), p);
            const uintptr_t g = rd(reinterpret_cast<uintptr_t>(groups.data + i), h) && h ? g_world.group(h) : 0;
            if (g && rd(g + 0x10, n) && rd(g + 8, data))
                for (uint32_t k = 0; k < std::min<uint32_t>(n, 64); ++k)
                    if (rd(data + 8 * size_t(k), h))
                        add(h, p);
        }
    if (!r.n || !TryAcquireSRWLockExclusive(&g_records_mx))  // the game never waits for this
        return;
    Record* to = std::find_if(g_records, g_records + RECORDS, [&](const Record& x) { return x.model == model; });
    if (to == g_records + RECORDS)
        to = &g_records[g_record++ % RECORDS];
    *to = r;
    ReleaseSRWLockExclusive(&g_records_mx);
}

// r8: the layers of the piece in edx; 6th argument: the list their textures go to
void ask_inner(HookRegs* r)
{
    const uint32_t piece = static_cast<uint32_t>(r->rdx);
    // a bit per zone. The head's tan is asked for with the upper body as well: that one is sure to be asked for.
    const auto zones_of = [&](const Set& s) {
        const uint64_t body = s.body.load(std::memory_order_relaxed);
        return !piece ? 0u : piece == static_cast<uint32_t>(body >> 32) ? 1u | 2u : piece == static_cast<uint32_t>(body) ? 4u : piece == s.head.load(std::memory_order_relaxed) ? 1u : 0u;
    };
    unsigned zones = zones_of(g_set[0]);  // whose piece it is: no man's is a woman's
    const Set& set = zones ? g_set[0] : g_set[1];
    if (!zones)
        zones = zones_of(set);
    if (!zones || !g_shelf)
        return;
    Slice in;
    uintptr_t to = 0;
    List names;
    if (r->r8 && !rd(r->r8, in))
        return;
    if (in.count > 150 || (in.count && !in.data) || !rd(reinterpret_cast<uintptr_t>(r) + sizeof(HookRegs) + 0x30, to) || !rd(to, names))
        return;
    if (names.count > names.cap || names.cap - names.count < 32) {  // ours must never push the game's own out
        g_full.fetch_add(1);
        return;
    }
    auto& out = g_shelf->asked[g_shelf_a.fetch_add(1) % 64];
    if (in.count && !safe_read(reinterpret_cast<uintptr_t>(in.data), out.ids, in.count * 4))
        return;
    uint32_t n = in.count;
    for (const auto& d : DETAILS)
        if (const uint32_t id = id_of(d, set); d.what != TONE && d.what != WARM && (vein_part(d.what, set) < 0 || g_world.layer(id)) && n < 150 && (zones >> d.zone & 1) && strength_of(d, set) > 0 && std::find(out.ids, out.ids + n, id) == out.ids + n)
            out.ids[n++] = id;
    for (int i = 0; i < OWN && n < 160; ++i) {
        const auto c = own_at(i, set);
        if (!c.id)
            break;
        if (c.zone < 3 && (zones >> c.zone & 1) && std::find(out.ids, out.ids + n, c.id) == out.ids + n)
            out.ids[n++] = c.id;
    }
    if (n == in.count)
        return;
    out.s = {out.ids, n, 0};
    r->r8 = reinterpret_cast<uint64_t>(&out.s);
    g_asked.fetch_add(1);
}
// rcx, rdx: groups and their strengths; r8, r9: layers and theirs; 5th argument: the textures loaded; 6th: whose skin
void sort_inner(HookRegs* r)
{
    uint64_t model = 0;
    uintptr_t textures = 0;
    const uintptr_t args = reinterpret_cast<uintptr_t>(r) + sizeof(HookRegs);
    if (!g_shelf || !rd(args + 0x30, model) || !model)
        return;
    List groups, gpct, layers, pcts;
    Set* set = nullptr;
    for (auto& x : g_set)
        for (const auto& m : x.models)
            if (m.load(std::memory_order_relaxed) == model)
                set = &x;
    if (!set) {
        if ((!r->rcx || rd(r->rcx, groups)) && (!r->rdx || rd(r->rdx, gpct)) && (!r->r8 || rd(r->r8, layers)) && (!r->r9 || rd(r->r9, pcts)))
            remember(model, groups, gpct, layers, pcts);
        return;
    }
    if (!rd(args + 0x28, textures) || (r->rcx && !rd(r->rcx, groups)) || (r->r8 && !rd(r->r8, layers)) || (r->r9 && !rd(r->r9, pcts)))
        return;
    auto& out = g_shelf->sorted[g_shelf_b.fetch_add(1) % 64];
    if (!put_in(&groups, &layers, &pcts, textures, out.l, *set))
        return;
    out.ids = {260, out.l.n, out.l.ids}, out.pct = {260, out.l.n, out.l.pct};
    r->r8 = reinterpret_cast<uint64_t>(&out.ids), r->r9 = reinterpret_cast<uint64_t>(&out.pct);
}
void ask_cb(HookRegs* r)
{
    __try {
        ask_inner(r);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_faults.fetch_add(1);
    }
}
void sort_cb(HookRegs* r)
{
    __try {
        sort_inner(r);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_faults.fetch_add(1);
    }
}
uintptr_t game_layer(uint32_t h) { return reinterpret_cast<Find>(g_base + S_LAYER.rva)(h); }
uintptr_t game_group(uint32_t h) { return reinterpret_cast<Find>(g_base + S_GROUP.rva)(h); }
bool game_loaded(uint64_t name, uintptr_t list)
{
    uint32_t n = 0;
    uintptr_t data = 0;
    return rd(list + 4, n) && rd(list + 8, data) && data && n <= 4096 && reinterpret_cast<uintptr_t (*)(uint64_t, uint32_t, uintptr_t)>(g_base + S_IN_LIST.rva)(name, n, data) != 0;
}

// ---- On the tick
enum class State { Off, On, Failed } g_state = State::Off;
std::string g_failed;  // for the menu
bool any()
{
    return g_body_variant.load() != 0 || std::any_of(std::begin(g_amount), std::end(g_amount), [](const auto& a) { return a.load() != 0; });
}
const char* body_name(int n) { return body_variants::NAMES[std::clamp(n, 0, 3)]; }
const std::string& note() { return g_set[g_side].note; }  // for the menu
void changed(double after = 0.6)
{
    auto& s = g_set[g_side];
    s.dirty = true, s.settle = g_now + after, s.note.clear();
}
void set(int what, int v)
{
    v = std::clamp(v, two_way(what) ? -100 : 0, 100);
    if (g_amount[what].exchange(v) != v)
        changed();
}
void body_variant(int n)
{
    n = std::clamp(n, 0, 3);
    if (g_body_variant.exchange(n) != n)
        changed();
}
// A layer of the game's for one zone; 0: none. One that is not in the lists is refused.
bool pick(int k, int zone, uint32_t id)
{
    if (k < 0 || k >= PICKS || zone < 0 || zone > 2 || (id && !choice_at(k, zone, id)))
        return false;
    if (id = in_place(id); g_pick[k][zone].exchange(id) != id)
        changed();
    return true;
}
constexpr const char* LEG_KINDS[tone::LEG_KINDS] = {"Thin", "Bold", "Web", "Branching", "Spider"};
constexpr const char* CHEST_KINDS[tone::CHEST_KINDS] = {"Drawn", "Fine"};
void kind_to(std::atomic<int>& at, int n, int of)  // round and round
{
    n = (n % of + of) % of;
    if (at.exchange(n) != n)
        changed();
}
void leg_kind(int n) { kind_to(*g_leg_kind, n, tone::LEG_KINDS); }
void chest_kind(int n) { kind_to(*g_chest_kind, n, tone::CHEST_KINDS); }
void share(int k, int zone, int pct)  // that zone's part of the bar's strength
{
    if (k < 0 || k >= PICKS || zone < 0 || zone > 2)
        return;
    pct = std::clamp(pct, 1, 100);
    if (g_share[k][zone].exchange(pct) != pct)
        changed();
}
void pick_step(int k, int zone, int dir)  // round and round, none included; the user's choice has the whole bar
{
    const Choice c = choices(k, zone);
    const int at = ((choice_at(k, zone, g_pick[k][zone].load()) + dir) % (c.n + 1) + c.n + 1) % (c.n + 1);
    pick(k, zone, at ? c.ids[at - 1] : 0);
    share(k, zone, 100);
}
int tan_set()  // which of TAN_SETS she has on, -1: a mix of the user's own or none
{
    for (int i = 0; i < TAN_SHAPES; ++i)
        if (g_pick[PICK_TAN][0].load() == TAN_SETS[i][0] && g_pick[PICK_TAN][1].load() == TAN_SETS[i][1] && g_pick[PICK_TAN][2].load() == TAN_SETS[i][2])
            return i;
    return -1;
}
void tan_shape(int n)  // a set that belongs together; round and round
{
    n = (n % TAN_SHAPES + TAN_SHAPES) % TAN_SHAPES;
    g_tan.store(n);
    for (int z = 0; z < 3; ++z)
        pick(PICK_TAN, z, TAN_SETS[n][z]), share(PICK_TAN, z, 100);
}
void body(uint32_t head, uint32_t upper, uint32_t lower) { g_set[g_side].head.store(head), g_set[g_side].body.store(uint64_t(upper) << 32 | lower); }
// The complexion of a model as the game last put it together: flushes and tans only, never a mark, a drawing or a texture.
// False: not seen since the game was started.
bool complexion_of(uint64_t model, std::vector<Complexion>& out, std::string* all = nullptr)
{
    static Record r;  // (the tick only)
    AcquireSRWLockShared(&g_records_mx);
    const Record* at = std::find_if(g_records, g_records + RECORDS, [&](const Record& x) { return x.model == model; });
    const bool there = at != g_records + RECORDS;
    if (there)
        r = *at;
    ReleaseSRWLockShared(&g_records_mx);
    if (!there)
        return false;
    for (uint32_t i = 0; i < r.n; ++i) {
        Layer l;
        const bool ok = !blotch(r.ids[i]) && read_layer(r.ids[i], 0, l) && l.uses[COLOUR] + l.uses[SPOT] + l.uses[0] > 0 && l.only_skin;
        if (all) {
            char b[32];
            snprintf(b, sizeof b, " %08x:%u%s", r.ids[i], r.pct[i], ok ? "*" : ""), *all += b;
        }
        if (ok && r.pct[i] && out.size() < OWN)
            out.push_back({r.ids[i], l.zone, static_cast<int>(r.pct[i])});
    }
    return true;
}
void wear(const std::vector<Complexion>& v)  // the person's own, from here on
{
    bool other = false;
    for (int i = 0; i < OWN; ++i) {
        const uint64_t x = i < static_cast<int>(v.size()) ? uint64_t(v[i].id) << 32 | uint64_t(v[i].only & 3) << 16 | uint64_t(v[i].zone & 0xff) << 8 | uint64_t(v[i].pct & 0xff) : 0;
        other |= g_own[i].exchange(x) != x;
    }
    if (other)
        g_set[g_side].dirty = true, g_set[g_side].settle = g_now + 0.3;
}
void start()
{
    for (const Site* s : {&S_LAYER, &S_GROUP, &S_IN_LIST})
        if (!site_ok(*s)) {
            g_state = State::Failed, g_failed = "Not possible with this version of the game.";
            logf("skin: the game's code at %08x is not 1.0.2.1's", s->rva);
            return;
        }
    g_world = {&game_layer, &game_group, &game_loaded};
    for (int i = 0; i < 2; ++i) {
        uint64_t hers = 0, his = 0;
        if (g_lucia[i])
            rd(g_lucia[i] + 0x60, hers);
        if (g_jason[i])
            rd(g_jason[i] + 0x60, his);
        g_set[0].models[i].store(hers), g_set[1].models[i].store(his);
    }
    if (!g_shelf)  // never given back: a game thread may still read it after this DLL is gone
        g_shelf = static_cast<Shelf*>(VirtualAlloc(nullptr, sizeof(Shelf), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    std::string why = g_shelf ? hook_put(g_textures, S_TEXTURES, "SOULSWAPPER_SKIN_TEXTURES") : "no memory";
    if (why.empty())
        why = hook_put(g_sort, S_SORT, "SOULSWAPPER_SKIN_SORT");
    if (!why.empty()) {
        g_state = State::Failed, g_failed = "Not possible: " + why;
        logf("skin: %s", why.c_str());
        return;
    }
    InterlockedExchangePointer(&g_textures->cb, reinterpret_cast<void*>(&ask_cb));
    InterlockedExchangePointer(&g_sort->cb, reinterpret_cast<void*>(&sort_cb));
    g_state = State::On;
    logf("skin: both hooks are in");
    std::string bad;  // once, for the log
    char b[16];
    const auto known = [&](uint32_t id, int zone) {
        if (Layer l; !read_layer(id, 0, l) || l.zone != zone)
            snprintf(b, sizeof b, " %08x", id), bad += b;
    };
    for (const auto& d : DETAILS)
        if (d.id)
            known(d.id, d.zone);
    for (const auto& t : TAN_SETS)
        for (int z = 0; z < 3; ++z)
            known(t[z], z);
    logf("skin: %d tan shapes, cellulite, stretch marks: %s%s", TAN_SHAPES, bad.empty() ? "all known to the game" : "NOT KNOWN:", bad.c_str());
}
// True once when she has to be dressed anew for a change to show.
bool tick()
{
    auto& s0 = g_set[g_side];
    auto& T = tone::here();
    s0.used |= any() || s0.own[0].load();
    if (g_state == State::Off)
        start();
    if (g_state != State::On) {
        s0.note = any() ? g_failed : "";
        return s0.dirty = false;
    }
    if (const float t = tone::melanin_of(g_amount[TONE].load()), b = tone::blood_of(g_amount[WARM].load()), c = tone::cold_of(g_amount[COLD].load()), h = tone::second_of(t, g_amount[HUE].load());
        t != T.melanin.load() || b != T.blood.load() || c != T.cold.load() || h != T.blend.load())
        tone::values(t, b, c, h);
    if (const int blue = g_amount[BLUE_VEINS].load(); blue != T.blue.load())
        tone::blue_all(blue);
    if ((g_amount[TONE].load() || g_amount[WARM].load() || g_amount[COLD].load() || g_amount[HUE].load() || g_amount[VEINS].load() || g_amount[ARM_VEINS].load() || g_amount[BELLY_VEINS].load() || g_amount[LEG_VEINS].load()) && tone::keep())  // just made known: her skin is put together anew
        s0.dirty = true, s0.settle = std::max(s0.settle, g_now + 0.1);
    const uint32_t built = s0.built.load();
    if ((any() || g_own[0].load()) && built != s0.told) {
        s0.told = built;
        const uint32_t on = g_on.load(), missing = g_missing.load(), crowded = g_crowded.load(), unknown = s0.unknown.load();
        std::string s;
        const auto names = [&](uint32_t bits) {
            std::string n;
            for (int w = 0; w < COUNT; ++w)
                for (int i = 0; i < N; ++i)
                    if ((bits >> i & 1) && DETAILS[i].what == w) {
                        n += (n.empty() ? "" : ", ") + std::string(NAMES[w]);
                        break;
                    }
            return n;
        };
        if (unknown)
            s = names(unknown) + (T.failed.empty() ? ": not ready yet." : ": " + T.failed);
        else if (crowded)
            s = names(crowded) + ": no room left on her skin with the others on.";
        else if (missing)
            s = names(missing) + ": waiting for the textures.";
        else if (s0.gave.load())
            s = "The person's own redness gives way: only 3 colours fit.";
        s0.note = s;
        auto& before = s0.said;
        std::array<uint32_t, 31> now{on, missing, crowded, unknown, static_cast<uint32_t>(g_amount[TONE].load()), static_cast<uint32_t>(g_amount[WARM].load()), static_cast<uint32_t>(g_amount[TAN].load()),
                                     static_cast<uint32_t>(g_amount[FLUSH].load()), static_cast<uint32_t>(g_amount[SPOTS].load()), g_theirs.load(), s0.gave.load()};
        now[30] = static_cast<uint32_t>(g_chest_kind.load() << 16 | g_amount[BLUE_VEINS].load() << 8 | g_leg_kind.load());
        now[29] = static_cast<uint32_t>(g_amount[ARM_VEINS].load() << 16 | g_amount[BELLY_VEINS].load() << 8 | g_amount[LEG_VEINS].load());
        now[28] = static_cast<uint32_t>(g_amount[AREOLA].load()), now[27] = static_cast<uint32_t>(g_amount[MARKS].load()), now[26] = static_cast<uint32_t>(g_amount[VEINS].load()) << 24 | static_cast<uint32_t>(g_amount[COLD].load()) << 16 | static_cast<uint32_t>(g_amount[HUE].load() + 100);
        for (int k = 0; k < PICKS; ++k)
            for (int z = 0; z < 3; ++z)
                now[11 + k * 3 + z] = g_pick[k][z].load();
        if (now != before) {
            before = now;
            logf("%s: areolas %d (%08x), marks %d (%08x %08x %08x), veins %d of kind %d (arms %d, belly %d, legs %d of kind %d, blue %d), cold %d, pigment mix %d, darker %+d, redness %+d, tan %d (%08x %08x %08x), flush %d (%08x %08x %08x), freckles %d (%08x %08x %08x), %u of the person's own put in, %u gave way: on %05x, textures missing %05x, no room %05x, unknown %05x (asked %u, built %u, lists full %u, faults %u)", g_side ? "skin of Jason" : "skin",
                 g_amount[AREOLA].load(), now[21], g_amount[MARKS].load(), now[23], now[24], now[25], g_amount[VEINS].load(), g_chest_kind.load() + 1, g_amount[ARM_VEINS].load(), g_amount[BELLY_VEINS].load(), g_amount[LEG_VEINS].load(), g_leg_kind.load() + 1, g_amount[BLUE_VEINS].load(), g_amount[COLD].load(), g_amount[HUE].load(), g_amount[TONE].load(), g_amount[WARM].load(), g_amount[TAN].load(), now[11], now[12], now[13], g_amount[FLUSH].load(), now[14], now[15], now[16], g_amount[SPOTS].load(), now[17], now[18], now[19],
                 now[9], now[10], on, missing, crowded, unknown, g_asked.load(), built, g_full.load(), g_faults.load());
        }
    }
    if (const uint32_t seen = s0.hers_seen.load(); seen != s0.told_hers) {  // what the game itself had on her list: says why a person's own complexion does or does not show
        s0.told_hers = seen;
        static Hers h;
        std::string& before = s0.said_hers;
        AcquireSRWLockShared(&g_hers_mx);
        h = s0.hers;
        ReleaseSRWLockShared(&g_hers_mx);
        std::string all;
        char b[48];
        for (uint32_t i = 0; i < h.n; ++i) {
            Layer l;
            const bool ok = read_layer(h.ids[i], 0, l);
            int g = -1;
            for (int k = 0; ok && k < GROUPS; ++k)
                if (l.uses[k])
                    g = g < 0 ? k : 99;
            snprintf(b, sizeof b, " %08x:%u/z%d/g%d%s", h.ids[i], h.pct[i] & 0x7fffffffu, ok ? l.zone : -1, g, h.pct[i] >> 31 ? "/NOT LOADED" : ""), all += b;
        }
        if (h.n && all != before)
            before = all, logf("skin: the game's own list for %s (%s):%s", g_side ? "him" : "her", h.paired ? "with strengths" : "no strengths, all at 100", all.c_str());
    }
    if (s0.dirty && g_now >= s0.settle) {
        s0.dirty = false;
        return true;
    }
    return false;
}
void stop()
{
    hook_let_go(g_textures), hook_let_go(g_sort);
    g_state = State::Off;
}
}  // namespace skin
