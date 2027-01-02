// The people in the bucket, with nothing of the game in it (tests/rule_test.cpp). A person is what was read off them: every
// piece with its place on the body, and their body controls. What of it may go on Lucia is worked out here, each time anew:
// a file is never trusted. Adult women only: no child of the game (by its model and its parts) and nobody of a child's size.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cmath>
#include <cstdio>
#include <istream>
#include <ostream>
#include <set>
#include <string>
#include "body_variants.hpp"
#include "game_owned.hpp"
#include "men_tables.hpp"
#include "people_tables.hpp"
#include "skin_pieces.hpp"
#include "shape_layers.hpp"
#include "stock.hpp"
#include "rule.hpp"
#include <span>

namespace people {
constexpr uint32_t P_FACE = 0xea24b45e, P_HEAD = 0x378ad10c, P_UPPER = 0x3817131d, P_LOWER = 0x44925bfd, P_TEETH = 0x96edae5c, P_COMMON = 0xf87ba513, P_BROW_COLOUR = 0xbc5d1108;
constexpr uint32_t P_BUILD = 0x2f4a4518;  // a piece here sets every fat control of the body at once (4f4dfe20: -50 all over, c0177e17: +40)
constexpr float MIN_STATURE = 1.29f;  // under every size seen on an adult of the game
constexpr uint32_t BASE = 0x44e21c90;

struct Piece {
    uint32_t h = 0, v = 0, place = 0;  // place 0: not known yet
    bool operator==(const Piece&) const = default;
};
struct Tint {
    uint32_t id = 0;
    int zone = 0, pct = 0;
};
struct Person {
    std::string file, name;
    uint64_t model = 0;
    uint32_t outfit = 0;  // the outfit of theirs their pieces come with; 0: not known, the model's first
    float stature = 0;
    std::vector<Piece> items;
    std::vector<std::pair<uint32_t, float>> dofs;
    std::map<uint32_t, float> sliders;  // (till 0.5.0 the user's sliders were kept per person: read once, then they are in active.txt)
    bool marks = true;                  // freckles, moles, age spots
    bool shipped = false;               // she comes with the mod (default_people) and the user has no file of hers
    bool layers = false;                // skin layers nobody has named
    std::set<uint32_t> extra;           // her other layers the user chose to bring all the same (the "Other layers" page)
    std::map<uint32_t, uint32_t> groups;  // the game's group of her pieces, as read while she was in memory
    std::map<uint32_t, uint32_t> drawn;   // the skin layer such a piece carries, read with it: its name is found by that
    std::vector<Tint> skin;             // the flushes and tans the game put on them (skin.hpp)
    bool seen = false;                  // ... looked at: it may be none
    bool male = false;                  // the same of a man who is not in MEN
    bool female = false;                // the game said so when they were saved (people who are not in WOMEN)
    bool builtin = false;               // the salon woman of donor.txt, and Lucia herself
    bool plain = false;                 // Lucia herself
    bool build = false;                 // her build comes with her head and body: the pieces that set fat and muscle, which are Lucia's own otherwise
    bool bring[4] = {true, true, true, true};  // what of hers comes across with "Put on Lucia": head and body, proportions, freckles, tan
};
struct Fit {
    rule::Donor donor;
    std::string no;        // why their look cannot go on Lucia; empty: it can
    int marks = 0, layers = 0;  // how many of these they have
    Row left;              // what stays off, for the log
};

inline std::span<const tables::Woman> folk(bool men) { return men ? std::span<const tables::Woman>(tables::MEN) : std::span<const tables::Woman>(tables::WOMEN); }
inline std::span<const tables::Woman> folk() { return folk(rule::who->man); }  // the ones who can go on whom the mod is about: women on Lucia, men on Jason
inline const tables::Woman* listed(uint64_t model, bool man)
{
    const auto all = folk(man);
    const auto it = std::lower_bound(all.begin(), all.end(), model, [](const tables::Woman& w, uint64_t m) { return w.model < m; });
    return it != all.end() && it->model == model ? &*it : nullptr;
}
inline const tables::Woman* woman(uint64_t model) { return listed(model, false); }
// A man's hair but that of his head, by where it goes: the piece and its colour.
enum HairZone { CHEST_HAIR, LEG_HAIR, ARMPIT_HAIR, HAIR_ZONES, BEARD = HAIR_ZONES };  // the beard is the barber's: never touched
inline constexpr const char* HAIR_NAMES[HAIR_ZONES] = {"Chest hair", "Leg hair", "Armpit hair"};
inline int hair_zone(uint32_t place)
{
    switch (place) {
    case 0x775184b7: case 0xc551e613: return CHEST_HAIR;
    case 0x904bb7ce: case 0x926f8865: return LEG_HAIR;
    case 0x13cf4b00: case 0x6f3150ce: return ARMPIT_HAIR;
    case 0x44d2709f: case 0x435c1aa9: case 0x1a19ee85: case 0x9b1a6338: return BEARD;
    default: return -1;
    }
}
inline uint32_t known_place(uint32_t h) { return rule::place_of(h); }
inline int place_kind(uint32_t place);
// The pieces of a body that only say how fat or muscular it is: the whole-body one, and butt, thighs and calves.
inline bool build_place(uint32_t place)
{
    const uint32_t s = place == P_BUILD ? 0 : shape_layers::slider_at(place);
    return place == P_BUILD || (s && rule::in(GAME_OWNED, s));
}
inline bool has_build(const Person& p)
{
    return std::any_of(p.items.begin(), p.items.end(), [](const Piece& i) {
        const uint32_t place = i.place ? i.place : known_place(i.h);
        return place_kind(place) == 1 && build_place(place);
    });
}
inline int place_kind(uint32_t place)
{
    const auto* e = std::end(tables::PLACES);
    const auto* it = std::lower_bound(std::begin(tables::PLACES), e, place, [](const tables::PlaceKind& p, uint32_t x) { return p.place < x; });
    return it != e && it->place == place ? it->kind : 0;
}

// "" when this is an adult woman, else what to tell the user. Who it is does not matter: any woman of the game can be used,
// listed by name or not. A child never: the game's children are known by their models and by their parts, and a body of a
// child's size is refused whoever it is. A size that could not be read is a no.
// For Jason the same of a man; the ones whose names leave a doubt (MEN_UNSURE) are refused as well.
inline std::string allowed(const Person& p)
{
    if (!p.model || p.items.size() < 3)
        return "They could not be read.";
    if (std::binary_search(std::begin(tables::CHILD_MODELS), std::end(tables::CHILD_MODELS), p.model))
        return "Only adults can be used.";
    for (const auto& i : p.items)
        if (rule::in(tables::CHILD, i.h))
            return "Only adults can be used.";
    if (rule::who->man && std::binary_search(std::begin(tables::MEN_UNSURE), std::end(tables::MEN_UNSURE), p.model))
        return "Not certain to be an adult.";
    if (rule::who->man ? p.female || (!listed(p.model, true) && !p.male) : !woman(p.model) && !p.female)
        return rule::who->man ? "Only men can be used." : "Only women can be used.";
    if (!(p.stature >= MIN_STATURE && p.stature < 2.f))
        return "Not certain to be an adult.";
    return "";
}

// 1 body and skin, 2 freckles and moles, 3 never on Lucia on its own, 0 a place nobody has named
inline int kind_of(const Piece& i, uint32_t place, const rule::Kinds& kinds)
{
    const bool head = rule::in(tables::HEADS, i.h), body = rule::in(tables::BODY_MESHES, i.h);
    const int look = kinds.of(i.h);
    int kind = head || body ? 1 : rule::clothing(i.h) || rule::tattoo_place(place) ? 3 : place_kind(place);
    // a piece the salon tables name: only lashes and skin details are the body's
    if (kind != 3 && look >= 0 && !(look >= 8 && look <= 10) && !(look >= 34 && look <= 43 && look != 35 && look != 37 && look != 42))
        kind = 3;
    return kind;
}
// The game's groups of pieces (property 2d497cdb), read from its catalogue: what they hold, by what is in them.
constexpr uint32_t GROUP_BODY_SKIN = 0xa3c85cbf;  // her skin over a part of her body, scars and drawn-on marks with it; 21 a place
constexpr uint32_t GROUP_SKIN = 0x4ed5bf9d;       // skin layers (the nude skin with its nipples and pubic detail)
constexpr uint32_t GROUP_CLOTHES = 0x3aa5d196, GROUP_LOOK = 0xd0e32028, GROUP_ACCESSORY = 0xb9b40a57, GROUP_HAIR = 0x4a735af1;
inline uint32_t group(const Person& p, uint32_t h)
{
    const auto it = p.groups.find(h);
    return it == p.groups.end() ? 0 : it->second;
}
inline const char* layer_name(uint32_t g) { return g == GROUP_BODY_SKIN ? "Body skin" : g == GROUP_SKIN ? "Skin layer" : "Extra"; }
inline uint32_t drawn(const Person& p, uint32_t h)  // the skin layer a piece of hers carries; 0: none, or not read yet
{
    const auto it = p.drawn.find(h);
    return it != p.drawn.end() ? it->second : skin_tables::carried_by(h);
}
// One of her other layers: a piece left off that is not clothing, hair, makeup, nails or an accessory, not her nipples or body
// hair, nor a tattoo. Her body skin and scars are among them; the game has no names for them, only its groups.
// The user may switch each on for her ("Other layers"); none comes across otherwise.
inline bool other_layer(const Piece& i, const rule::Kinds& kinds, const Person& p)
{
    const uint32_t place = i.place ? i.place : known_place(i.h);
    if (!place || rule::tattoo_place(place) || rule::clothing(i.h) || kinds.of(i.h) >= 0 || rule::anatomy_piece(i.h) || rule::in(tables::CHILD, i.h))
        return false;
    if (rule::who->man && (hair_zone(place) >= 0 || place == 0x2a7a13a4 || place == 0x8c8f5410))  // his hair has rows of its own; what is under his underwear stays the game's
        return false;
    for (const auto& l : LOOK_PLACES)
        if (l.place == place)
            return false;
    if (const uint32_t g = group(p, i.h); g == GROUP_CLOTHES || g == GROUP_LOOK || g == GROUP_ACCESSORY || g == GROUP_HAIR)
        return false;
    const int k = kind_of(i, place, kinds);
    return k == 3 || k == 0;
}
inline std::vector<Piece> other_layers(const Person& p, const rule::Kinds& kinds)
{
    std::vector<Piece> v;
    for (const auto& i : p.items)
        if (other_layer(i, kinds, p) && std::none_of(v.begin(), v.end(), [&](const Piece& x) { return x.h == i.h; }))
            v.push_back(i);
    std::stable_sort(v.begin(), v.end(), [&](const Piece& a, const Piece& b) { return group(p, a.h) == GROUP_BODY_SKIN && group(p, b.h) != GROUP_BODY_SKIN; });
    return v;
}
// What of their pieces goes on Lucia. Places not known yet are filled in by the caller first (the game knows them while the
// person is in memory). Clothes, badges, jewellery, hair, makeup, nails, tattoos and body hair never do, except other layers
// the user switched on for her.
inline Fit fit(const Person& p, const rule::Kinds& kinds, bool build = true, int body_variant = 0)  // build: hers comes too
{
    Fit f;
    if (f.no = allowed(p); !f.no.empty())
        return f;
    rule::Donor& d = f.donor;
    d.model = p.model;
    bool teeth = false, common = false;
    for (const auto& i : p.items) {
        const uint32_t place = i.place ? i.place : known_place(i.h);
        int kind = kind_of(i, place, kinds);
        if (!build && kind == 1 && build_place(place)) {
            f.left.push_back({i.h, i.v});
            continue;
        }
        if (p.extra.count(i.h) && other_layer(i, kinds, p))
            kind = 1;  // the user's choice
        if (kind == 0 && place)
            ++f.layers;
        if (kind == 2)
            ++f.marks;
        if (kind == 3 || (kind == 0 && (!place || !p.layers)) || (kind == 2 && (!p.marks || (skin_tables::carried_by(i.h) && !rule::who->man)))) {  // (freckles the skin pickers can show go on as their layer, not as her piece)
            f.left.push_back({i.h, i.v});
            continue;
        }
        const uint32_t h = body_variant ? body_variants::shape_of(i.h, body_variant - 1) : i.h;
        if (rule::has(d.core, h))
            continue;
        d.core.push_back({h, i.v});
        teeth |= place == P_TEETH, common |= place == P_COMMON;
        if (place == P_FACE)
            d.face = h;
        if (place == P_HEAD)  // by where it goes: the lists of heads and bodies do not have everybody's
            d.at_head = h;
        else if (place == P_UPPER)
            d.at_upper = h;
        else if (place == P_LOWER)
            d.at_lower = h;
        if (place == P_BROW_COLOUR)  // a brow colour of the game's goes over it
            d.under.insert(i.h);
    }
    if (!teeth)  // hers were left off (a grill) or not read: the ones nearly everybody has
        d.core.push_back({rule::who->teeth, BASE});
    if (!common && !rule::has(d.core, rule::who->common))
        d.core.push_back({rule::who->common, BASE});
    if (const auto why = d.check(); !why.empty())
        f.no = d.head ? "No whole body was found on her: only her proportions can be copied." : "No head piece was found on her: only her proportions can be copied.";
    else if (!d.face)
        f.no = "Her eyes were not found: only her proportions can be copied.";
    return f;
}
// Body controls that are a person's shape: fat and muscle, and controls set by what she wears, are the game's.
inline std::vector<std::pair<uint32_t, float>> shape(const Person& p)
{
    std::vector<std::pair<uint32_t, float>> s;
    for (const auto& [id, v] : p.dofs)
        if (std::isfinite(v) && std::fabs(v) <= 2.f && !rule::in(GAME_OWNED, id) && !rule::in(OUTFIT_OWNED, id))
            s.emplace_back(id, v);
    return s;
}

// The named sliders of the menu, by part of the body: one control for more, one for less. Fat and muscle are the game's (what
// she eats, how she trains) till the user moves one.
struct Slider {
    uint32_t up, down;  // down 0: one control for both ways
    const char* name;
    int tab;
    bool game() const { return rule::in(GAME_OWNED, up); }
};
inline constexpr const char* TABS[] = {"Chest", "Waist", "Hips", "Legs", "Arms", "Back"};
inline constexpr Slider SLIDERS[] = {
    {0x377b0101, 0x48f90678, "Breast size", 0},       {0xf9bc636e, 0x12b6dd5f, "Breast height", 0},    {0xb3e7142f, 0x36c800c8, "Breasts apart", 0},
    {0x8a7d0c78, 0xb2efcb7f, "Breast roundness", 0},  {0xf9dc7b4c, 0xc7717edf, "Cleavage", 0},         {0xa064c82b, 0x9b89a2b0, "Chest height", 0},
    {0xfbc18785, 0x47164eb7, "Chest fat", 0},         {0xf8ca1901, 0, "Chest muscle", 0},
    {0xa1aede2a, 0, "Belly roundness", 1},            {0xefc858c0, 0x74a5940e, "Belly fat", 1},        {0x860a629a, 0, "Belly muscle", 1},
    {0xb0c81e7f, 0x9ffec641, "Love handles fat", 1},  {0x3f088cd7, 0, "Love handles muscle", 1},
    {0x6c83d62b, 0, "Hip width", 2},                  {0xa64a2b22, 0xee16a69c, "Hip height", 2},       {0x5a502ae2, 0, "Butt size", 2},
    {0x0978bf99, 0x596b89f1, "Hip fat", 2},           {0xfc1aaed3, 0, "Hip muscle", 2},                {0xb65f7951, 0x1d70bfc2, "Butt fat", 2},
    {0x2267feeb, 0, "Butt muscle", 2},
    {0x525a6395, 0x7636ca63, "Thigh fat", 3},         {0x9e37dc2e, 0, "Thigh muscle", 3},              {0x4c92b04a, 0xb3925c52, "Calf fat", 3},
    {0x798aa11f, 0, "Calf muscle", 3},
    {0x6d8264ca, 0xfb039566, "Shoulder fat", 4},      {0xab82da7b, 0, "Shoulder muscle", 4},           {0xc8a41369, 0x5a7029e5, "Upper arm fat", 4},
    {0x37657a6b, 0, "Upper arm muscle", 4},           {0xc0fd5915, 0, "Biceps", 4},                    {0xa981e727, 0, "Triceps", 4},
    {0x7e5f130b, 0x49c5ac98, "Forearm fat", 4},       {0x33c4e1ea, 0, "Forearm muscle", 4},
    {0x722b3991, 0xe79422cf, "Back fat", 5},          {0x083e8443, 0, "Back muscle", 5},               {0x334633c1, 0xefc4dbff, "Neck fat", 5},
    {0x97d111cf, 0, "Neck muscle", 5},
    // Hat and hood accessory-shaping DOFs (tab 6 in the menu): the eight controls the game sets on
    // Hat_Headwear_Accessory_Shapes_{Female,Male}; 0d48d712, 1dc7167c and ece7877b also shape the hoodie hood.
    // The two pairs move or tilt the hat in opposite directions; the others are single controls.
    {0x04884f06, 0x118c6212, "Hat shift", 6},        {0x0d48d712, 0, "Hat depth", 6},
    {0x1dc7167c, 0, "Hat size", 6},                  {0x7d7528f1, 0xbcf29bc5, "Hat tilt", 6},
    {0xc3e1603c, 0, "Hat turn", 6},                  {0xece7877b, 0, "Hat lean", 6}};
inline bool hers_only(const Slider& s) { return (s.tab == 0 && s.up != 0xa064c82b && !s.game()) || s.up == 0x6c83d62b; }  // the breasts, and a control of the hips that Jason's body does not have
inline float slider_of(const std::map<uint32_t, float>& shape, const Slider& s)
{
    const auto a = shape.find(s.up), b = shape.find(s.down);
    return (a == shape.end() ? 0.f : a->second) - (b == shape.end() ? 0.f : b->second);
}
inline void slide(std::map<uint32_t, float>& own, const Slider& s, float v)
{
    v = std::clamp(std::round(v * 20.f) / 20.f, -1.f, 1.f);
    if (!s.down)
        own[s.up] = v == 0 ? 0.f : v;
    else
        own[s.up] = v > 0 ? v : 0.f, own[s.down] = v < 0 ? -v : 0.f;
}

inline std::string clean_name(const std::string& s)
{
    std::string o;
    for (const char c : s)
        if (static_cast<unsigned char>(c) >= 32 && static_cast<unsigned char>(c) < 127 && o.size() < 40)
            o += c;
    const auto a = o.find_first_not_of(' ');
    return a == std::string::npos ? "" : o.substr(a, o.find_last_not_of(' ') - a + 1);
}
inline void write(std::ostream& f, const Person& p)
{
    char b[96];
    f << "# A person of the bucket. Checked every time it is used.\nname " << p.name << "\n";
    snprintf(b, sizeof b, "model %016llx\noutfit %08x\nstature %.4f\nmarks %d\nlayers %d\n", static_cast<unsigned long long>(p.model), p.outfit, p.stature, p.marks, p.layers), f << b;
    if (p.female)
        f << "female 1\n";
    if (p.male)
        f << "male 1\n";
    if (!p.bring[0] || !p.bring[1] || !p.bring[2] || !p.bring[3])
        f << "bring " << p.bring[0] << " " << p.bring[1] << " " << p.bring[2] << " " << p.bring[3] << "\n";
    if (p.build)
        f << "build 1\n";
    for (const auto& i : p.items)
        snprintf(b, sizeof b, "item %08x:%08x %08x\n", i.h, i.v, i.place), f << b;
    for (const auto& [id, v] : p.dofs)
        snprintf(b, sizeof b, "dof %08x %.6f\n", id, v), f << b;
    if (p.seen)
        f << "skin seen 2\n";
    for (const auto& t : p.skin)
        snprintf(b, sizeof b, "tint %08x %d %d\n", t.id, t.zone, t.pct), f << b;
    for (const uint32_t h : p.extra)
        snprintf(b, sizeof b, "extra %08x\n", h), f << b;
    for (const auto& [h, g] : p.groups)
        snprintf(b, sizeof b, "group %08x %08x\n", h, g), f << b;
    for (const auto& [h, l] : p.drawn)
        snprintf(b, sizeof b, "drawn %08x %08x\n", h, l), f << b;
}
inline Person read(std::istream& f)
{
    Person p;
    std::string l;
    while (std::getline(f, l)) {
        unsigned a = 0, b = 0, c = 0;
        unsigned long long m = 0;
        float x = 0;
        int n = 0;
        if (l.rfind("name ", 0) == 0)
            p.name = clean_name(l.substr(5));
        else if (sscanf(l.c_str(), "model %llx", &m) == 1)
            p.model = m;
        else if (sscanf(l.c_str(), "outfit %x", &a) == 1)
            p.outfit = a;
        else if (sscanf(l.c_str(), "stature %f", &x) == 1)
            p.stature = std::isfinite(x) ? x : 0;
        else if (sscanf(l.c_str(), "marks %d", &n) == 1)
            p.marks = n != 0;
        else if (int b4[4]; sscanf(l.c_str(), "bring %d %d %d %d", &b4[0], &b4[1], &b4[2], &b4[3]) == 4)
            for (int k = 0; k < 4; ++k)
                p.bring[k] = b4[k] != 0;
        else if (sscanf(l.c_str(), "layers %d", &n) == 1)
            p.layers = n != 0;
        else if (sscanf(l.c_str(), "build %d", &n) == 1)
            p.build = n != 0;
        else if (sscanf(l.c_str(), "female %d", &n) == 1)
            p.female = n != 0;
        else if (sscanf(l.c_str(), "male %d", &n) == 1)
            p.male = n != 0;
        else if (sscanf(l.c_str(), "group %x %x", &a, &b) == 2) {
            if (a && b && p.groups.size() < 255)
                p.groups[a] = b;
        } else if (sscanf(l.c_str(), "drawn %x %x", &a, &b) == 2) {
            if (a && b && p.drawn.size() < 255)
                p.drawn[a] = b;
        } else if (sscanf(l.c_str(), "extra %x", &a) == 1) {
            if (a && p.extra.size() < 64)
                p.extra.insert(a);
        }
        else if (sscanf(l.c_str(), "item %x:%x %x", &a, &b, &c) >= 2) {
            if (a && p.items.size() < 255)
                p.items.push_back({a, b, c});
        } else if (sscanf(l.c_str(), "dof %x %f", &a, &x) == 2) {
            if (std::isfinite(x) && std::fabs(x) <= 2.f && p.dofs.size() < 2000)
                p.dofs.emplace_back(a, x);
        } else if (int z = 0; sscanf(l.c_str(), "tint %x %d %d", &a, &z, &n) == 3) {
            if (a && z >= 0 && z < 5 && n > 0 && n <= 100 && p.skin.size() < 16)
                p.skin.push_back({a, z, n});
        } else if (l.rfind("skin seen", 0) == 0)
            p.seen = l.rfind("skin seen 2", 0) == 0;  // (1: before freckles and whole-zone tints counted; looked at again)
        else if (sscanf(l.c_str(), "slider %x %f", &a, &x) == 2)
            if (std::isfinite(x) && std::fabs(x) <= 2.f)
                p.sliders[a] = x;
    }
    if (const auto* w = listed(p.model, rule::who->man); w && p.name.empty())
        p.name = clean_name(w->name);
    return p;
}
// Nobody else's body may stay on Lucia when she changes: every piece the mod ever put on her that is not this donor's.
inline void take_off_others(rule::Donor& d, const std::unordered_set<uint32_t>& worn, const std::unordered_set<uint32_t>& never)
{
    d.off = never;
    d.off.insert(worn.begin(), worn.end());
    for (const auto& i : d.core)
        d.off.erase(i.h);
    for (const uint32_t h : rule::who->body)  // stock pieces: put in and taken out by the rule itself
        d.off.erase(h);
    std::erase_if(d.off, [](uint32_t h) { return rule::anatomy_piece(h); });  // so are nipples and vulvas: bodies share them
}
}  // namespace people
