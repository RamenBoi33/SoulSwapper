// The one rule of this mod, with nothing of the game in it (tests/rule_test.cpp runs it on outfits from real logs).
//
// Whatever outfit the game asks for on Lucia, she gets: that outfit, with the donor's head, skin and body in it.
// Nothing else of the donor's ever goes on, and leftovers of hers in an old saved look come off.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <cstdint>
#include <iterator>
#include <map>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include "anatomy.hpp"
#include "people_tables.hpp"
#include "stock.hpp"
#include "tables.hpp"
#include "tattoo_places.hpp"

struct Item {
    uint32_t h = 0, v = 0;
    bool operator==(const Item& o) const { return h == o.h && v == o.v; }
};
using Row = std::vector<Item>;

namespace rule {
template <class T>
bool in(const T& sorted, uint32_t h) { return std::binary_search(std::begin(sorted), std::end(sorted), h); }
template <class T>
bool has(const T& list, uint32_t h) { return std::find(std::begin(list), std::end(list), h) != std::end(list); }
inline bool has(const Row& r, uint32_t h)
{
    return std::any_of(r.begin(), r.end(), [&](const Item& i) { return i.h == h; });
}

// Kinds of look pieces: 0 hair, 1 hair colour, 3-6 beards, 7 brows, 8 brow colour, 9 lashes, 10 eye colour (contact lens),
// 11-17 makeup, 18-19 nails, 20-23 tattoos, 24-33 body hair, 34-43 skin details, 44-45 teeth and grills, 50 makeup of no
// finer kind; -1 not a look piece.
struct Kinds {
    std::unordered_map<uint32_t, uint8_t> live;  // pieces no table has, by their place on a body (read in the game)
    std::unordered_set<uint32_t> eyes;           // eye/face looks (place EA24B45E), read in the game: Leonida Outfitters' eye colours
    int of(uint32_t h) const
    {
        const auto* e = std::end(tables::LOOK);
        const auto* it = std::lower_bound(std::begin(tables::LOOK), e, h);
        if (it != e && *it == h)
            return tables::LOOK_KIND[it - std::begin(tables::LOOK)];
        const auto l = live.find(h);
        return l == live.end() ? -1 : l->second;
    }
};
inline bool tattoo(int k) { return k >= 20 && k <= 23; }
inline bool tattoo_place(uint32_t place) { return in(TATTOO_PLACES, place); }
// Kinds 8 (brow colour) and 10 (eye colour) are the game's own, like brows and lashes (7, 9): never remembered or put back.
inline bool face_colour(int k) { return k == 8 || k == 10; }
// the salon's: hair and its colour, brow and lash makeup, lipstick ... nails. Kinds with several pieces at once (50) are not.
// With keep_face_colours, brow and eye colours are left to the game (and other mods such as Leonida Outfitters).
inline bool salon(int k, bool keep_face_colours = true)
{
    return k >= 0 && k <= 19 && k != 7 && k != 9 && !(keep_face_colours && face_colour(k));
}

// Nipples, vulva and pubic hair. A body of the game has none: they are pieces of their own that the game puts on only when
// she is bare there (her undressed look has them, an outfit does not), and an NPC's look never has them. Lucia's are in her
// stock body (her lower body is whole). The donor's body gets the pieces the game pairs with it, its skin is drawn for
// them, and Lucia's pubic hair (as Modmee did).
inline bool nipple(uint32_t h) { return in(anatomy::NIPPLES, h); }
inline bool lower_piece(uint32_t h) { return in(anatomy::LOWERS, h); }
inline bool body_hair(uint32_t h) { return h == anatomy::LUCIA_BODY_HAIR; }
inline bool anatomy_piece(uint32_t h) { return nipple(h) || lower_piece(h) || body_hair(h); }
inline uint32_t nipples_of(uint32_t upper)
{
    const uint32_t p = anatomy::of(std::begin(anatomy::NIPPLES_OF), std::end(anatomy::NIPPLES_OF), upper);
    return p ? p : anatomy::LUCIA_NIPPLES;
}
inline uint32_t lower_of(uint32_t lower) { return anatomy::of(std::begin(anatomy::LOWER_OF), std::end(anatomy::LOWER_OF), lower); }
struct Bare {
    uint32_t nipples = 0, lower = 0;  // what fits the body: the nipples, and the piece over her lower body (0: none)
};

struct Donor {
    uint64_t model = 0;
    Row core;                          // goes on
    std::unordered_set<uint32_t> off;  // hers, never on
    uint32_t head = 0, upper = 0, lower = 0;
    uint32_t at_head = 0, at_upper = 0, at_lower = 0;  // the same three by the place each goes to, where that is known: the lists do not have every head
    uint32_t face = 0;  // the piece over the head mesh; 0: not named in donor.txt, not checked
    std::unordered_set<uint32_t> under;  // hers, but the game's own piece of that place goes over it (lipstick)
    Bare bare;  // the game's pieces for her body when she is bare
    bool ready() const { return model && head && upper && lower; }
    // "" or why the list cannot be used. Adults only: a piece of a child's body refuses the whole donor.
    std::string check()
    {
        head = upper = lower = 0;
        for (const auto& i : core) {
            if (in(tables::CHILD, i.h))
                return "a child's piece is in the list";
            if (in(tables::HEADS, i.h))
                head = head ? head : i.h;
            else if (in(tables::BODY_MESHES, i.h))
                (in(tables::UPPER, i.h) ? upper : lower) = i.h;
        }
        for (const uint32_t h : off)
            if (in(tables::CHILD, h))
                return "a child's piece is in the list";
        const auto placed = [&](uint32_t h) { return h && std::any_of(core.begin(), core.end(), [&](const Item& i) { return i.h == h; }); };
        head = placed(at_head) ? at_head : head, upper = placed(at_upper) ? at_upper : upper, lower = placed(at_lower) ? at_lower : lower;
        bare = {nipples_of(upper), lower_of(lower)};
        return !model ? "no model" : !head ? "no head" : !upper || !lower ? "no whole body" : "";
    }
};
struct Settings {
    bool hide_tattoos = false;
    bool keep_face_colours = true;  // eye and brow colours stay as the game (or another mod) has them
    std::unordered_set<uint32_t> drop;
};
struct Memory {
    std::map<int, Item> look;           // salon kind -> her choice
    std::unordered_set<uint32_t> past;  // choices she had before: an outfit that brings one is an old copy of her look
    bool operator==(const Memory&) const = default;
    void set(int kind, const Item& i)
    {
        const auto it = look.find(kind);
        if (it != look.end() && it->second.h != i.h)
            past.insert(it->second.h);
        past.erase(i.h);
        look[kind] = i;
    }
    void drop(int kind)
    {
        const auto it = look.find(kind);
        if (it == look.end())
            return;
        past.insert(it->second.h);
        look.erase(it);
    }
};

// a salon choice of hers: not Lucia's stock hair, nothing of the donor's
inline bool choice(const Item& i, const Donor& d, const Kinds& k, int& kind, bool keep_face_colours = true)
{
    kind = k.of(i.h);
    return salon(kind, keep_face_colours) && !has(LUCIA_STOCK_LOOK, i.h) && !d.off.count(i.h) && !has(d.core, i.h);
}
inline uint32_t place_of(uint32_t h)  // where a piece goes on a body, for the pieces the tables know; else 0
{
    const auto* e = std::end(tables::PIECE_PLACE);
    const auto* it = std::lower_bound(std::begin(tables::PIECE_PLACE), e, h, [](const tables::Piece& p, uint32_t x) { return p.h < x; });
    return it != e && it->h == h ? it->place : 0;
}
inline bool body_shape(uint32_t h) { return has(BODY_SHAPES, h); }
// The donor comes with a build of her own (the whole-body fat piece, a pregnant belly): Lucia's shape makes way for it.
inline bool brings_shape(const Donor& d)
{
    return std::any_of(d.core.begin(), d.core.end(), [](const Item& i) { return body_shape(i.h) || place_of(i.h) == 0x2f4a4518; });
}
inline bool natural(uint32_t h) { return has(LUCIA_FACE_HAIR, h); }
// brows, lashes and their colours, anybody's: the game's own say, never the donor's
inline bool face_hair(uint32_t h) { return natural(h) || has(FACE_HAIR_PLACES, place_of(h)); }
// Brows, lashes and their colours, including a mod's pieces that the tables do not hold: known by their kind in the catalogue.
inline bool face_hair_piece(uint32_t h, const Kinds& k)
{
    const int kind = k.of(h);
    return face_hair(h) || (kind >= 7 && kind <= 10);
}
// Eye and brow colours only (kinds 8 and 10): the game's own and other mods' contact-lens and brow colour changes.
inline bool face_colour_piece(uint32_t h, const Kinds& k)
{
    const int kind = k.of(h);
    if (kind >= 0)
        return face_colour(kind);
    const uint32_t place = place_of(h);
    return place == 0xbb5a1e47 || place == 0xbc5d1108;
}
// The eye/face look piece (place EA24B45E): a mod's eye colour (contact lens) is one of these.
inline bool eye_piece(uint32_t h, const Kinds& k)
{
    return h == LUCIA_EYES || k.eyes.count(h) > 0 || place_of(h) == 0xea24b45e;
}
inline bool unwanted(uint32_t h, const Donor& d, const Settings& s, const Kinds& k)
{
    if (natural(h) || (s.keep_face_colours && face_colour_piece(h, k)))
        return false;
    if (anatomy_piece(h))  // the rule's own say: only the user's list takes them off
        return s.drop.count(h) > 0;
    if (body_shape(h) && brings_shape(d) && !has(d.core, h))
        return true;
    return d.off.count(h) || s.drop.count(h) || (s.hide_tattoos && tattoo(k.of(h)));
}
inline bool clothing(uint32_t h) { return in(tables::CLOTHES, h); }
// The clothes of a row in a fixed order: "the same clothes" tells a salon visit from another saved outfit.
inline Row clothes_of(const Row& r)
{
    Row c;
    for (const auto& i : r)
        if (clothing(i.h))
            c.push_back(i);
    std::sort(c.begin(), c.end(), [](const Item& a, const Item& b) { return a.h == b.h ? a.v < b.v : a.h < b.h; });
    return c;
}
// She shows the donor's body and nothing that must be off.
inline bool worn(const Row& r, const Donor& d, const Settings& s, const Kinds& k)
{
    if (!has(r, d.head) || !has(r, d.upper) || !has(r, d.lower))
        return false;
    const bool eyes = !d.face || has(r, d.face) ||
                      (s.keep_face_colours && std::any_of(r.begin(), r.end(), [&](const Item& i) { return i.h != LUCIA_EYES && eye_piece(i.h, k); }));
    if (!eyes)
        return false;
    return std::none_of(r.begin(), r.end(), [&](const Item& i) { return unwanted(i.h, d, s, k); });
}
// Her salon choices over a row that carries an old copy of her look (or none). A choice never seen before is newer than
// ours and stays; only stock hair and what is known to be old gives way.
inline Row recall(const Row& game, const Donor& d, const Kinds& k, const Memory& m, bool keep_face_colours = true)
{
    Row out;
    std::unordered_set<int> fresh;
    for (const auto& i : game) {
        const int kind = k.of(i.h);
        if (salon(kind, keep_face_colours) && !d.off.count(i.h) && !has(d.core, i.h)) {
            const auto it = m.look.find(kind);
            const bool known = it != m.look.end();
            if (!known || it->second.h != i.h) {
                if (m.past.count(i.h) || (known && has(LUCIA_STOCK_LOOK, i.h)))
                    continue;
                if (!has(LUCIA_STOCK_LOOK, i.h))
                    fresh.insert(kind);
            }
        }
        out.push_back(i);
    }
    // A made-up pair (brows and lashes, kinds 15 and 16) comes back whole or not at all: half of one over her natural ones
    // gave two pairs of eyebrows (0.7.4, where only one of the two had been remembered).
    const bool pair = m.look.count(15) && m.look.count(16);
    for (const auto& [kind, i] : m.look)
        if ((!keep_face_colours || !face_colour(kind)) && (pair || (kind != 15 && kind != 16)) && !fresh.count(kind) && !has(out, i.h))
            out.push_back(i);
    return out;
}
// Not an outfit of hers: Jason's body, or a child's piece. Never touched.
inline bool foreign(const Row& r)
{
    return std::any_of(r.begin(), r.end(), [](const Item& i) { return has(JASON_BODY, i.h) || in(tables::CHILD, i.h); });
}
// The game's outfit with this body in it. `trusted`: the row's look is up to date (a salon at work on her), so nothing is
// recalled over it.
// `fit`: the pieces that fit `body` where she is bare.
inline Row compose(const Row& game, bool trusted, const Row& body, const Bare& fit, const Donor& d, const Settings& s, const Kinds& k, const Memory& m)
{
    if (!d.ready() || game.empty() || foreign(game))
        return {};
    const Row row = trusted ? game : recall(game, d, k, m, s.keep_face_colours);
    Row out, clothes;
    std::unordered_set<uint32_t> seen;
    bool top = false, bottom = false, chosen_eyes = false;  // the game shows her breasts, her pubic hair: the pieces that fit the body she has
    for (const auto& i : row) {
        if (nipple(i.h) || lower_piece(i.h)) {
            (nipple(i.h) ? top : bottom) = true;
            continue;
        }
        if (body_hair(i.h)) {
            bottom = true;
            if (s.drop.count(i.h))
                continue;
        }
        // her pubic hair is the game's say, like her brows, colours and a mod's chosen eye look: it stays where the game put it
        const bool chosen_eye = s.keep_face_colours && eye_piece(i.h, k) && i.h != LUCIA_EYES && i.h != d.face && !d.off.count(i.h);
        if (chosen_eye)
            chosen_eyes = true;
        const bool keep_piece = natural(i.h) || body_hair(i.h) || (s.keep_face_colours && face_colour_piece(i.h, k)) || chosen_eye;
        if (!i.h || (!keep_piece && (unwanted(i.h, d, s, k) || has(d.core, i.h) || (has(LUCIA_BODY, i.h) && !body_shape(i.h)) || in(tables::HEADS, i.h) || in(tables::BODY_MESHES, i.h))))
            continue;
        if (!seen.insert(i.h).second)
            continue;
        // where two pieces want one place the game keeps the later one: her look, then the donor's body, then her clothes
        (clothing(i.h) ? clothes : out).push_back(i);
    }
    if (chosen_eyes)  // a chosen eye look (the game's or a mod's eye colour) takes the donor's eye look's place
        std::erase_if(out, [&](const Item& i) { return i.h == LUCIA_EYES || i.h == d.face; });
    for (const auto& i : body) {
        if (chosen_eyes && (i.h == d.face || eye_piece(i.h, k)))
            continue;
        if (!(s.keep_face_colours ? face_hair_piece(i.h, k) : face_hair(i.h)))  // her brows, lashes and colours are the game's: with the natural ones stripped and the donor's left off she had none
            d.under.count(i.h) ? void(out.insert(out.begin(), i)) : out.push_back(i);
    }
    // a made-up pair stands in for the natural brows and lashes, as the game has it (the pair may come from her memory)
    const auto made_up = [&](int kind) { return std::any_of(out.begin(), out.end(), [&](const Item& i) { return k.of(i.h) == kind; }); };
    if (made_up(15) && made_up(16))
        std::erase_if(out, [](const Item& i) { return natural(i.h); });
    for (const uint32_t h : {top ? fit.nipples : 0u, bottom ? fit.lower : 0u})
        if (h && !s.drop.count(h))
            out.push_back({h, 0x44e21c90});
    out.insert(out.end(), clothes.begin(), clothes.end());
    return out;
}
// The rule.
inline Row dress(const Row& game, bool trusted, const Donor& d, const Settings& s, const Kinds& k, const Memory& m)
{
    return compose(game, trusted, d.core, d.bare, d, s, k, m);
}
// Without the donor (her pieces are out of memory for a moment): Lucia's own whole body, so she never shows half of one.
inline bool own_whole(const Row& r)
{
    return std::all_of(std::begin(LUCIA_WHOLE), std::end(LUCIA_WHOLE), [&](uint32_t h) { return has(r, h); });
}
inline Row own(const Row& game, const Donor& d, const Settings& s, const Kinds& k, const Memory& m)
{
    Row body;
    for (const uint32_t h : LUCIA_OWN)
        body.push_back({h, 0x44e21c90});
    return compose(game, false, body, Bare{anatomy::LUCIA_NIPPLES, 0}, d, s, k, m);
}
// When the donor's model is asked for again. The game lets a request go with the script that was running (a switch, a load).
struct Hold {
    bool ready = false;
    double since = 0, next = 0;  // out of memory since; next time to ask
    void lost(double now) { ready = false, since = now, next = now; }
    bool ask(double now, bool loading)
    {
        if (ready || now < next)
            return false;
        next = now + (loading ? 2.0 : now - since < 5 ? 0.5 : 2.0);
        return true;
    }
};

// Her salon choices, learned from what the played Lucia wears.
struct Learner {
    Row clothes;               // when last seen in the donor's body
    std::map<int, Item> look;  // the salon kinds she wore then
    uint32_t load = 0;
    bool known = false;
    double since = 0;
    std::map<int, Item> settling;
    void forget() { known = false; }
    static std::map<int, Item> looks(const Row& r, const Donor& d, const Kinds& k, bool keep_face_colours = true)
    {
        std::map<int, Item> m;
        for (const auto& i : r) {
            int kind;
            if (choice(i, d, k, kind, keep_face_colours))
                m[kind] = i;
        }
        return m;
    }
    // Is this row's look newer than ours? Only when she is in the donor's body already, in the very clothes she had on,
    // with no load in between: that is a salon chair. Another outfit, a cutscene or a load brings an old copy.
    bool trusted(const Row& r, uint32_t epoch, const Donor& d) const
    {
        return known && load == epoch && has(r, d.head) && std::none_of(r.begin(), r.end(), [&](const Item& i) { return d.off.count(i.h); }) &&
               clothes_of(r) == clothes;
    }
    // True when the memory changed. A change must stay on her for 2 s (a try-on that is put back is not learned).
    bool observe(const Row& r, uint32_t epoch, double now, const Donor& d, const Kinds& k, Memory& m, std::string* said = nullptr, bool keep_face_colours = true)
    {
        if (!has(r, d.head) || !has(r, d.upper))
            return known = false;
        const auto cur = looks(r, d, k, keep_face_colours);
        if (!trusted(r, epoch, d)) {
            clothes = clothes_of(r), load = epoch, known = true, since = now, settling = cur, look = cur;
            // Something new to us that came with other clothes (a salon's cape, a load): learned below if it stays.
            // Not a hair style: that may be a wig of a mission.
            for (const auto& [kind, i] : cur) {
                const auto it = m.look.find(kind);
                if (it == m.look.end())
                    look.erase(kind);
                else if (kind && !(it->second == i) && !m.past.count(i.h))
                    look[kind] = it->second;
            }
            return false;
        }
        if (cur != settling) {
            settling = cur, since = now;
            return false;
        }
        if (now - since < 2.0 || cur == look)
            return false;
        bool changed = false;
        for (const auto& [kind, i] : cur) {
            const auto was = look.find(kind);
            const auto it = m.look.find(kind);
            if ((was == look.end() || !(was->second == i)) && !(it != m.look.end() && it->second == i)) {
                m.set(kind, i), changed = true;
                if (said) note(*said, "remembered", i, kind);
            }
        }
        for (const auto& [kind, i] : look)
            if (kind > 1 && !cur.count(kind) && m.look.count(kind)) {
                m.drop(kind), changed = true;
                if (said) note(*said, "taken off in the game", i, kind);
            }
        look = cur;
        return changed;
    }
    static void note(std::string& s, const char* what, const Item& i, int kind)
    {
        char b[80];
        snprintf(b, sizeof b, "%s %08x (kind %d); ", what, i.h, kind);
        s += b;
    }
};
}  // namespace rule
