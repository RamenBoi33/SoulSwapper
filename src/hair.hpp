// A man's body hair (his beard is the game's): pieces of their own beside his body, each with its colour. The game's own say till the user takes them
// off or brings another man's. Included inside soulswapper.cpp's namespace. SPDX-License-Identifier: GPL-3.0-or-later
struct Hair {
    enum { AS_IS, NONE, OWN, MODES };  // as it is: the man's whose hair was brought over, else Jason's own
    int mode[people::HAIR_ZONES] = {};
    bool gone[people::HAIR_ZONES] = {};   // his own was taken off for it: it has to be put back
    std::map<int, Row> own;               // the game's, as last seen on him
    Row put[people::HAIR_ZONES];          // another man's, that the mod put on
    bool any() const { return std::any_of(std::begin(mode), std::end(mode), [](int m) { return m != 0; }) || std::any_of(std::begin(gone), std::end(gone), [](bool b) { return b; }); }
} g_hair;
// Jason's in a fresh game: only for one whose own the mod never saw before it was taken off.
constexpr struct { int zone; uint32_t h; } STOCK_HAIR[] = {{people::CHEST_HAIR, 0xb2024167}, {people::CHEST_HAIR, 0xbb795106}, {people::LEG_HAIR, 0xc8c73da0},
                                                           {people::LEG_HAIR, 0x38c92bd2}};
std::unordered_map<uint32_t, int> g_zone_told;  // of a saved man's pieces: his file has their places
int zone_of(uint32_t h)
{
    if (const auto it = g_zone_told.find(h); it != g_zone_told.end())
        return it->second;
    for (const auto& s : STOCK_HAIR)
        if (s.h == h)
            return s.zone;
    if (const int z = people::hair_zone(place_now(h)); z >= 0)
        return z < people::HAIR_ZONES ? z : -1;
    const int k = g_kinds.of(h);
    return k == 26 || k == 27 ? people::CHEST_HAIR : k == 28 || k == 29 ? people::ARMPIT_HAIR : k == 30 || k == 31 ? people::LEG_HAIR : -1;
}
Row hair_in(const Row& r, int zone)
{
    Row v;
    std::copy_if(r.begin(), r.end(), std::back_inserter(v), [&](const Item& i) { return zone_of(i.h) == zone; });
    return v;
}
bool given_up(uint32_t h);
const people::Person* hair_source(int zone);  // whose was brought over; nullptr: nobody's
Row hair_of(const people::Person& p, int zone)
{
    Row v;
    for (const auto& i : p.items)
        if (const int z = i.place ? people::hair_zone(i.place) : -1; z >= 0 && z < people::HAIR_ZONES)
            g_zone_told[i.h] = z;
    for (const auto& i : p.items)
        if ((i.place ? people::hair_zone(i.place) : zone_of(i.h)) == zone && !rule::in(tables::CHILD, i.h))
            v.push_back({i.h, i.v});
    return v;
}
Row with_hair(const Row& game, Row r, bool his_now, bool copy)
{
    if (!rule::who->man || r.empty())
        return r;
    for (int z = 0; z < people::HAIR_ZONES; ++z) {
        const Row there = hair_in(game, z);
        const people::Person* p = g_hair.mode[z] == Hair::AS_IS ? hair_source(z) : nullptr;
        const Row theirs = p ? hair_of(*p, z) : Row{};
        if (his_now && (!g_hair.gone[z] || (!there.empty() && !same_pieces(there, g_hair.put[z]))) && !(p && same_pieces(there, theirs)))
            g_hair.own[z] = there;
        if (g_hair.mode[z] != Hair::NONE && !p) {
            const auto own = g_hair.own.find(z);
            const bool back = g_hair.gone[z] && (there.empty() || same_pieces(there, g_hair.put[z])) && !(own != g_hair.own.end() && same_pieces(there, own->second));
            if (!back && !(copy && own != g_hair.own.end())) {  // the game's row has it as it is
                if (his_now)
                    g_hair.gone[z] = false;
                continue;
            }
            std::erase_if(r, [&](const Item& i) { return zone_of(i.h) == z; });
            if (own != g_hair.own.end())
                r.insert(r.end(), own->second.begin(), own->second.end());
            else
                for (const auto& s : STOCK_HAIR)
                    if (s.zone == z)
                        r.push_back({s.h, people::BASE});
            continue;
        }
        g_hair.gone[z] = true, g_hair.put[z] = theirs;
        std::erase_if(r, [&](const Item& i) { return zone_of(i.h) == z; });
        r.insert(r.end(), g_hair.put[z].begin(), g_hair.put[z].end());
    }
    return r;
}
bool hair_right(const Row& row, const Row& want)  // he has the hair he should have, but for what the game does not give
{
    if (!rule::who->man)
        return true;
    const auto in = [](const Row& a, const Row& b) { return std::all_of(a.begin(), a.end(), [&](const Item& i) { return zone_of(i.h) < 0 || given_up(i.h) || rule::has(b, i.h); }); };
    return in(row, want) && in(want, row);
}
