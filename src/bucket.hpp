// The bucket: people saved from the game, and the one Lucia looks like now. Included inside soulswapper.cpp's namespace, on the
// tick only. Files: people\*.txt (one each), people\active.txt (who is on), people\worn.txt (every piece that ever was).
// None of it is in the game's saves, so every save shares it.
// SPDX-License-Identifier: GPL-3.0-or-later

constexpr uint32_t PLAIN_HEAD = 0x144e6ee3;
std::vector<people::Person> g_people;  // [0]: the salon woman of donor.txt, [1]: Lucia herself
rule::Donor g_salon, g_lucia_own;      // ... as donor.txt has the one, and the game the other
std::string g_look = "salon", g_shape_of = "salon";  // whose look, whose proportions (Person::file)
std::string g_marks_of, g_tints_of;                  // whose freckles, whose tan and flush; empty: nobody's
std::unordered_set<uint32_t> g_worn_ever;
std::string g_say;  // for the menu and the short notices
double g_say_until = 0;
void say(const std::string& s, double seconds = 6)
{
    g_say = s, g_say_until = g_now + seconds;
    logf("menu: %s", s.c_str());
}
fs::path people_dir() { return g_dir / L"people"; }
people::Person* person(const std::string& file)
{
    for (auto& p : g_people)
        if (p.file == file)
            return &p;
    return nullptr;
}
bool write_file(const fs::path& to, const std::function<void(std::ostream&)>& body)
{
    std::error_code ec;
    fs::create_directories(to.parent_path(), ec);
    fs::path tmp = to;
    tmp += L".tmp";
    {
        std::ofstream f(tmp, std::ios::trunc);
        body(f);
        if (!f.flush())
            return false;
    }
    return MoveFileExW(tmp.c_str(), to.c_str(), MOVEFILE_REPLACE_EXISTING) != 0;
}
bool save_person(const people::Person& p)
{
    if (write_file(people_dir() / (p.file + ".txt"), [&](std::ostream& f) { people::write(f, p); }))
        return true;
    say("Could not write " + p.name + "'s file.");
    return false;
}
// ---- The bikini outfits the user saved (bikinis.txt). The first is the black one and is not in the file.
void suit_use(int at)
{
    g_suit_at = std::clamp(at, 0, static_cast<int>(g_suits.size()) - 1);
    g_suit = g_suits[g_suit_at].suit, g_suit_with = g_suits[g_suit_at].with;
}
void suits_write()
{
    write_file(g_dir / L"bikinis.txt", [](std::ostream& f) {
        char b[40];
        f << "# The outfits \"Show her in a bikini\" can put on her: a name, what covers her (suit) and what goes with it (with).\n";
        for (size_t k = 1; k < g_suits.size(); ++k) {
            f << "bikini " << g_suits[k].name << "\n";
            for (const Row* r : {&g_suits[k].suit, &g_suits[k].with})
                for (const auto& i : *r)
                    snprintf(b, sizeof b, "%s %08x:%08x\n", r == &g_suits[k].suit ? "suit" : "with", i.h, i.v), f << b;
        }
    });
}
// ---- The eye colours the user saved and named (eyes.txt)
struct EyeColour {
    std::string name;
    int rgb;
};
std::vector<EyeColour> g_eye_colours;
void eyes_write()
{
    write_file(g_dir / L"eyes.txt", [](std::ostream& f) {
        char b[16];
        f << "# The eye colours saved in the menu: a colour and its name.\n";
        for (const auto& e : g_eye_colours)
            snprintf(b, sizeof b, "eye %06X ", e.rgb), f << b << e.name << "\n";
    });
}
void eyes_read()
{
    g_eye_colours.clear();
    std::string l;
    unsigned h = 0;
    if (std::ifstream f(g_dir / L"eyes.txt"); f)
        while (std::getline(f, l) && g_eye_colours.size() < 40)
            if (l.size() > 11 && sscanf(l.c_str(), "eye %6x", &h) == 1)
                if (const std::string n = people::clean_name(l.substr(11)); !n.empty())
                    g_eye_colours.push_back({n, static_cast<int>(h & 0xffffff)});
}
void suits_read()
{
    g_suits.assign(1, Suit{"The black bikini", BLACK_BIKINI, {}});
    std::string l;
    if (std::ifstream f(g_dir / L"bikinis.txt"); f)
        while (std::getline(f, l) && g_suits.size() < 40) {
            Item i;
            if (l.rfind("bikini ", 0) == 0)
                g_suits.push_back({people::clean_name(l.substr(7)), {}, {}});
            else if (g_suits.size() > 1 && sscanf(l.c_str(), "suit %x:%x", &i.h, &i.v) == 2 && g_suits.back().suit.size() < 20)
                g_suits.back().suit.push_back(i);
            else if (g_suits.size() > 1 && sscanf(l.c_str(), "with %x:%x", &i.h, &i.v) == 2 && g_suits.back().with.size() < 20)
                g_suits.back().with.push_back(i);
        }
    std::erase_if(g_suits, [](const Suit& s) { return s.name.empty(); });
    if (g_suits.empty() || g_suits[0].suit != BLACK_BIKINI)
        g_suits.insert(g_suits.begin(), Suit{"The black bikini", BLACK_BIKINI, {}});
}
int suit_named(const std::string& name)
{
    for (size_t k = 0; k < g_suits.size(); ++k)
        if (g_suits[k].name == name)
            return static_cast<int>(k);
    return -1;
}
std::string suit_new_name()
{
    for (int n = 1;; ++n)
        if (const std::string s = "Bikini " + std::to_string(n); suit_named(s) < 0)
            return s;
}

// ---- What she is set to: active.txt holds it between sessions, a saved character holds a copy of it
std::map<uint32_t, float> g_sliders;  // the user's body sliders: over whoever's proportions are on. One set, not one per person.
struct CopyWhat {  // of 0.6.0 and 0.6.1: one set of switches for everybody. Only read, to carry old files over.
    bool look = true, shape = true, marks = true, tints = true;
} g_old;
void settings_out(std::ostream& f)
{
    char b[48] = "none";
    if (iris::want >= 0)
        snprintf(b, sizeof b, "%06X", iris::want);
    f << "look " << g_look << "\nshape " << g_shape_of << "\nmarksof " << (g_marks_of.empty() ? "none" : g_marks_of) << "\ntintsof " << (g_tints_of.empty() ? "none" : g_tints_of) << "\neyes " << b << "\nskin " << skin::g_amount[0] << " " << skin::g_amount[1] << " " << skin::g_amount[2] << "\ncolour "
      << skin::g_amount[skin::TONE] << " " << skin::g_amount[skin::WARM] << "\nlayers " << skin::g_amount[skin::FLUSH] << " " << skin::g_amount[skin::SPOTS] << "\ncold " << skin::g_amount[skin::COLD] << "\nhue " << skin::g_amount[skin::HUE] << "\n";
    for (int k = 0; k < skin::PICKS; ++k)
        for (int z = 0; z < 3; ++z)
            snprintf(b, sizeof b, "pick %d %d %08x\n", k, z, skin::g_pick[k][z].load()), f << b;
    f << "bikini " << (g_bikini_on ? 1 : 0) << "\nsuitname " << g_suits[g_suit_at].name << "\n";
    for (int i = 0; i < jiggle::N; ++i)
        f << "jiggle " << i << " " << jiggle::g_amount[i].load() << "\n";
    for (const auto& [id, v] : g_sliders)
        snprintf(b, sizeof b, "slider %08x %.4f\n", id, v), f << b;
}
// Everything of it back to nothing (who she looks like is the caller's).
void settings_clear()
{
    for (int k = 0; k < skin::PICKS; ++k)
        for (int z = 0; z < 3; ++z)
            skin::pick(k, z, 0);
    for (int w = 0; w < skin::COUNT; ++w)
        skin::set(w, 0);
    skin::tan_shape(0);
    for (int i = 0; i < jiggle::N; ++i)
        jiggle::set(i, jiggle::DEF[i]);
    g_sliders.clear(), g_old = {}, g_marks_of.clear(), g_tints_of.clear();
}
// One line of it; look and shape are the caller's. False: not one of these.
bool settings_in(const std::string& l)
{
    unsigned h = 0;
    int k[4] = {};
    float x = 0;
    if (l.rfind("eyes ", 0) == 0)
        iris::wish(sscanf(l.c_str(), "eyes %6x", &h) == 1 && l.find("none") == std::string::npos ? static_cast<int>(h & 0xffffff) : -1);
    else if (sscanf(l.c_str(), "bikini %d", &k[0]) == 1)
        g_bikini_on = k[0] == 1;
    else if (l.rfind("suitname ", 0) == 0) {
        if (const int at = suit_named(people::clean_name(l.substr(9))); at >= 0)
            suit_use(at);
    } else if (sscanf(l.c_str(), "colour %d %d", &k[0], &k[1]) == 2)
        skin::set(skin::TONE, k[0]), skin::set(skin::WARM, k[1]);
    else if (sscanf(l.c_str(), "tone %d %d", &k[0], &k[1]) == 2)  // of 0.5.0: its first number was the one that turned her blue
        skin::set(skin::WARM, k[1]);
    else if (sscanf(l.c_str(), "copy %d %d %d %d", &k[0], &k[1], &k[2], &k[3]) == 4)
        g_old = {k[0] != 0, k[1] != 0, k[2] != 0, k[3] != 0};
    else if (sscanf(l.c_str(), "marks %d", &k[0]) == 1)  // of a 0.5.0 character
        g_old.marks = k[0] != 0;
    else if (sscanf(l.c_str(), "slider %x %f", &h, &x) == 2) {
        if (h && std::isfinite(x) && std::fabs(x) <= 2.f && g_sliders.size() < 200)
            g_sliders[h] = x;
    }
    else if (sscanf(l.c_str(), "cold %d", &k[0]) == 1)
        skin::set(skin::COLD, k[0]);
    else if (sscanf(l.c_str(), "hue %d", &k[0]) == 1)
        skin::set(skin::HUE, k[0]);
    else if (sscanf(l.c_str(), "layers %d %d", &k[0], &k[1]) == 2)
        skin::set(skin::FLUSH, k[0]), skin::set(skin::SPOTS, k[1]);
    else if (sscanf(l.c_str(), "pick %d %d %x", &k[0], &k[1], &h) == 3)
        skin::pick(k[0], k[1], h);
    else if (sscanf(l.c_str(), "tanshape %d", &k[0]) == 1)  // of 0.4.0
        skin::tan_shape(k[0] - 1);
    else if (sscanf(l.c_str(), "skin %d %d %d", &k[0], &k[1], &k[2]) == 3)
        for (int w = 0; w < 3; ++w)
            skin::set(w, k[w]);
    else if (sscanf(l.c_str(), "jiggle %d %d", &k[0], &k[1]) == 2)
        jiggle::set(k[0], k[1]);
    else
        return false;
    return true;
}
std::string g_character;  // the saved character she was last made from, or saved as
void save_active()
{
    write_file(people_dir() / L"active.txt", [](std::ostream& f) {
        if (!g_character.empty())
            f << "character " << g_character << "\n";
        f << "# Who Lucia looks like, whose proportions she has, her eye colour (none: the person's own), stretch marks, cellulite and\n# tan lines (0 to 100), skin colour and redness (-100 to 100), sunburn and freckles, the skin layers chosen, the bikini\n";
        settings_out(f);
    });
}
// What is written on her: the person's proportions with the user's sliders over them. A control that is no longer in either
// goes back to what the game had there.
void set_shape()
{
    const people::Person* p = person(g_shape_of);
    if (!p)
        return;
    std::map<uint32_t, float> shape;
    for (const auto& [id, v] : people::shape(*p))
        shape[id] = v;
    g_mine.clear();
    if (p->builtin && !p->plain)
        for (const auto& [id, v] : g_cfg.sliders)
            shape[id] = v, g_mine.insert(id);
    for (const auto& [id, v] : g_sliders)
        shape[id] = v, g_mine.insert(id);
    for (const auto& [id, v] : g_shape)
        if (!shape.count(id))
            g_back_to.insert(id);
    for (const auto& [id, v] : shape)
        g_back_to.erase(id);
    g_shape = shape;
    for (auto& x : g_peds)
        x.fights.clear(), x.let_go.clear(), x.shape_at = 0;
}
// Another donor from here on. What was made of the old one is never handed out again, and her pieces come off with the next look.
void use_donor(rule::Donor d, uint32_t kit)
{
    for (auto& [id, o] : g_outs)
        if (g_donor.head && rule::has(o.want, g_donor.head))
            out_stale(id);
    const size_t before = g_worn_ever.size();
    const bool plain = d.head == PLAIN_HEAD;
    if (!plain)
        for (const auto& i : d.core)
            g_worn_ever.insert(i.h);
    people::take_off_others(d, g_worn_ever, g_salon.off);
    g_donor = d, g_kit = kit, g_plain = plain;
    skin::body(d.head, d.upper, d.lower);
    if (g_worn_ever.size() != before)
        write_file(people_dir() / L"worn.txt", [](std::ostream& f) {
            f << "# Every body piece the mod ever put on Lucia: taken off again when she looks like somebody else.\n";
            char b[16];
            for (const uint32_t h : g_worn_ever)
                snprintf(b, sizeof b, "%08x\n", h), f << b;
        });
    g_learner.forget();
    g_refused.clear();
    for (auto& p : g_peds)
        p.on = p.pend = -1, p.tries = 0, p.ours = false, p.tried.clear();
    ++g_rev;
    g_look_now.store(true);
}
rule::Donor donor_of(const people::Person& p, std::string* no = nullptr)
{
    if (p.builtin)
        return p.plain ? g_lucia_own : g_salon;
    people::Person q = p;
    q.marks = g_marks_of == p.file;  // her freckle pieces go on only with her own head and body
    const auto f = people::fit(q, g_kinds);
    if (no)
        *no = f.no;
    return f.no.empty() ? f.donor : rule::Donor{};
}
// The complexion of the person whose look is on: their own tans and flushes go on with it, and their freckles, each by
// its switch.
// A woman's tans, flushes and freckles into the menu's pickers, where they can be turned down or swapped: from what the
// game was seen to put on her, and from the pieces of hers that carry such a layer. A sort she has none of is turned off.
void bring_skin(const people::Person& p, bool marks, bool tints, bool only_hers = false)
{
    struct Got {
        uint32_t id[3] = {};
        int pct = 0;
    } got[skin::PICKS];
    const auto take = [&](uint32_t id, int pct) {
        int zone = 0;
        const int k = skin::listed(id, &zone);
        if (k < 0)
            return;
        if (!got[k].id[zone])
            got[k].id[zone] = id;
        got[k].pct = std::max(got[k].pct, std::clamp(pct, 1, 100));
    };
    if (!p.plain) {
        for (const auto& t : p.skin)
            take(t.id, t.pct);
        for (const auto& i : p.items)
            if (const uint32_t l = skin_tables::carried_by(i.h))
                take(l, 100);
    }
    for (int k = 0; k < skin::PICKS; ++k) {
        if (!(k == skin::PICK_SPOTS ? marks : tints))
            continue;
        if (got[k].pct)
            for (int z = 0; z < 3; ++z)
                skin::pick(k, z, got[k].id[z]);
        if (got[k].pct || !only_hers)
            skin::set(skin::PICK_WHAT[k], got[k].pct);
    }
}
// Her freckle pieces go on with her own head and body only (and the two built-in looks have none).
bool freckle_pieces(const std::string& marks_of, const std::string& look)
{
    const people::Person* p = person(look);
    return p && !p->builtin && marks_of == look;
}
void wear_skin()
{
    std::vector<skin::Complexion> v;
    const people::Person *m = person(g_marks_of), *t = person(g_tints_of);
    const auto add = [&](const people::Person* p, int only) {  // (what the pickers can show is in the pickers)
        if (p && !p->plain)
            for (const auto& x : p->skin)
                if (skin::listed(x.id) < 0 && !skin::blotch(x.id))  // (a file from before 0.7.6 can hold the blotch)
                    v.push_back({x.id, x.zone, x.pct, only});
    };
    if (m == t)
        add(m, 0);
    else
        add(t, 1), add(m, 2);
    skin::wear(v);
}
// People saved before this was known, or whose skin the game had not put together yet: filled in when it has.
void complexion_tick()
{
    static double next = 0;
    if (g_now < next || g_loading || skin::g_state != skin::State::On)
        return;
    next = g_now + 1;
    for (auto& p : g_people) {
        std::vector<skin::Complexion> v;
        std::string all;
        if (p.plain || p.seen || !skin::complexion_of(p.model, v, &all))
            continue;
        p.seen = true, p.skin.clear();
        for (const auto& c : v)
            p.skin.push_back({c.id, c.zone, c.pct});
        save_person(p);
        logf("people: %s's skin as the game made it (* goes on Lucia):%s", p.file.c_str(), all.c_str());
        if (p.file == g_look) {
            wear_skin();
            if (!v.empty())
                say(p.name + "'s complexion is on Lucia now.");
        }
    }
}
// ---- Saved characters: everything she is set to, under a name (characters/*.txt).
struct Character {
    std::string file, name;
};
std::vector<Character> g_characters;
fs::path characters_dir() { return g_dir / L"characters"; }
void characters_read()
{
    g_characters.clear();
    std::error_code ec;
    for (const auto& e : fs::directory_iterator(characters_dir(), ec)) {
        if (e.path().extension() != L".txt" || g_characters.size() >= 200)
            continue;
        std::ifstream f(e.path());
        std::string l, name;
        while (std::getline(f, l))
            if (l.rfind("name ", 0) == 0)
                name = people::clean_name(l.substr(5));
        if (!name.empty())
            g_characters.push_back({e.path().stem().string(), name});
    }
    std::sort(g_characters.begin(), g_characters.end(), [](const auto& a, const auto& b) { return a.name < b.name; });
}
Character* character(const std::string& file)
{
    for (auto& c : g_characters)
        if (c.file == file)
            return &c;
    return nullptr;
}
std::string character_new_name()
{
    for (int n = 1;; ++n) {
        const std::string s = "Character " + std::to_string(n);
        if (std::none_of(g_characters.begin(), g_characters.end(), [&](const auto& c) { return c.name == s; }))
            return s;
    }
}
// As she is now, under this name. file "": a new one. Returns its file, "" when it could not be written.
std::string character_save(const std::string& name, std::string file = "")
{
    std::error_code ec;
    fs::create_directories(characters_dir(), ec);
    if (file.empty()) {
        if (g_characters.size() >= 200)
            return say("No room for more characters (200)."), "";
        for (int n = 1; n < 1000; ++n)
            if (file = "character-" + std::to_string(n); !character(file) && !fs::exists(characters_dir() / (file + ".txt"), ec))
                break;
    }
    const bool ok = write_file(characters_dir() / (file + ".txt"), [&](std::ostream& f) {
        f << "# A saved character: who Lucia looks like and everything set on her (sliders, skin, eyes, bounce, bikini).\n"
             "# A woman it names who was removed from the bucket is brought back from people\\removed when it is used.\nname "
          << name << "\n";
        settings_out(f);
    });
    if (!ok)
        return say("Could not write the character's file."), "";
    if (Character* c = character(file))
        c->name = name;
    else
        g_characters.push_back({file, name});
    g_character = file;
    std::sort(g_characters.begin(), g_characters.end(), [](const auto& a, const auto& b) { return a.name < b.name; });
    return file;
}
void change_to(const std::string& file);
void set_shape();
struct Change;
void character_use(const std::string& file);
void character_remove(const std::string& file)
{
    std::error_code ec;  // out of the list, not destroyed: characters\removed
    fs::create_directories(characters_dir() / L"removed", ec);
    fs::rename(characters_dir() / (file + ".txt"), characters_dir() / L"removed" / (file + ".txt"), ec);
    std::erase_if(g_characters, [&](const auto& c) { return c.file == file; });
    if (g_character == file)
        g_character.clear(), save_active();
}
void read_people()  // at the start, after donor.txt and body.txt
{
    g_salon = g_donor;
    // what of hers the game's own piece goes over: her lipstick and brow colour
    for (const uint32_t h : {0xe3acef9du, 0x776b20b8u})
        g_salon.under.insert(h);
    std::error_code ec;
    people::Person salon;
    if (std::ifstream f(people_dir() / L"salon.txt"); f)
        salon = people::read(f);
    salon.file = "salon", salon.builtin = true, salon.model = g_salon.model, salon.outfit = 0x3f4d392b, salon.stature = 1.435f;
    salon.items.clear(), salon.dofs = g_body;
    if (salon.name.empty())
        salon.name = "Pearl House Salon woman";
    g_people.assign(1, salon);
    // Lucia herself, as the game dresses her in a fresh game (without her stock tattoo)
    g_lucia_own = {};
    for (const uint32_t h : LUCIA_OWN)
        g_lucia_own.core.push_back({h, 0x44e21c90});
    g_lucia_own.model = 1, g_lucia_own.head = PLAIN_HEAD, g_lucia_own.upper = 0x492eee75, g_lucia_own.lower = 0x07d27af3, g_lucia_own.face = iris::LUCIA_EYE;
    g_lucia_own.under.insert(0x776b20b8);
    people::Person lucia;
    if (std::ifstream f(people_dir() / L"lucia.txt"); f)
        lucia = people::read(f);
    lucia.file = "lucia", lucia.name = "Lucia herself", lucia.builtin = lucia.plain = true, lucia.model = 0, lucia.stature = 1.435f;
    lucia.items.clear(), lucia.dofs.clear(), lucia.skin.clear();
    g_people.push_back(lucia);
    for (fs::directory_iterator it(people_dir(), ec), end; !ec && it != end && g_people.size() < 300; it.increment(ec)) {
        const auto name = it->path().stem().string();
        if (it->path().extension() != L".txt" || name == "salon" || name == "lucia" || name == "active" || name == "worn")
            continue;
        std::ifstream f(it->path());
        people::Person p = people::read(f);
        p.file = name;
        if (const auto why = people::allowed(p); !why.empty()) {
            logf("people: %s.txt left out - %s", name.c_str(), why.c_str());
            continue;
        }
        g_people.push_back(p);
    }
    std::sort(g_people.begin() + 2, g_people.end(), [](const auto& a, const auto& b) { return a.name < b.name; });
    std::string l;
    unsigned h = 0;
    if (std::ifstream f(people_dir() / L"worn.txt"); f)
        while (std::getline(f, l))
            if (sscanf(l.c_str(), "%x", &h) == 1 && h)
                g_worn_ever.insert(h);
    suits_read();
    eyes_read();
    Suit old{"My bikini", {}, {}};  // of 0.4.0: the one outfit active.txt held
    skin::tan_shape(0);
    g_sliders.clear(), g_old = {}, g_marks_of.clear(), g_tints_of.clear();
    bool fresh = false, global = false;  // written by this version; by 0.6: one set of sliders already
    if (std::ifstream f(people_dir() / L"active.txt"); f)
        while (std::getline(f, l)) {
            char w[80] = {};
            Item i;
            if (sscanf(l.c_str(), "look %79s", w) == 1)
                g_look = w;
            else if (sscanf(l.c_str(), "shape %79s", w) == 1)
                g_shape_of = w;
            else if (sscanf(l.c_str(), "marksof %79s", w) == 1)
                g_marks_of = strcmp(w, "none") ? w : "", fresh = true;
            else if (sscanf(l.c_str(), "tintsof %79s", w) == 1)
                g_tints_of = strcmp(w, "none") ? w : "", fresh = true;
            else if (sscanf(l.c_str(), "character %79s", w) == 1)
                g_character = w;
            else if (sscanf(l.c_str(), "suit %x:%x", &i.h, &i.v) == 2)
                old.suit.push_back(i);
            else if (sscanf(l.c_str(), "with %x:%x", &i.h, &i.v) == 2)
                old.with.push_back(i);
            else
                global |= l.rfind("copy ", 0) == 0, settings_in(l);
        }
    if (!old.suit.empty() && old.suit.size() + old.with.size() < 40 && suit_named(old.name) < 0) {
        g_suits.push_back(old);
        suit_use(static_cast<int>(g_suits.size()) - 1);
        suits_write(), save_active();
    }
    characters_read();
    if (!person(g_shape_of))
        g_shape_of = "salon";
    if (!fresh) {
        if (!global) {  // of 0.5.0 and before: sliders and the freckle switch were kept with each person
            if (const people::Person* s = person(g_shape_of))
                g_sliders = s->sliders;
            if (const people::Person* l2 = person(g_look))
                g_old.marks = l2->marks;
        }
        // till 0.6.1 her freckles and her tan were those of whoever she looked like
        g_marks_of = g_old.marks ? g_look : "", g_tints_of = g_old.tints ? g_look : "";
        if (const people::Person* l2 = person(g_look))  // what of hers the pickers can show is in the pickers from now on
            bring_skin(*l2, g_old.marks, g_old.tints, true);
    }
    if (!person(g_marks_of))
        g_marks_of.clear();
    if (!person(g_tints_of))
        g_tints_of.clear();
    std::string no = "not in the folder";
    people::Person* p = person(g_look);
    rule::Donor d = p ? donor_of(*p, &no) : rule::Donor{};
    if (!d.ready()) {
        logf("people: %s cannot be used (%s) - the salon woman", g_look.c_str(), no.c_str());
        g_look = "salon", p = &g_people[0], d = g_salon;
    }
    use_donor(d, p->outfit);
    wear_skin();
    if (!fresh)
        save_active();
    logf("people: %zu in the bucket; look %s, proportions %s, %zu sliders of the user's", g_people.size(), g_look.c_str(), g_shape_of.c_str(), g_sliders.size());
}

// ---- Changing to somebody: their model is loaded first, and she stays as she is till every piece is there
std::vector<uint32_t> outfits_of(uint64_t model, uint32_t first)
{
    std::vector<uint32_t> v;
    const uintptr_t list = reinterpret_cast<uintptr_t (*)(uint64_t)>(g_base + S_PED_OUTFIT_LIST.rva)(model);
    uint32_t n = 0, h = 0;
    uintptr_t data = 0;
    if (!list || !rd(list + 4, n) || !rd(list + 8, data) || !data || n > 1024)
        return v;
    for (uint32_t i = 0; i < n && rd(data + 0x20 * size_t(i), h); ++i)
        h == first ? void(v.insert(v.begin(), h)) : v.push_back(h);
    if (v.size() > 8)
        v.resize(8);
    return v;
}
struct Change {
    bool on = false;
    std::string file;
    std::vector<uint32_t> kits;
    size_t kit = 0;
    uint32_t id = INVALID_MODEL;
    uint16_t word = 0;
    IdOut outfit{};
    double since = 0, kit_since = 0, asked = 0;
    std::string keep_shape;  // whose proportions stay; empty: the new person's go on as well
    // the best so far, when some outfit of theirs does not bring every piece
    bool have = false;
    rule::Donor best;
    size_t best_kit = 0, best_lost = 0;
} g_change;
void change_to(const std::string& file)
{
    const people::Person* p = person(file);
    if (!p)
        return;
    if (!p->builtin)
        if (const auto why = people::allowed(*p); !why.empty())
            return say(why);
    g_change = {};
    if (p->plain) {  // always there: nothing to load
        if (coll_valid(g_hold) && state_is(g_hold, g_hold_look))
            coll_release(g_hold);
        g_hold = NO_COLL, g_model_word = 0, g_hold_next = 0;
        use_donor(g_lucia_own, 0);
        g_have.lost(g_now);
        g_look = g_shape_of = file;
        wear_skin(), set_shape(), save_active(), iris::again(1.0);
        return say("Lucia looks like herself now.");
    }
    g_change.on = true, g_change.file = file, g_change.since = g_now;
    say("Loading " + p->name + "...", 30);
}
bool change_ask()  // for the outfit it is at
{
    auto& c = g_change;
    const people::Person* p = person(c.file);
    c.id = model_id_of(p->model);
    if (c.id == INVALID_MODEL || c.kit >= c.kits.size() || !model_outfit_id(c.id, c.kits[c.kit], c.outfit))
        return false;
    const uint16_t w = request_model_wearing(c.id, c.outfit);
    if (w & MODEL_REQUEST_INDEX_MASK)
        c.word = w;
    c.asked = g_now;
    return true;
}
void change_done(const rule::Donor& d, size_t kit, size_t lost)
{
    auto c = g_change;
    g_change = {};
    people::Person& p = *person(c.file);
    if (!p.builtin && p.outfit != c.kits[kit])
        p.outfit = c.kits[kit];
    // The old request is left alone: it goes with the game's script at the next load, and its number may be another's by now.
    if (coll_valid(g_hold) && state_is(g_hold, g_hold_look))
        coll_release(g_hold);
    g_hold = NO_COLL;
    c.kit = kit;
    model_outfit_id(c.id, c.kits[kit], c.outfit);
    g_model_word = c.word, g_model_id = c.id, g_model_outfit = c.outfit;
    use_donor(d, c.kits[kit]);
    g_have.lost(g_now), g_have.next = g_now + 1, g_hold_next = 0;
    g_look = c.file, g_shape_of = c.keep_shape.empty() ? c.file : c.keep_shape;
    wear_skin();
    set_shape();
    save_active();
    if (!p.builtin)
        save_person(p);
    iris::again(1.0);
    std::string left;
    if (!p.builtin)
        for (const auto& i : people::fit(p, g_kinds).left) {
            char b[12];
            snprintf(b, sizeof b, " %08x", i.h), left += b;
        }
    logf("people: %s with outfit %08x: %zu pieces go on, %zu could not be had; left off:%s", c.file.c_str(), c.kits[kit], d.core.size(), lost, left.c_str());
    say(p.name + " is on Lucia now." + (lost ? " A few skin details could not be loaded." : ""));
}
void change_tick()
{
    auto& c = g_change;
    if (!c.on || g_saving)
        return;
    people::Person* p = person(c.file);
    if (!p)
        return void(g_change = {});
    if (g_loading) {  // the game lets go of everything: asked for anew after it
        c.since = c.kit_since = g_now, c.asked = 0;
        return;
    }
    if (c.kits.empty()) {
        c.kits = outfits_of(p->model, p->outfit);
        if (c.kits.empty()) {
            if (g_now - c.since > 5)
                g_change = {}, say("The game does not know " + p->name + " here.");
            return;
        }
        c.kit_since = g_now;
        change_ask();
        return;
    }
    const auto next = [&](const std::string& why) {
        if (++c.kit < c.kits.size() && g_now - c.since < 25) {
            c.kit_since = g_now;
            change_ask();
            return;
        }
        if (c.have)
            return change_done(c.best, c.best_kit, c.best_lost);
        g_change = {};
        say(why);
    };
    if (c.id == INVALID_MODEL || !model_outfit_loaded(c.id, c.outfit)) {
        if (g_now - c.kit_since > 8)
            next(p->name + " did not load. Lucia stays as she is.");
        else if (g_now - c.asked > 2)
            change_ask();
        return;
    }
    if (g_now - c.kit_since < 0.3)
        return;  // the pieces are listed a moment after the model
    if (!p->builtin)
        for (auto& i : p->items)
            if (!i.place)
                i.place = iris::place_of(i.h);
    std::string no;
    rule::Donor d = donor_of(*p, &no);
    if (!d.ready())
        return next(p->name + ": " + (no.empty() ? "cannot be used." : no));
    size_t lost = 0;
    for (;;) {
        for (const auto& i : d.core)
            tag_allow(i.h, i.v);
        const int bad = refused_raw(d.core.data(), static_cast<uint32_t>(d.core.size()));
        if (bad == -1)
            break;
        const uint32_t h = bad >= 0 ? d.core[bad].h : 0;
        if (bad < 0 || h == d.head || h == d.upper || h == d.lower || h == d.face) {
            if (bad >= 0)
                logf("people: %s: the game does not take %08x with outfit %08x", c.file.c_str(), h, c.kits[c.kit]);
            return next(p->name + ": a part of the body does not go on Lucia. She stays as she is; proportions only works.");
        }
        d.core.erase(d.core.begin() + bad), ++lost;
    }
    if (!lost)
        return change_done(d, c.kit, 0);
    if (!c.have || lost < c.best_lost)
        c.have = true, c.best = d, c.best_kit = c.kit, c.best_lost = lost;
    next("");
}
void use_shape(const std::string& file)
{
    const people::Person* p = person(file);
    if (!p)
        return;
    if (!p->builtin)
        if (const auto why = people::allowed(*p); !why.empty())
            return say(why);
    g_shape_of = file;
    set_shape();
    save_active();
    ++g_rev;
    say(p->name + "'s proportions are on Lucia now.");
}

// What is switched on for this woman comes across; the rest of Lucia stays whoever's it is. So one woman's head and
// body can go with another's proportions, a third's freckles and a fourth's tan.
constexpr const char* BRING_NAMES[4] = {"head and body", "proportions", "freckles", "tan"};
std::string bring_text(const people::Person& p)
{
    std::string t;
    for (int i = 0; i < 4; ++i)
        if (p.bring[i])
            t += (t.empty() ? "" : ", ") + std::string(BRING_NAMES[i]);
    return t.empty() ? "nothing switched on" : t;
}
void put_on(const std::string& file)
{
    const people::Person* p = person(file);
    if (!p)
        return;
    if (!p->builtin)
        if (const auto why = people::allowed(*p); !why.empty())
            return say(why);
    const bool* b = p->bring;
    if (!b[0] && !b[1] && !b[2] && !b[3])
        return say("Nothing of hers is switched on to bring over.");
    const std::string name = p->name, what = bring_text(*p), look = b[0] ? file : g_look;
    const bool pieces = freckle_pieces(g_marks_of, g_look) != freckle_pieces(b[2] ? file : g_marks_of, look);  // do they come or go?
    if (b[1])
        g_shape_of = file, g_sliders.clear();  // the sliders show hers now
    if (b[2])
        g_marks_of = file;
    if (b[3])
        g_tints_of = file;
    bring_skin(*p, b[2], b[3]);
    const std::string shape = g_shape_of;
    if (look != g_look || pieces) {
        change_to(look);
        if (g_change.on) {
            g_change.keep_shape = shape;
            return save_active();
        }
        if (person(shape))  // (Lucia herself goes on at once, with her own proportions)
            g_shape_of = shape;
    } else if (g_change.on)
        g_change.keep_shape = shape;
    wear_skin(), set_shape(), save_active();
    ++g_rev;
    say(name + ": " + what + " brought over.");
}
bool person_back(const std::string& file)
{
    if (person(file))
        return true;
    if (file.empty() || file.find_first_of("\\/.:") != std::string::npos || g_people.size() >= 300)
        return false;
    std::error_code ec;
    const fs::path from = people_dir() / L"removed" / (file + ".txt"), to = people_dir() / (file + ".txt");
    people::Person p;
    {
        std::ifstream f(from);
        if (!f)
            return false;
        p = people::read(f);
    }
    p.file = file;
    if (!people::allowed(p).empty())
        return false;
    fs::rename(from, to, ec);
    if (ec)
        return false;
    g_people.push_back(p);
    std::sort(g_people.begin() + 2, g_people.end(), [](const auto& a, const auto& b) { return a.name < b.name; });
    logf("people: %s is back in the bucket: a saved character uses them", file.c_str());
    return true;
}

// A saved character goes on: its people, its sliders, its skin, eyes, bounce and bikini.
void character_use(const std::string& file)
{
    const Character* c = character(file);
    std::ifstream f(characters_dir() / (file + ".txt"));
    if (!c || !f)
        return say("That character's file is gone.");
    std::vector<std::string> lines;
    std::string l, look, shape, marks_of, tints_of;
    bool sources = false;
    while (std::getline(f, l) && lines.size() < 600) {
        char w[80] = {};
        if (sscanf(l.c_str(), "look %79s", w) == 1)
            look = w;
        else if (sscanf(l.c_str(), "marksof %79s", w) == 1)
            marks_of = strcmp(w, "none") ? w : "", sources = true;
        else if (sscanf(l.c_str(), "tintsof %79s", w) == 1)
            tints_of = strcmp(w, "none") ? w : "", sources = true;
        else if (sscanf(l.c_str(), "shape %79s", w) == 1)
            shape = w;
        else
            lines.push_back(l);
    }
    if (shape.empty())
        shape = look;
    person_back(look), person_back(shape);
    people::Person* lp = person(look);
    people::Person* sp = person(shape);
    if (!lp || !sp)
        return say(c->name + ": " + (lp ? shape : look) + " is no longer in the bucket.");
    for (const people::Person* p : {lp, sp})
        if (!p->builtin)
            if (const auto why = people::allowed(*p); !why.empty())
                return say(c->name + ": " + why);
    const bool pieces = freckle_pieces(g_marks_of, g_look);
    settings_clear();
    for (const auto& x : lines)
        settings_in(x);
    if (!sources)  // a character of before 0.7: her freckles and tan were those of whoever she looked like
        marks_of = g_old.marks ? look : "", tints_of = g_old.tints ? look : "";
    person_back(marks_of), person_back(tints_of);
    g_marks_of = person(marks_of) ? marks_of : "", g_tints_of = person(tints_of) ? tints_of : "";
    g_undies.failed = false, g_character = file;
    if (g_look != lp->file || pieces != freckle_pieces(g_marks_of, lp->file) || g_change.on) {
        change_to(lp->file);
        if (g_change.on)
            g_change.keep_shape = sp->file;
    }
    if (!g_change.on) {
        g_shape_of = sp->file;
        wear_skin(), set_shape();
        ++g_rev;
    }
    save_active();
    g_look_now.store(true);
    if (!g_change.on)
        say(c->name + " is on Lucia now.");
}

// ---- Saving somebody who stands near her
struct Near {
    uintptr_t ped = 0;
    vise::NativeHandle h{};
    uint64_t model = 0;
    float away = 0;
    std::string name;  // empty: nobody
    bool ok = false;   // a woman
    bool listed = false;
} g_near;
constexpr float REACH = 6.f;
int ped_is(vise::NativeHandle h, uint64_t native)  // 1 yes, 0 no, -1: the game gave no answer
{
    vise::NativeCall nc{};
    nc.push_handle(h);
    return call(native, nc) ? (nc.return_bool() ? 1 : 0) : -1;
}
vise::Vec3 coords_of(vise::NativeHandle h)
{
    vise::NativeCall nc{};
    nc.push_handle(h);
    nc.push_bool(true);
    return call(nat::GET_ENTITY_COORDS, nc) ? nc.return_vec3() : vise::Vec3{};
}
// The nearest woman, whoever she is; a man only when no woman is near. Somebody Lucia faces counts as nearer than
// somebody behind her: the user means the one they are looking at.
void look_near()
{
    g_near = {};
    const uintptr_t me = player_ptr();
    if (!me || !is_lucia(me))
        return;
    const auto mine = entity_guid(me);
    if (!exists(mine))
        return;
    const auto c = coords_of(mine);
    vise::NativeCall hd{};
    hd.push_handle(mine);
    const float heading = call(vise::natives::ENTITY::GET_ENTITY_HEADING, hd) ? hd.return_f32() : 0.f, fx = -std::sin(heading), fy = std::cos(heading);
    float best = 0;
    for (const uintptr_t p : live_peds()) {
        uintptr_t arch = 0;
        uint64_t m = 0;
        if (p == me || is_lucia(p) || !rd(p + 0x20, arch) || arch < 0x10000 || !rd(arch + 0x60, m) || !m)
            continue;
        const auto h = entity_guid(p);
        if (!exists(h))
            continue;
        const auto o = coords_of(h);
        const float d = std::sqrt((o.x - c.x) * (o.x - c.x) + (o.y - c.y) * (o.y - c.y) + (o.z - c.z) * (o.z - c.z));
        if (!(d < REACH) || ped_is(h, vise::natives::PED::IS_PED_HUMAN) == 0)  // an animal
            continue;
        const auto* w = people::woman(m);
        const int male = w ? 0 : ped_is(h, vise::natives::PED::IS_PED_MALE);
        const bool woman = male == 0;  // no answer: not taken for one
        if (static bool said = false; male < 0 && !said)
            said = true, logf("people: the game does not say who is a man or a woman here - only women known by name can be saved");
        const float ahead = d > 0.05f ? ((o.x - c.x) * fx + (o.y - c.y) * fy) / d : 1.f, score = d * (1.6f - 0.6f * std::clamp(ahead, 0.f, 1.f));
        if (g_near.ped && (g_near.ok != woman ? g_near.ok : score >= best))
            continue;
        best = score;
        g_near = {p, h, m, d, w ? w->name : woman ? "A woman without a name" : "a man", woman, w != nullptr};
    }
}
struct Grab {
    bool on = false;
    uintptr_t ped = 0;
    vise::NativeHandle h{};
    people::Person p;
    double at = 0;
} g_grab;
std::vector<std::pair<uint32_t, float>> controls_now(uintptr_t ped)
{
    std::vector<std::pair<uint32_t, float>> v;
    if (const uintptr_t s = store_of(ped))
        for (const Dof& d : controls_of(s))
            if (d.has)
                v.emplace_back(d.id, d.value);
    return v;
}
void grab_start()
{
    if (g_grab.on)
        return;
    look_near();
    if (g_near.name.empty())
        return say("Nobody is within 6 metres of Lucia.");
    if (!g_near.ok)
        return say("Only a man is near: only women can be used.");
    const auto n = g_near;
    logf("people: saving the nearest woman: model %016llx, %s, %.1f m away", static_cast<unsigned long long>(n.model), n.listed ? "known by name" : "not known by name", n.away);
    people::Person p;
    p.model = n.model, p.name = people::clean_name(n.listed ? n.name : "Woman"), p.female = true;
    for (const auto& i : capture(n.h))
        p.items.push_back({i.h, i.v, iris::place_of(i.h)});
    uintptr_t arch = 0;
    float frame = 0;
    if (rd(n.ped + 0x20, arch) && rd(arch + 0x1CC, frame) && std::isfinite(frame) && frame >= 0.8f && frame <= 1.25f)
        p.stature = frame * 1.435f;
    if (const auto why = people::allowed(p); !why.empty())
        return say(p.name + ": " + why);
    vise::NativeCall nc{};
    nc.push_handle(n.h);
    if (call(nat::GET_EQUIPPED_OUTFIT_FOR_PED, nc))
        p.outfit = static_cast<uint32_t>(nc.return_u64());
    p.dofs = controls_now(n.ped);
    g_grab = {true, n.ped, n.h, p, g_now + 0.4};
}
void grab_tick()
{
    if (!g_grab.on || g_now < g_grab.at)
        return;
    g_grab.on = false;
    people::Person p = g_grab.p;
    if (ped_live(g_grab.ped) && entity_guid(g_grab.ped) == g_grab.h) {  // what breathes and talks is not shape
        const auto now = controls_now(g_grab.ped);
        const std::map<uint32_t, float> m(now.begin(), now.end());
        std::erase_if(p.dofs, [&](const auto& d) {
            const auto it = m.find(d.first);
            return it != m.end() && std::fabs(it->second - d.second) > 2e-3f;
        });
    }
    const auto body = people::fit(p, g_kinds);
    for (const auto& o : g_people)
        if (o.model == p.model && (o.builtin || people::fit(o, g_kinds).donor.core == body.donor.core))
            return say(o.name + " is in the bucket already.");
    int same = 1;
    for (const auto& o : g_people)
        same += o.name.rfind(p.name, 0) == 0;
    if (same > 1)
        p.name = people::clean_name(p.name.substr(0, 35) + " " + std::to_string(same));
    char b[40];
    for (int i = 1; i < 1000; ++i) {
        snprintf(b, sizeof b, "%016llx-%d", static_cast<unsigned long long>(p.model), i);
        std::error_code ec;
        if (!person(b) && !fs::exists(people_dir() / (std::string(b) + ".txt"), ec))
            break;
    }
    p.file = b;
    if (g_people.size() >= 300)
        return say("The bucket is full (300 people).");
    if (!save_person(p))
        return;
    logf("people: %s = %s, model %016llx, outfit %08x, %zu pieces, %zu controls: %s", p.file.c_str(), p.name.c_str(), static_cast<unsigned long long>(p.model), p.outfit, p.items.size(),
         p.dofs.size(), body.no.empty() ? "whole look" : body.no.c_str());
    g_people.push_back(p);
    std::sort(g_people.begin() + 2, g_people.end(), [](const auto& a, const auto& c) { return a.name < c.name; });
    say("Saved: " + p.name + (body.no.empty() ? "" : ". " + body.no));
}
void remove_person(const std::string& file)
{
    const people::Person* p = person(file);
    if (!p || p->builtin)
        return;
    if (g_look == file || g_shape_of == file || (g_change.on && g_change.file == file))
        return say(p->name + " is on Lucia now: put somebody else on first.");
    if (g_marks_of == file || g_tints_of == file) {  // only her skin was brought over: what is in the pickers stays
        if (g_marks_of == file)
            g_marks_of.clear();
        if (g_tints_of == file)
            g_tints_of.clear();
        wear_skin(), save_active();
    }
    const std::string name = p->name;
    std::error_code ec;
    // out of the list, not destroyed: people\\removed
    fs::create_directories(people_dir() / L"removed", ec);
    fs::rename(people_dir() / (file + ".txt"), people_dir() / L"removed" / (file + ".txt"), ec);
    if (ec)
        return say("Could not remove the file.");
    std::erase_if(g_people, [&](const auto& x) { return x.file == file; });
    say(name + " was removed.");
}
