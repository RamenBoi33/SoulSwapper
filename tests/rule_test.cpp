// The rule on outfits taken from real sessions (a Modmee log).
#include <cstdio>
#include <fstream>
#include <sstream>
#include "../src/people.hpp"
#include "../src/rule.hpp"
#include <filesystem>
using namespace rule;
static int bad = 0, n = 0;
#define OK(c) do { ++n; if (!(c)) { ++bad; printf("FAILED line %d: %s\n", __LINE__, #c); } } while (0)
static Row row(const char* s)
{
    Row r; std::istringstream f(s); std::string w;
    while (f >> w) { unsigned h = 0, v = 0x44e21c90; if (sscanf(w.c_str(), "%x:%x", &h, &v) >= 1) r.push_back({h, v}); }
    return r;
}
int main(int c, char** a)
{
    if (c < 4) return 2;
    Donor d; Memory m; Settings s; Kinds k; std::string l;
    std::ifstream f(a[1]);
    while (std::getline(f, l)) {
        unsigned h, v; unsigned long long M;
        if (sscanf(l.c_str(), "core %x:%x", &h, &v) == 2) d.core.push_back({h, v});
        else if (sscanf(l.c_str(), "off %x:%x", &h, &v) == 2) d.off.insert(h);
        else if (sscanf(l.c_str(), "model %llx", &M) == 1) d.model = M;
        else if (sscanf(l.c_str(), "face %x", &h) == 1) d.face = h;
    }
    OK(d.check().empty()); OK(d.head == 0xe061fc53 && d.upper == 0x806b7d17 && d.lower == 0x2d338191);
    k.live[0x302a68d6] = 0;  // her cut: known by its place in the game
    m.look = {{0, {0x302a68d6, 0x44e21c90}}, {1, {0x42a9a6b5, 0x44e21c90}}, {15, {0xa211f099, 0x44e21c90}}, {16, {0x18c412d7, 0x44e21c90}}};
    m.past = {0xde12559e, 0xd04280bc};

    Row native, old, good, late;  // as she was in the game: before the mod, an old saved copy, and two confirmed-good ones
    std::ifstream o(a[2]);
    while (std::getline(o, l)) {
        std::istringstream w(l); std::string name, ts, rest; w >> name >> ts; std::getline(w, rest);
        if (name == "native") native = row(rest.c_str()); else if (name == "old") old = row(rest.c_str());
        else if (name == "good") good = row(rest.c_str()); else if (name == "late") late = row(rest.c_str());
    }
    OK(native.size() == 19 && old.size() == 34 && good.size() == 27 && late.size() == 27);

    const Memory then = m;
    Memory now = m; now.set(1, {0xa215192a, 0x44e21c90}); now.set(18, {0x6f409e6e, 0x44e21c90});  // later: dyed Dark Blonde
    for (const Row* in : {&native, &old, &good, &late}) {
        m = in == &late ? now : then;  // what was remembered at that time
        const Row w = dress(*in, false, d, s, k, m);
        OK(worn(w, d, s, k));
        for (const auto& i : d.core) OK(std::count(w.begin(), w.end(), i) == (face_hair(i.h) ? 0 : 1));  // (she is remembered made up: no natural brows or lashes, and never the donor's)
        for (const auto& [kind, i] : m.look) OK(has(w, i.h));                     // hair, colour, brow and lash makeup are back
        for (const uint32_t h : d.off) OK(!has(w, h));                         // no donor brows, nails, earrings, tattoos
        size_t shared = 0; for (const uint32_t h : LUCIA_BODY) if (has(d.core, h)) ++shared; else OK(!has(w, h));
        OK(shared == 4);                                                       // skin pieces both women have
        OK(!has(w, 0xde12559e) && !has(w, 0xd04280bc));                        // no old hair colour
        OK(clothes_of(w) == clothes_of(*in));                                  // clothes untouched
        for (const auto& i : *in)                                              // everything else of the game's stays
            if (!d.off.count(i.h) && !has(LUCIA_BODY, i.h) && !face_hair(i.h) && i.h != 0xde12559e && i.h != 0xd04280bc) OK(has(w, i.h));
        const Row again = dress(w, false, d, s, k, m);
        OK(again == w);                                                        // settled: no second change
        if (in == &late) OK(has(w, 0xa215192a) && !has(w, 0x42a9a6b5));          // the newer colour is not undone
        size_t body = 0; for (size_t i = 0; i < w.size(); ++i) if (w[i].h == d.lower) body = i;
        for (size_t i = 0; i < w.size(); ++i) if (clothing(w[i].h)) OK(i > body);
    }
    m = then;
    for (const Row* in : {&native, &old, &good, &late}) {  // remember_salon = 0: no memory, the game's hair and makeup as they come
        const Memory none;
        OK(recall(*in, d, k, none) == *in);
        const Row w = dress(*in, false, d, s, k, none);
        OK(w == dress(*in, true, d, s, k, none));
        for (const auto& i : *in) { int kind; if (choice(i, d, k, kind) && !face_hair(i.h)) OK(has(w, i.h)); }  // the game's salon pieces stay
        for (const auto& [kind, i] : m.look) if (!has(*in, i.h)) OK(!has(w, i.h));                               // none of the remembered ones come
    }
    {   // same pieces as the current mod's confirmed result
        Row w = dress(good, false, d, s, k, m); OK(w.size() == good.size() - 3);  // (less the donor's lashes and the two natural colours under her made-up pair)
        for (const auto& i : good) OK(has(w, i.h) != face_hair(i.h));
    }
    {   // nipples, vulva and pubic hair: the game's say when she is bare, on the donor's body the pieces that fit it
        OK(d.bare.nipples == 0x768f20fb && d.bare.lower == 0x2dd24e78);                // the game's pairs for 806b7d17, 2d338191
        OK(nipples_of(0x12345678) == anatomy::LUCIA_NIPPLES && nipples_of(0x4a597a36) == 0x1e0360b1 && nipples_of(0x0e906361) == 0xc4f3abea);
        OK(lower_of(0x322b75c7) == 0x0d0f4c0d && !lower_of(0x07d27af3) && !lower_of(0x12345678));
        Row bare; for (const auto& i : native) if (!clothing(i.h)) bare.push_back(i);  // her undressed look, as the game has it
        bare.push_back({anatomy::LUCIA_NIPPLES, 0x44e21c90}); bare.push_back({anatomy::LUCIA_BODY_HAIR, 0x44e21c90});
        const Row w = dress(bare, false, d, s, k, m);
        OK(has(w, 0x768f20fb) && !has(w, anatomy::LUCIA_NIPPLES) && has(w, anatomy::LUCIA_BODY_HAIR) && has(w, 0x2dd24e78));
        OK(std::count_if(w.begin(), w.end(), [](const Item& i) { return nipple(i.h); }) == 1);
        OK(worn(w, d, s, k) && dress(w, false, d, s, k, m) == w);                       // settled
        const Row dressed = dress(native, false, d, s, k, m);                           // in clothes: neither, as the game has it
        OK(std::none_of(dressed.begin(), dressed.end(), [](const Item& i) { return anatomy_piece(i.h); }));
        const Row mine = own(bare, d, s, k, m);                                         // Lucia's own body: her own nipples
        OK(has(mine, anatomy::LUCIA_NIPPLES) && !has(mine, 0x768f20fb) && has(mine, anatomy::LUCIA_BODY_HAIR) && !has(mine, 0x2dd24e78));
        Row top = bare; std::erase_if(top, [](const Item& i) { return body_hair(i.h); });  // bare above only: no vulva
        const Row t = dress(top, false, d, s, k, m); OK(has(t, 0x768f20fb) && !has(t, 0x2dd24e78));
        Donor other = d; other.off.insert(0x768f20fb);                                  // worn under another donor: still hers
        OK(has(dress(bare, false, other, s, k, m), 0x768f20fb));
        Settings dr = s; dr.drop = {0x768f20fb, anatomy::LUCIA_BODY_HAIR, 0x2dd24e78};   // the user's list takes them off
        const Row none = dress(bare, false, d, dr, k, m);
        OK(!has(none, 0x768f20fb) && !has(none, anatomy::LUCIA_BODY_HAIR) && !has(none, 0x2dd24e78) && worn(none, d, dr, k));
    }
    OK(dress({}, false, d, s, k, m).empty());
    OK(dress(native, false, Donor{}, s, k, m).empty());
    {   // her own tattoos stay, a mod's too; hide_tattoos=1 takes the ones the mod knows off
        uint32_t t = 0; for (size_t i = 0; i < std::size(tables::LOOK); ++i) if (tattoo(tables::LOOK_KIND[i])) { t = tables::LOOK[i]; break; }
        Row r = native; r.push_back({t, 0x44e21c90});
        r.push_back({0xbadc0dea, 0x44e21c90});
        const Row w = dress(r, false, d, s, k, m); OK(t && has(w, t) && has(w, 0xbadc0dea) && worn(w, d, s, k));
        Kinds live = k; live.live[0xbadc0dea] = 20;
        Settings hide = s; hide.hide_tattoos = true; const Row off = dress(r, false, d, hide, live, m); OK(!has(off, t) && !has(off, 0xbadc0dea) && !worn(w, d, hide, live) && worn(off, d, hide, live));
        Settings dr = s; dr.drop.insert(0x4f4a1246); OK(!has(dress(native, false, d, dr, k, m), 0x4f4a1246)); OK(has(dress(native, false, d, s, k, m), 0x4f4a1246));
    }
    {   // salon: a new hair colour stays, taking makeup off is respected
        Memory mm = m; Learner L; double t = 0;
        OK(!L.observe(good, 1, t, d, k, mm)); OK(L.observe(good, 1, t += 3, d, k, mm) && mm.look.size() == m.look.size() + 1 && mm.look[18].h == 0x6f409e6e);
        Row dye = good; for (auto& i : dye) if (i.h == 0x42a9a6b5) i.h = 0xde12559e;
        OK(L.trusted(dye, 1, d)); OK(has(dress(dye, true, d, s, k, mm), 0xde12559e) && !has(dress(dye, true, d, s, k, mm), 0x42a9a6b5));
        L.observe(dye, 1, t += 1, d, k, mm); OK(mm.look[1].h == 0x42a9a6b5);          // only tried on so far
        L.observe(dye, 1, t += 3, d, k, mm); OK(mm.look[1].h == 0xde12559e);          // kept
        Row bare = dye; std::erase_if(bare, [](const Item& i) { return i.h == 0xa211f099; });
        L.observe(bare, 1, t += 1, d, k, mm); L.observe(bare, 1, t += 3, d, k, mm); OK(!mm.look.count(15) && mm.look.count(16) && mm.past.count(0xa211f099));
    }
    {   // a try-on that is put back teaches nothing
        Memory mm = m; Learner L; L.observe(good, 1, 0, d, k, mm); L.observe(good, 1, 3, d, k, mm); const Memory first = mm;
        Row dye = good; for (auto& i : dye) if (i.h == 0x42a9a6b5) i.h = 0xde12559e;
        L.observe(dye, 1, 4, d, k, mm); L.observe(good, 1, 5, d, k, mm); L.observe(good, 1, 9, d, k, mm); OK(mm == first && first.look.size() == m.look.size() + 1);
    }
    {   // the disappearing makeup: another outfit or a load brings a copy without it - it comes back, nothing is forgotten
        Memory mm = m; Learner L; L.observe(good, 1, 0, d, k, mm); L.observe(good, 1, 5, d, k, mm); const Memory first = mm;
        Row r = good; std::erase_if(r, [](const Item& i) { return i.h == 0xa211f099 || i.h == 0x18c412d7; });
        OK(!L.trusted(r, 2, d));                                                 // after a load, same clothes
        Row other = r; std::erase_if(other, [](const Item& i) { return i.h == 0xfc7c62c9; });
        OK(!L.trusted(other, 1, d));                                                 // other clothes
        OK(has(dress(other, false, d, s, k, mm), 0xa211f099) && has(dress(other, false, d, s, k, mm), 0x18c412d7));
        L.observe(other, 1, 6, d, k, mm); L.observe(other, 1, 20, d, k, mm); OK(mm == first && first.look.size() == m.look.size() + 1);
        OK(!L.trusted(native, 1, d) && !L.trusted(old, 1, d));
    }
    {   // the memory the mod starts with
        std::ifstream mf(a[3]); Memory start; int kind; unsigned h, v;
        while (std::getline(mf, l)) if (sscanf(l.c_str(), "%d %x:%x", &kind, &h, &v) == 3) { start.look[kind] = {h, v}; OK(kind == 0 || k.of(h) == kind); }
        else if (sscanf(l.c_str(), "past %x", &h) == 1) start.past.insert(h);
        OK(start.look[1].h == 0xa215192a && start.look.size() == 5 && start.past.count(0x42a9a6b5) && start.past.count(0xde12559e) && !start.past.count(0xa215192a));
        const Row w = dress(old, false, d, s, k, start); OK(has(w, 0xa215192a) && !has(w, 0xde12559e));
    }
    {   // a new colour from a salon that puts a cape on her (other clothes): shown at once, learned when it stays, then the old one is old
        Memory mm = m; Learner L; L.observe(good, 1, 0, d, k, mm); L.observe(good, 1, 3, d, k, mm);
        Row cape; for (auto i : good) { if (i.h == 0xfc7c62c9) continue; if (i.h == 0x42a9a6b5) i.h = 0xa215192a; cape.push_back(i); }
        OK(!L.trusted(cape, 1, d)); const Row w = dress(cape, false, d, s, k, mm); OK(has(w, 0xa215192a) && !has(w, 0x42a9a6b5));
        L.observe(w, 1, 4, d, k, mm); L.observe(w, 1, 7, d, k, mm); OK(mm.look[1].h == 0xa215192a && mm.past.count(0x42a9a6b5));
        const Row back = dress(good, false, d, s, k, mm); OK(has(back, 0xa215192a) && !has(back, 0x42a9a6b5));
    }
    {   // the menu picture's stored look: her own body with no head and no face (a corrupted icon) - she gets a whole one
        Row r = native; std::erase_if(r, [](const Item& i) { return i.h == 0x144e6ee3 || i.h == 0x9b098d4e; });
        OK(r.size() + 2 == native.size() && !worn(r, d, s, k));
        const Row w = dress(r, false, d, s, k, m); OK(worn(w, d, s, k) && w == dress(native, false, d, s, k, m) && clothes_of(w) == clothes_of(r));
    }
    {   // in the game: her pieces out of memory - the game's outfit without face and head (a grin under the hair), without
        // legs, or without any body. With her there: whole. Without her: Lucia's own whole body, never half of either.
        std::ifstream pf("tests/broken.txt"); int rows = 0;
        while (std::getline(pf, l)) {
            if (l.empty() || l[0] == '#') continue;
            const Row r = row(l.c_str()); ++rows;
            OK(r.size() > 15 && !worn(r, d, s, k) && !own_whole(r));
            const Row w = dress(r, false, d, s, k, m); OK(worn(w, d, s, k) && has(w, d.face) && clothes_of(w) == clothes_of(r));
            const Row hers = own(r, d, s, k, m); OK(own_whole(hers) && !worn(hers, d, s, k) && clothes_of(hers) == clothes_of(r));
            OK(!has(hers, d.head) && !has(hers, d.upper) && !has(hers, d.lower) && !has(hers, d.face) && !has(hers, 0x0493f95d));
            OK(own(hers, d, s, k, m) == hers && dress(hers, false, d, s, k, m) == dress(r, false, d, s, k, m));  // and back again when she is there
            Row legs = w; std::erase_if(legs, [&](const Item& i) { return i.h == d.lower; });
            OK(!worn(legs, d, s, k) && own_whole(own(legs, d, s, k, m)) && worn(dress(legs, false, d, s, k, m), d, s, k));
        }
        OK(rows == 3 && own_whole(native) && !own_whole(good) && d.face == 0x5404ee86);
        Row faceless = good; std::erase_if(faceless, [&](const Item& i) { return i.h == d.face; }); OK(worn(good, d, s, k) && !worn(faceless, d, s, k));
        Row j = native; j.push_back({0x1ffa54dc, 0x44e21c90}); OK(own(j, d, s, k, m).empty());
    }
    {   // asked for again at once, then twice a second, then every two seconds; slowly under a loading screen
        Hold h; h.ready = true; OK(!h.ask(5, false)); h.lost(10); OK(!h.ready && h.ask(10, false) && !h.ask(10.4, false) && h.ask(10.5, false));
        int asked = 0; for (double t = 11; t < 40; t += 0.05) asked += h.ask(t, false); OK(asked >= 20 && asked <= 28);
        h.lost(50); asked = 0; for (double t = 50; t < 70; t += 0.05) asked += h.ask(t, true); OK(asked >= 9 && asked <= 10);
        h.ready = true; OK(!h.ask(100, false));
    }
    {   // never Jason's, never a child's
        Row j = native; j.push_back({0x1ffa54dc, 0x44e21c90}); OK(dress(j, false, d, s, k, m).empty());
        Row c1 = native; c1.push_back({tables::CHILD[0], 0x44e21c90}); OK(dress(c1, false, d, s, k, m).empty());
        Donor child = d; child.core.push_back({tables::CHILD[0], 0x44e21c90}); OK(!child.check().empty());
        Donor slim = d; std::erase_if(slim.core, [](const Item& i) { return i.h == 0xc0177e17; });  // without her build: Lucia's own shape stays
        OK(brings_shape(d) && !brings_shape(slim) && has(dress(native, false, slim, s, k, m), 0x0493f95d) && has(own(native, slim, s, k, m), 0x0493f95d));
        OK(!has(dress(native, false, d, s, k, m), 0x0493f95d) && !has(dress(native, false, d, s, k, m), 0x2e50b2e8));
    }
    {   // the bucket: the four people of the test bucket, on Lucia in place of the salon woman and back
        std::unordered_set<uint32_t> worn_ever; for (const auto& i : d.core) worn_ever.insert(i.h);
        int whole = 0, seen = 0;
        for (const auto& e : std::filesystem::directory_iterator("tests/data/people")) {
            if (e.path().stem() == "active") continue;
            std::ifstream pf(e.path()); people::Person p = people::read(pf); ++seen;
            OK(people::allowed(p).empty() && !p.name.empty() && p.dofs.size() > 150 && p.items.size() >= 19);
            std::stringstream io; people::write(io, p); const auto q = people::read(io);          // written and read back
            OK(q.name == p.name && q.model == p.model && q.items.size() == p.items.size() && q.dofs.size() == p.dofs.size() && q.marks && !q.layers);
            for (const auto& [id, v] : people::shape(p)) OK(!in(GAME_OWNED, id));                 // fat and muscle stay the game's
            auto fx = people::fit(p, k);
            if (!fx.donor.face)                                                                   // its place is learned in the game
                for (auto& i : p.items) if (!i.place && !people::known_place(i.h) && !in(tables::HEADS, i.h) && !in(tables::BODY_MESHES, i.h) && !clothing(i.h)) { i.place = people::P_FACE; break; }
            fx = people::fit(p, k);
            printf("  %-36s %-40s %zu on, %zu off, %d marks, %d unnamed layers\n", p.name.c_str(), fx.no.empty() ? "whole look" : fx.no.c_str(), fx.donor.core.size(), fx.left.size(), fx.marks, fx.layers);
            if (!fx.no.empty()) continue;
            ++whole;
            for (const auto& i : fx.donor.core) {                                                 // nothing but body and skin
                const int kind = k.of(i.h); OK(!clothing(i.h) && !tattoo(kind) && !(kind >= 0 && kind <= 7) && !(kind >= 11 && kind <= 33) && kind != 50);
            }
            Donor dn = fx.donor; for (const auto& i : dn.core) worn_ever.insert(i.h);
            people::take_off_others(dn, worn_ever, d.off);
            const Row was = dress(good, false, d, s, k, m), now2 = dress(was, false, dn, s, k, m);
            OK(worn(now2, dn, s, k) && clothes_of(now2) == clothes_of(was) && !has(now2, d.head) && !has(now2, d.face));
            for (const auto& i : d.core) if (!has(dn.core, i.h)) OK(!has(now2, i.h));              // nothing of the salon woman stays
            for (const auto& [kind, i] : m.look) OK(has(now2, i.h));                              // the game's hair and makeup do
            OK(dress(now2, false, dn, s, k, m) == now2);
            Donor b = d; people::take_off_others(b, worn_ever, d.off);
            const Row back = dress(now2, false, b, s, k, m); OK(worn(back, b, s, k) && !has(back, dn.head) && !has(back, dn.face));
            for (const auto& i : dn.core) if (!has(d.core, i.h) && !has(LUCIA_BODY, i.h)) OK(!has(back, i.h));
        }
        OK(seen == 4 && whole >= 3);
    }
    {   // who is refused: a child's piece, a man, somebody unknown, too small, no head that says adult; and what stays off
        std::ifstream pf("tests/data/people/8d09b19ac63a62be-1.txt"); const people::Person taco = people::read(pf);
        people::Person p = taco; p.items.push_back({tables::CHILD[0], people::BASE, 0}); OK(!people::allowed(p).empty() && !people::fit(p, k).donor.ready());
        p = taco; p.model = 0x1234567890abcdefull; OK(!people::allowed(p).empty());  // not known by name, and the game did not say "a woman"
        p.female = true; OK(people::allowed(p).empty());                              // ... and when it did: anybody of the game can be saved
        { std::stringstream f; people::write(f, p); OK(people::read(f).female); }
        p.stature = 1.1f; OK(!people::allowed(p).empty());                            // but nobody of a child's size
        p = taco; p.female = true; p.items.push_back({tables::CHILD[0], people::BASE, 0}); OK(!people::allowed(p).empty());
        for (const uint64_t kid : tables::CHILD_MODELS) { p = taco; p.female = true; p.model = kid; OK(!people::allowed(p).empty()); }
        for (const uint64_t kid : {0x0C35475BA077197Dull, 0x180F4A1FCBA671D1ull, 0x4139E30AF99494B2ull, 0xFF2C0BAFF73F3582ull}) { p = taco; p.model = kid; OK(!people::allowed(p).empty()); }
        p = taco; p.stature = 1.1f; OK(!people::allowed(p).empty()); p.stature = 0; OK(!people::allowed(p).empty()); p.stature = NAN; OK(!people::allowed(p).empty());
        p = taco; p.items.clear(); OK(!people::allowed(p).empty());
        OK(people::woman(0x8d09b19ac63a62beull) && !people::woman(0) && !people::woman(~0ull));
        p = taco; std::erase_if(p.items, [](const auto& i) { return in(tables::BODY_MESHES, i.h) && !in(tables::UPPER, i.h); });
        OK(people::allowed(p).empty() && !people::fit(p, k).no.empty());                          // no legs: her proportions only
        {   // a head no list has: it is the head by the place it goes to; without a place nobody can tell
            p = taco; uint32_t was = 0;
            for (auto& i : p.items) if (i.place == people::P_HEAD) was = i.h, i.h = 0xbadc0de9;
            auto f0 = people::fit(p, k); OK(was && !in(tables::HEADS, 0xbadc0de9) && f0.no.empty() && f0.donor.head == 0xbadc0de9 && f0.donor.ready());
            for (auto& i : p.items) if (i.h == 0xbadc0de9) i.place = 0;
            f0 = people::fit(p, k); OK(!f0.no.empty() && f0.no.find("No head piece") == 0);
            p = taco; f0 = people::fit(p, k); OK(f0.no.empty() && f0.donor.head == was && f0.donor.at_head == was);
        }
        p = taco; p.items.push_back({0xbadc0de1, people::BASE, 0x12345678});                       // a name tag or anything else nobody knows
        p.items.push_back({0xbadc0de2, people::BASE, 0x1b2ae76c}); p.items.push_back({0xbadc0de3, people::BASE, 0xeb4099ee});  // a piercing, a tattoo
        p.items.push_back({0xbadc0de4, people::BASE, 0x9dcafaca}); p.items.push_back({0xbadc0de5, people::BASE, 0});           // moles; a place not known
        auto f1 = people::fit(p, k); OK(f1.no.empty() && f1.marks == 1 && f1.layers == 1);
        {   // her build: only when it is asked for, and written only when it is on
            people::Person q = taco;
            std::erase_if(q.items, [](const auto& i) { return people::build_place(i.place ? i.place : people::known_place(i.h)); });
            OK(!people::has_build(q));
            const auto plain = people::fit(q, k).donor.core;
            for (const uint32_t h : {0x4f4dfe20u, 0x715e8f1fu, 0xba26c63bu, 0xca9a0cefu}) q.items.push_back({h, people::BASE, 0});  // all over, butt, calves, thighs
            OK(people::has_build(q) && !q.build && people::fit(q, k, true).donor.core.size() == plain.size() + 4 && people::fit(q, k, false).donor.core == plain && people::fit(q, k, false).left.size() == people::fit(q, k, true).left.size() + 4);
            OK(people::build_place(people::P_BUILD) && !people::build_place(people::P_HEAD) && !people::build_place(people::P_UPPER) && !people::build_place(0) && !people::build_place(0x7bea1930) && !people::build_place(0xe740422f));  // (breasts and the like are proportions)
            std::ostringstream o; people::write(o, q); OK(o.str().find("build") == std::string::npos);
            q.build = true; std::ostringstream o2; people::write(o2, q); std::istringstream in2(o2.str()); OK(people::read(in2).build);
        }
        OK(!has(f1.donor.core, 0xbadc0de1) && !has(f1.donor.core, 0xbadc0de2) && !has(f1.donor.core, 0xbadc0de3) && has(f1.donor.core, 0xbadc0de4) && !has(f1.donor.core, 0xbadc0de5));
        {   // body skin normal variants keep the same tone (and so the head still matches): classic, toned, heavy
            people::Person q = taco;
            for (auto& i : q.items) {
                const uint32_t place = i.place ? i.place : people::known_place(i.h);
                if (place == people::P_UPPER) i.h = 0x499da9b2;
                else if (place == people::P_LOWER) i.h = 0x09a9d095;
            }
            OK(has(people::fit(q, k).donor.core, 0x499da9b2) && has(people::fit(q, k).donor.core, 0x09a9d095));
            const auto d1 = people::fit(q, k, true, 1).donor;
            OK(d1.upper == 0x6675a3a8 && d1.lower == 0x06bed6f8 && d1.bare.nipples == 0xc13281a0 && d1.bare.lower == 0xd292a2e0);
            const auto d2 = people::fit(q, k, true, 2).donor;
            OK(d2.upper == 0xd1478b4f && d2.lower == 0x88eb74e6 && d2.bare.nipples == 0xc13281a0 && d2.bare.lower == 0xd292a2e0);
            OK(people::fit(q, k, true, 3).donor.upper == 0x499da9b2 && people::fit(q, k, true, 3).donor.lower == 0x09a9d095);
        }
        {   // somebody else's tattoos never come across: at any place of a tattoo, whatever the user or an old file switched on
            people::Person q = p; q.layers = true; uint32_t h = 0xbadc1000; int over = 0;
            for (const uint32_t at : TATTOO_PLACES) q.items.push_back({++h, people::BASE, at}), q.extra.insert(h);
            q.extra.insert(0xbadc0de1);
            const auto f2 = people::fit(q, k); OK(f2.no.empty() && has(f2.donor.core, 0xbadc0de1));
            for (const auto& i : f2.donor.core) over += i.h > 0xbadc1000 && i.h <= h;
            OK(over == 0 && h == 0xbadc1000 + std::size(TATTOO_PLACES));
            for (const auto& i : people::other_layers(q, k)) OK(!tattoo_place(i.place));
        }
        p.marks = false, p.layers = true; f1 = people::fit(p, k);
        OK(has(f1.donor.core, 0xbadc0de1) && !has(f1.donor.core, 0xbadc0de2) && !has(f1.donor.core, 0xbadc0de3) && !has(f1.donor.core, 0xbadc0de4) && !has(f1.donor.core, 0xbadc0de5));
        std::map<uint32_t, float> own; people::slide(own, people::SLIDERS[0], -0.3f); OK(own[0x377b0101] == 0 && std::fabs(own[0x48f90678] - 0.3f) < 1e-5f && std::fabs(people::slider_of(own, people::SLIDERS[0]) + 0.3f) < 1e-5f);
        people::slide(own, people::SLIDERS[0], 5.f); OK(own[0x377b0101] == 1 && own[0x48f90678] == 0);
        OK(people::clean_name("  a\nb\x80 c  ") == "ab c");
    }
    {   // her lipstick and brow colour lie under the game's own
        Donor u = d; u.under = {0xe3acef9d, 0x776b20b8}; const Row w = dress(good, false, u, s, k, m);
        size_t lip = 99, hair = 0; for (size_t i = 0; i < w.size(); ++i) { if (w[i].h == 0xe3acef9d) lip = i; if (w[i].h == 0x302a68d6) hair = i; }
        OK(lip < hair && worn(w, u, s, k) && dress(w, false, u, s, k, m) == w);
    }
    {   // her brows and lashes are the game's (0.7.3: the natural ones were stripped and the donor's left off - no eyebrows)
        const uint32_t FOUR[] = {0x2e50b2e8, 0x5305781b, 0x776b20b8, 0x72c83830};
        const auto all4 = [&](const Row& r) { return std::all_of(std::begin(FOUR), std::end(FOUR), [&](uint32_t h) { return has(r, h); }); };
        const auto none4 = [&](const Row& r) { return std::none_of(std::begin(FOUR), std::end(FOUR), [&](uint32_t h) { return has(r, h); }); };
        OK(place_of(0x8ee41e40) == 0x83a664e7 && place_of(0xdc8c5595) == 0x83a664e7 && place_of(0x0a2d00a2) == 0xbc5d1108 && face_hair(0x8ee41e40) && !face_hair(0xe061fc53));
        const Memory none;
        // the salon's preview as a log has it: our last outfit with her natural four put back on it ...
        Row a = row("302a68d6 a215192a 6f409e6e 2e50b2e8 5305781b 776b20b8 72c83830 22a15897");
        for (const auto& i : d.core) if (!has(a, i.h)) a.push_back(i);
        const Row wa = dress(a, false, d, s, k, none);
        OK(all4(wa) && !has(wa, 0x8ee41e40) && worn(wa, d, s, k) && dress(wa, false, d, s, k, none) == wa && !has(wa, 0x22a15897) && wa.size() == a.size() - 2);  // (the salon woman's build stands in for Lucia's shape)
        // ... or with a made-up pair in their place: nothing natural comes back, and no lashes of the donor's under them
        Row b = row("302a68d6 a215192a 6f409e6e a211f099 18c412d7 22a15897");
        for (const auto& i : d.core) if (!has(b, i.h) && !has(FOUR, i.h)) b.push_back(i);
        const Row wb = dress(b, true, d, s, k, none);
        OK(none4(wb) && !has(wb, 0x8ee41e40) && has(wb, 0xa211f099) && has(wb, 0x18c412d7) && worn(wb, d, s, k) && dress(wb, true, d, s, k, none) == wb);
        // a made-up pair she is remembered with goes over a row that has the natural four, and stands in for them
        Memory both; both.look = {{15, {0xa211f099, 0x44e21c90}}, {16, {0x18c412d7, 0x44e21c90}}};
        const Row wc = dress(a, false, d, s, k, both);
        OK(none4(wc) && has(wc, 0xa211f099) && has(wc, 0x18c412d7));
        // half a pair is not brought back over her natural ones (two pairs of eyebrows), and takes nothing away where the game has it
        Memory half; half.look = {{15, {0xa211f099, 0x44e21c90}}};
        OK(all4(dress(a, false, d, s, k, half)) && !has(dress(a, false, d, s, k, half), 0xa211f099));
        Row a3 = a; a3.push_back({0xa211f099, 0x44e21c90});
        OK(all4(dress(a3, true, d, s, k, half)) && has(dress(a3, true, d, s, k, half), 0xa211f099));
        // another woman's brow colour never goes on, and one left on her from before comes off (the old behaviour) - but a
        // brow colour from the game or Leonida Outfitters stays, even when the donor carries one
        Donor o = d; o.core.push_back({0x0a2d00a2, 0x44e21c90});
        Row a2 = a; a2.push_back({0x0a2d00a2, 0x44e21c90});
        OK(has(dress(a2, false, o, s, k, none), 0x0a2d00a2) && all4(dress(a2, false, o, s, k, none)));
        // Lucia's own body (the donor is out of memory): the natural four as the game has them, not twice
        const Row wo = own(a, d, s, k, none);
        OK(all4(wo) && std::count_if(wo.begin(), wo.end(), [](const Item& i) { return i.h == 0x776b20b8; }) == 1);
    }
    {   // eye and brow colours are the game's own (Leonida Outfitters and the shops): never remembered or put back
        OK(!salon(8) && !salon(10) && !salon(7) && !salon(9));
        Row r = row("302a68d6 a215192a 6f409e6e 2e50b2e8 5305781b 8ee41e40 22a15897");
        for (const auto& i : d.core)
            if (!has(r, i.h))
                r.push_back(i);
        for (auto& i : r) {
            if (i.h == 0x776b20b8) i.h = 0xbadc0e11;  // a mod's brow colour, not in the tables
            if (i.h == 0x72c83830) i.h = 0xbadc0e12;  // its eye (contact lens) colour
        }
        Memory mm = m; mm.look[8] = {0x55d37bfc, 0x44e21c90}; mm.look[10] = {0x1aa4451f, 0x44e21c90};
        const Row w = dress(r, false, d, s, k, mm);
        OK(has(w, 0xbadc0e11) && has(w, 0xbadc0e12) && !has(w, 0x55d37bfc) && !has(w, 0x1aa4451f) && worn(w, d, s, k));
        Kinds lk = k; lk.live[0xbadc0e11] = 8; lk.live[0xbadc0e12] = 10;
        Donor o2 = d; o2.core.push_back({0xbadc0e21, 0x44e21c90}); o2.core.push_back({0xbadc0e22, 0x44e21c90});
        lk.live[0xbadc0e21] = 8; lk.live[0xbadc0e22] = 10;
        const Row wd = dress(r, true, o2, s, lk, mm);
        OK(!has(wd, 0xbadc0e21) && !has(wd, 0xbadc0e22) && has(wd, 0xbadc0e11) && has(wd, 0xbadc0e12));
        Donor o3 = d; o3.off.insert(0xbadc0e11); o3.off.insert(0xbadc0e12);
        const Row wf = dress(r, true, o3, s, lk, mm);
        OK(has(wf, 0xbadc0e11) && has(wf, 0xbadc0e12) && worn(wf, o3, s, lk));
        Learner L; Memory keep = m;
        L.observe(r, 1, 0, d, lk, keep);
        L.observe(r, 1, 4, d, lk, keep);
        OK(!keep.look.count(8) && !keep.look.count(10));
    }
    {   // a mod's eye look (an eye/face piece, place EA24B45E) takes the donor's face piece's place
        Kinds ek = k; ek.eyes.insert(0xbadc0e31); ek.eyes.insert(0xbadc0e32);
        Row r = row("302a68d6 a215192a 6f409e6e 2e50b2e8 5305781b 776b20b8 72c83830 22a15897");
        for (const auto& i : d.core)
            if (!has(r, i.h))
                r.push_back(i);
        r.push_back({0xbadc0e31, 0x44e21c90});  // her chosen eye look, in place of her own eyes
        std::erase_if(r, [&](const Item& i) { return i.h == 0x9b098d4e || i.h == d.face; });
        const Row w = dress(r, false, d, s, ek, m);
        OK(has(w, 0xbadc0e31) && !has(w, d.face) && worn(w, d, s, ek) && dress(w, true, d, s, ek, m) == w);
        Donor prev = d; prev.off.insert(0xbadc0e31);  // an earlier donor's eyes: not the chosen look
        const Row wp = dress(r, false, prev, s, ek, m);
        OK(!has(wp, 0xbadc0e31) && has(wp, d.face));
    }
    {   // nails and toenails are two kinds: both remembered, recalled and learned apart
        Kinds nk = k;
        const uint32_t hand = 0x0ab343c7, toe = 0x3817d577;
        nk.live[hand] = 18; nk.live[toe] = 19;
        OK(nk.of(hand) == 18 && nk.of(toe) == 19);
        Memory nm;
        nm.set(18, {hand, 0x44e21c90});
        nm.set(19, {toe, 0x44e21c90});
        Row base = native;
        std::erase_if(base, [&](const Item& i) { return nk.of(i.h) == 18 || nk.of(i.h) == 19; });
        Row r = base; r.push_back({hand, 0x44e21c90}); r.push_back({toe, 0x44e21c90});
        const Row w = dress(r, false, d, s, nk, nm);
        OK(has(w, hand) && has(w, toe) && dress(w, false, d, s, nk, nm) == w);
        const Row recalled = dress(base, false, d, s, nk, nm);
        OK(has(recalled, hand) && has(recalled, toe));
        const auto looks = Learner::looks(r, d, nk);
        OK(looks.count(18) && looks.count(19) && looks.at(18).h == hand && looks.at(19).h == toe);
    }
    {   // Leonida Outfitters' extra wearables are clothes too, though no table has them: kept last, with their style
        Kinds kd = k;
        const Item glasses{0x75eb6ec1, 0xebfd59b5}, pants{0x6f37354a, 0x0ca9532a}, hoodie{0xe89f6fa7, 0xd859b1dc};
        OK(!rule::clothing(glasses.h) && !rule::clothing(pants.h) && rule::clothing(hoodie.h));
        kd.clothes.insert({glasses.h, pants.h});
        OK(kd.clothing(glasses.h) && kd.clothing(pants.h) && kd.clothing(hoodie.h));
        Row r = good; r.push_back(glasses); r.push_back(pants); r.push_back(hoodie);
        const Row w = dress(r, true, d, s, kd, m);
        const auto item = [&](uint32_t h) { auto it = std::find_if(w.begin(), w.end(), [&](const Item& i) { return i.h == h; }); return it == w.end() ? Item{} : *it; };
        OK(item(glasses.h) == glasses && item(pants.h) == pants && item(hoodie.h) == hoodie);
        const auto body = std::find_if(w.begin(), w.end(), [&](const Item& i) { return i.h == d.lower; }) - w.begin();
        for (size_t i = 0; i < w.size(); ++i)
            if (kd.clothing(w[i].h)) OK(static_cast<int>(i) > body);
        OK(clothes_of(w, kd).size() == clothes_of(w).size() + 2 && has(clothes_of(w, kd), glasses.h) && has(clothes_of(w, kd), pants.h));
        // a repeated item hash keeps the game's later variant, not the first
        Row dup = good;
        dup.push_back({glasses.h, 0x026594cd});
        dup.push_back(glasses);
        dup.push_back({glasses.h, 0x026594cd});
        dup.push_back(glasses);
        const Row wd = dress(dup, true, d, s, kd, m);
        const auto found = std::find_if(wd.begin(), wd.end(), [&](const Item& i) { return i.h == glasses.h; });
        OK(std::count_if(wd.begin(), wd.end(), [&](const Item& i) { return i.h == glasses.h; }) == 1 && found != wd.end() && *found == glasses);
        // who saves her: a clothing piece outside the static tables is no other layer, and comes across as clothing
        people::Person p;
        p.items.push_back({glasses.h, people::BASE, 0});
        OK(people::kind_of(p.items.back(), people::P_HEAD, kd) == 3 && !people::other_layer(p.items.back(), kd, p));
        // the learner's remembered clothes use the same live wearables as the game row: trusted must compare them with it
        Memory lm = m; Learner L; Row g = good; g.push_back(glasses);
        L.observe(g, 1, 0, d, kd, lm); L.observe(g, 1, 3, d, kd, lm);
        OK(L.trusted(g, 1, d, kd));
    }
    printf("%d checks, %d failed\n", n, bad);
    return bad ? 1 : 0;
}
