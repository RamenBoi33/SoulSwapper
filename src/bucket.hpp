// The bucket: people saved from the game, and the one Lucia looks like now. Included inside soulswapper.cpp's namespace, on the
// tick only. Files: people\*.txt (one each), people\active.txt (who is on), people\worn.txt (every piece that ever was).
// None of it is in the game's saves, so every save shares it.
// SPDX-License-Identifier: GPL-3.0-or-later

std::vector<people::Person> g_people;  // [0]: the salon woman of donor.txt, [1]: Lucia herself; for Jason [0]: himself
int built_in() { return g_side ? 1 : 2; }
int body_kind() { return g_side ? 0 : skin::g_body_variant.load(); }  // "Body skin" is for women
rule::Donor g_salon, g_lucia_own;      // ... as donor.txt has the one, and the game the other
std::string g_look = "salon", g_shape_of = "salon";  // whose look, whose proportions (Person::file)
bool g_build = false;                                // the build of whoever she looks like came with the body (people::Person::build)
std::string g_marks_of, g_tints_of;                  // whose freckles, whose tan and flush; empty: nobody's
std::unordered_set<uint32_t> g_worn_ever;
std::string g_say;  // for the menu and the short notices
double g_say_until = 0;
// The texts are written for Lucia and women. For Jason: "her" is "his" before a word of its own, else "him".
std::string worded(const std::string& s)
{
    if (!rule::who->man)
        return s;
    constexpr std::pair<const char*, const char*> WORDS[] = {{"Lucia", "Jason"}, {"women", "men"}, {"Women", "Men"}, {"woman", "man"}, {"Woman", "Man"}, {"she", "he"}, {"She", "He"},
                                                             {"hers", "his"}, {"Hers", "His"}, {"herself", "himself"}, {"Her", "His"}};
    constexpr const char* NO_THING[] = {"as", "to", "is", "in", "on", "off", "now", "and", "from", "here", "too", "by", "or", "there", "at", "with", "nude", "first", "again", "while", "once", "yourself"};
    std::string o;
    for (size_t i = 0; i < s.size();) {
        if (!isalpha(static_cast<unsigned char>(s[i]))) {
            o += s[i++];
            continue;
        }
        const auto end_of = [&](size_t k) { while (k < s.size() && isalpha(static_cast<unsigned char>(s[k]))) ++k; return k; };
        const size_t e = end_of(i);
        std::string w = s.substr(i, e - i);
        if (w == "her") {
            const std::string next = e + 1 < s.size() && s[e] == ' ' ? s.substr(e + 1, end_of(e + 1) - e - 1) : "";
            w = next.empty() || std::any_of(std::begin(NO_THING), std::end(NO_THING), [&](const char* n) { return next == n; }) ? "him" : "his";
        } else
            for (const auto& [a, b] : WORDS)
                if (w == a) {
                    w = b;
                    break;
                }
        o += w, i = e;
    }
    return o;
}
void say(const std::string& s0, double seconds = 6)
{
    const std::string s = worded(s0);
    g_say = s, g_say_until = g_now + seconds;
    logf("menu: %s", s.c_str());
}
fs::path people_dir() { return data_dir() / L"people"; }
// The women that come with the mod. Only read, never written: an update may replace the folder. The user's folder goes first:
// a file of the same name there, or in its "removed", stands in for the one here.
fs::path shipped_dir() { return data_dir() / L"default_people"; }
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
bool save_person(people::Person& p)  // the user did something to her: she is the user's from now on
{
    if (write_file(people_dir() / (p.file + ".txt"), [&](std::ostream& f) { people::write(f, p); }))
        return p.shipped = false, true;
    say("Could not write " + p.name + "'s file.");
    return false;
}
void keep_learned(people::Person& p)  // what the mod read about her by itself: no reason for a file of the user's
{
    if (!p.shipped)
        save_person(p);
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
    f << "look " << g_look << "\nbuild " << g_build << "\nshape " << g_shape_of << "\nmarksof " << (g_marks_of.empty() ? "none" : g_marks_of) << "\ntintsof " << (g_tints_of.empty() ? "none" : g_tints_of);
    f << "\neyes " << b;  // (Jason's from 0.10.0)
    if (g_side)  // no bounce of Jason's: those lines would be Lucia's
        for (int z = 0; z < people::HAIR_ZONES; ++z)
            f << "\nhair " << z << " " << g_hair.mode[z];
    else
        f << "\nbody " << skin::g_body_variant.load();
    f << "\nskin " << skin::g_amount[0] << " " << skin::g_amount[1] << " " << skin::g_amount[2] << "\ncolour "
      << skin::g_amount[skin::TONE] << " " << skin::g_amount[skin::WARM] << "\nlayers " << skin::g_amount[skin::FLUSH] << " " << skin::g_amount[skin::SPOTS] << "\ncold " << skin::g_amount[skin::COLD] << "\nhue " << skin::g_amount[skin::HUE] << "\n";
    for (int k = 0; k < skin::PICKS; ++k)
        for (int z = 0; z < 3; ++z)
            snprintf(b, sizeof b, "pick %d %d %08x\n", k, z, skin::g_pick[k][z].load()), f << b;
    for (int k = 0; k < skin::PICKS; ++k)
        for (int z = 0; z < 3; ++z)
            if (const int s = skin::g_share[k][z].load(); s != 100 && skin::g_pick[k][z].load())
                snprintf(b, sizeof b, "share %d %d %d\n", k, z, s), f << b;
    if (!g_side)
        f << "veinbars " << skin::g_amount[skin::VEINS] << " " << skin::g_amount[skin::ARM_VEINS] << " " << skin::g_amount[skin::BELLY_VEINS] << " " << skin::g_amount[skin::LEG_VEINS] << " " << skin::g_chest_kind << "\nveinlook " << skin::g_amount[skin::BLUE_VEINS] << " " << skin::g_leg_kind << "\n";
    if (!g_side)
        f << "areola " << skin::g_amount[skin::AREOLA] << "\n";
    f << "conditions " << skin::g_amount[skin::MARKS] << "\n";
    for (const auto& i : g_kept)
        snprintf(b, sizeof b, "keep %08x:%08x %08x\n", i.h, i.v, i.place), f << b;
    for (int i = 0; !g_side && i < jiggle::N; ++i)
        f << "jiggle " << i << " " << jiggle::g_amount[i].load() << "\n";
    for (const auto& [id, v] : g_sliders)
        snprintf(b, sizeof b, "slider %08x %.4f\n", id, v), f << b;
}
// One more layer kept on every body; one a place, the newest.
void keep_piece(const people::Piece& i)
{
    if (!i.h || !i.place || rule::tattoo_place(i.place) || rule::in(tables::CHILD, i.h) || rule::clothing(i.h))
        return;
    std::erase_if(g_kept, [&](const auto& k) { return k.h == i.h || k.place == i.place; });
    if (g_kept.size() < 40)
        g_kept.push_back(i);
}
// The veins' line of a file: chest, arms, belly, legs and the kind on the chest, -1 what it does not say. Files till 0.9.12 have
// other lines, their bars went five times as far, and the chest had three more kinds in between.
constexpr int VEIN_BARS[4] = {skin::VEINS, skin::ARM_VEINS, skin::BELLY_VEINS, skin::LEG_VEINS};
bool veins_of(const std::string& l, int (&o)[5])
{
    std::fill(o, o + 5, -1);
    int k[5] = {};
    if (sscanf(l.c_str(), "veinbars %d %d %d %d %d", &k[0], &k[1], &k[2], &k[3], &k[4]) == 5) {
        for (int i = 0; i < 4; ++i)
            o[i] = std::clamp(k[i], 0, 100);
        o[4] = std::clamp(k[4], 0, skin::tone::CHEST_KINDS - 1);
    } else if (sscanf(l.c_str(), "veinparts %d %d %d", &k[0], &k[1], &k[2]) == 3) {
        for (int i = 0; i < 3; ++i)
            o[i + 1] = skin::tone::veins_now(k[i]);
    } else if (sscanf(l.c_str(), "veinchest %d", &k[0]) == 1)
        o[4] = k[0] == 4;
    else if (sscanf(l.c_str(), "veins %d", &k[0]) == 1)
        o[0] = skin::tone::veins_now(k[0]);
    else
        return false;
    return true;
}
// Everything of it back to nothing (who she looks like is the caller's).
void settings_clear()
{
    g_sliders.clear(), g_old = {}, g_marks_of.clear(), g_tints_of.clear(), g_kept.clear();
    std::fill(std::begin(g_hair.mode), std::end(g_hair.mode), 0);
    for (int k = 0; k < skin::PICKS; ++k)
        for (int z = 0; z < 3; ++z)
            skin::pick(k, z, 0), skin::share(k, z, 100);
    for (int w = 0; w < skin::COUNT; ++w)
        skin::set(w, 0);
    skin::body_variant(0);
    skin::tan_shape(0), skin::leg_kind(0), skin::chest_kind(0);
    for (int i = 0; !g_side && i < jiggle::N; ++i)
        jiggle::set(i, jiggle::DEF[i]);
    if (g_side)  // his files of before 0.10.0 have no eye colour: his own (hers always say)
        iris::wish(-1);
}
// Till 0.9.7 the areolas and the marks were in the list of freckles, under one bar: a file of then has its choice there.
// The list it is in now, or -1: it is where it was.
int moved_to(int pick, int zone, uint32_t id)
{
    if (pick == skin::PICK_SPOTS && zone >= 0 && zone < 3)
        for (const int k : {skin::PICK_AREOLA, skin::PICK_MARK})
            if (skin::choice_at(k, zone, id))
                return k;
    return -1;
}
// ... and whose a zone's share of the strength is: the one that was moved, if there is one
template <class P>
int share_of(const P& pick, int k, int zone)
{
    if (k == skin::PICK_SPOTS && zone >= 0 && zone < 3 && !pick[k][zone])
        for (const int n : {skin::PICK_AREOLA, skin::PICK_MARK})
            if (pick[n][zone])
                return n;
    return k;
}
constexpr const char* HERS_ONLY[] = {"body ", "jiggle ", "vein", "areola "};  // lines a file of Jason's does not have
// One line of it; look and shape are the caller's. False: not one of these.
bool settings_in(const std::string& l)
{
    unsigned h = 0, v = 0, at = 0;
    int k[4] = {};
    float x = 0;
    if (sscanf(l.c_str(), "keep %x:%x %x", &h, &v, &at) == 3)
        keep_piece({h, v, at});
    else if (sscanf(l.c_str(), "hair %d %d", &k[0], &k[1]) == 2) {
        if (g_side && k[0] >= 0 && k[0] < people::HAIR_ZONES && k[1] >= 0 && k[1] < Hair::MODES)
            g_hair.mode[k[0]] = k[1];
    } else if (g_side && std::any_of(std::begin(HERS_ONLY), std::end(HERS_ONLY), [&](const char* w) { return l.rfind(w, 0) == 0; }))
        return false;
    else if (l.rfind("eyes ", 0) == 0)
        iris::wish(sscanf(l.c_str(), "eyes %6x", &h) == 1 && l.find("none") == std::string::npos ? static_cast<int>(h & 0xffffff) : -1);
    else if (int bars[5]; veins_of(l, bars)) {
        for (int i = 0; i < 4; ++i)
            if (bars[i] >= 0)
                skin::set(VEIN_BARS[i], bars[i]);
        if (bars[4] >= 0)
            skin::chest_kind(bars[4]);
    }
    else if (sscanf(l.c_str(), "veinlook %d %d", &k[0], &k[1]) == 2)
        skin::set(skin::BLUE_VEINS, k[0]), skin::leg_kind(k[1]);
    else if (sscanf(l.c_str(), "body %d", &k[0]) == 1)
        skin::body_variant(k[0]);
    else if (sscanf(l.c_str(), "areola %d", &k[0]) == 1)
        skin::set(skin::AREOLA, k[0]);
    else if (sscanf(l.c_str(), "conditions %d", &k[0]) == 1)
        skin::set(skin::MARKS, skin::g_pick[skin::PICK_MARK][0] || skin::g_pick[skin::PICK_MARK][1] ? k[0] : 0);  // (the picks come first in a file; 0.9.8 had marks that are gone)
    else if (l.rfind("nude ", 0) == 0) {
        // a way to look at her, no part of a character (till 0.9.6 it was: every one saved in the nude view undressed her)
    } else if (l.rfind("bikini ", 0) == 0 || l.rfind("suitname ", 0) == 0) {
        // of before 0.8.4, when a bikini went on in the menu: read and forgotten
    } else if (sscanf(l.c_str(), "colour %d %d", &k[0], &k[1]) == 2)
        skin::set(skin::TONE, k[0]), skin::set(skin::WARM, k[1]);
    else if (sscanf(l.c_str(), "tone %d %d", &k[0], &k[1]) == 2)  // of 0.5.0: its first number was the one that turned her blue
        skin::set(skin::WARM, k[1]);
    else if (sscanf(l.c_str(), "copy %d %d %d %d", &k[0], &k[1], &k[2], &k[3]) == 4)
        g_old = {k[0] != 0, k[1] != 0, k[2] != 0, k[3] != 0};
    else if (sscanf(l.c_str(), "marks %d", &k[0]) == 1)  // of a 0.5.0 character
        g_old.marks = k[0] != 0;
    else if (sscanf(l.c_str(), "slider %x %f", &h, &x) == 2) {
        if (h && std::isfinite(x) && std::fabs(x) <= 2.f && g_sliders.size() < 200 && (!rule::in(OUTFIT_OWNED, h) || h == GLASSES_POSE))
            g_sliders[h] = x;
    }
    else if (sscanf(l.c_str(), "cold %d", &k[0]) == 1)
        skin::set(skin::COLD, k[0]);
    else if (sscanf(l.c_str(), "hue %d", &k[0]) == 1)
        skin::set(skin::HUE, k[0]);
    else if (sscanf(l.c_str(), "layers %d %d", &k[0], &k[1]) == 2)
        skin::set(skin::FLUSH, k[0]), skin::set(skin::SPOTS, k[1]);
    else if (sscanf(l.c_str(), "pick %d %d %x", &k[0], &k[1], &h) == 3) {
        if (const int to = moved_to(k[0], k[1], h); to >= 0)
            skin::pick(to, k[1], h), skin::set(skin::PICK_WHAT[to], skin::g_amount[skin::SPOTS]);
        else
            skin::pick(k[0], k[1], h);
    }
    else if (sscanf(l.c_str(), "share %d %d %d", &k[0], &k[1], &k[2]) == 3)
        skin::share(share_of(skin::g_pick, k[0], k[1]), k[1], k[2]);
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
std::string active_text()
{
    std::ostringstream f;
    if (!g_character.empty())
        f << "character " << g_character << "\n";
    f << "# Who Lucia looks like, whose proportions she has, her eye colour (none: the person's own), stretch marks, cellulite and\n# tan lines (0 to 100), skin colour and redness (-100 to 100), sunburn and freckles, the skin layers chosen\n";
    settings_out(f);
    return f.str();
}
// Undo: what active.txt held before each change, the newest last. A change within a second of the one before (a slider
// being dragged, a bar held) belongs to it. Kept for this session only.
std::vector<std::string> g_undo;
std::string g_said;  // active.txt as last written; empty: not yet known
double g_said_at = -1e9;
bool g_undoing = false;
constexpr size_t UNDO_STEPS = 30;
void save_active()
{
    const std::string text = active_text();
    if (!g_undoing && !g_said.empty() && text != g_said && g_now - g_said_at > 1.0) {
        g_undo.push_back(g_said);
        if (g_undo.size() > UNDO_STEPS)
            g_undo.erase(g_undo.begin());
    }
    if (text != g_said)
        g_said_at = g_now;
    g_said = text;
    write_file(people_dir() / L"active.txt", [&](std::ostream& f) { f << text << "nude " << (g_nude_on ? 1 : 0) << "\nownweight " << (g_own_weight ? 1 : 0) << "\n"; });  // (these two are no step of undo, and no part of a character)
}
bool own_weight(uint32_t control) { return g_own_weight && rule::in(GAME_OWNED, control); }  // a fat or muscle slider that waits for the switch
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
            if (!rule::in(OUTFIT_OWNED, id))
                shape[id] = v, g_mine.insert(id);
    for (const auto& [id, v] : g_sliders)
        if (!own_weight(id) && (!rule::in(OUTFIT_OWNED, id) || id == GLASSES_POSE))
            shape[id] = v, g_mine.insert(id);
    for (const auto& [id, v] : g_shape)
        if (!shape.count(id))
            g_back_to.insert(id);
    for (const auto& [id, v] : shape)
        g_back_to.erase(id);
    if (shape != g_shape)
        logf("shape: %zu controls from %s, %zu of them the user's; %zu go back to the game's", shape.size(), g_shape_of.c_str(), g_mine.size(), g_back_to.size());
    g_shape = shape;
    for (auto& x : g_peds)
        x.fights.clear(), x.let_go.clear(), x.shape_at = 0;
}
// The game's group of each of her pieces, read while she is in memory: it names her other layers. True: something new.
bool learn_groups(people::Person& p)
{
    bool news = false;
    for (const auto& i : p.items) {
        if (!p.groups.count(i.h))
            if (const uint32_t g = g_base ? iris::group_of(i.h) : 0)
                p.groups[i.h] = g, news = true;
        if (people::group(p, i.h) == people::GROUP_SKIN && !people::drawn(p, i.h))
            if (const uint32_t l = g_base ? iris::layer_of(i.h) : 0)
                p.drawn[i.h] = l, news = true;
    }
    return news;
}
// What is kept on every body changed: what is no longer kept comes off, the rest goes on, over the same donor.
void write_worn()
{
    write_file(people_dir() / L"worn.txt", [](std::ostream& f) {
        f << "# Every body piece the mod ever put on Lucia: taken off again when she looks like somebody else.\n";
        char b[16];
        for (const uint32_t h : g_worn_ever)
            snprintf(b, sizeof b, "%08x\n", h), f << b;
    });
}
void kept_off()  // after g_donor or g_kept changed
{
    const size_t before = g_worn_ever.size();
    for (const auto& k : g_kept)
        g_worn_ever.insert(k.h);
    people::take_off_others(g_donor, g_worn_ever, g_salon.off);
    for (const auto& k : g_kept)
        if (!muted(k))
            g_donor.off.erase(k.h);
    if (g_worn_ever.size() != before)
        write_worn();
}
void kept_changed()
{
    kept_off();
    for (auto& [id, o] : g_outs)
        out_stale(id);
    for (auto& p : g_peds)
        p.on = p.pend = -1, p.tries = 0, p.tried.clear();
    g_refused.clear();
    ++g_rev;
    g_look_now.store(true);
}
// Another donor from here on. What was made of the old one is never handed out again, and her pieces come off with the next look.
void use_donor(rule::Donor d, uint32_t kit)
{
    for (auto& [id, o] : g_outs)
        if (g_donor.head && rule::has(o.want, g_donor.head))
            out_stale(id);
    const size_t before = g_worn_ever.size();
    const bool plain = d.head == rule::who->head;
    if (!plain)
        for (const auto& i : d.core)
            g_worn_ever.insert(i.h);
    const size_t with_hers = g_worn_ever.size();
    g_donor = d, g_kit = kit, g_plain = plain;
    kept_off();
    skin::body(d.head, d.upper, d.lower);
    if (with_hers != before)
        write_worn();
    g_learner.forget();
    g_refused.clear();
    for (auto& p : g_peds)
        p.on = p.pend = -1, p.tries = 0, p.ours = false, p.tried.clear();
    ++g_rev;
    g_look_now.store(true);
}
bool brings_build(const people::Person& p)
{
    if (!p.builtin)
        return people::has_build(p);
    return !p.plain && std::any_of(g_salon.core.begin(), g_salon.core.end(), [](const auto& i) { return people::build_place(people::known_place(i.h)); });
}
bool body_choice(const people::Person& p)  // her body is one of those that come in three kinds
{
    const auto any = [](const auto& row) { return std::any_of(row.begin(), row.end(), [](const auto& i) { return body_variants::known(i.h); }); };
    return p.builtin ? !p.plain && any(g_salon.core) : any(p.items);
}
// build: the pieces that make Lucia as fat or as slim as they are come too. Without them her own shape piece does (rule::body_shape).
rule::Donor donor_of(const people::Person& p, bool build, std::string* no = nullptr)
{
    build = build && !g_own_weight;
    if (p.builtin) {
        rule::Donor d = p.plain ? g_lucia_own : g_salon;
        if (p.plain)
            return d;
        if (!build)
            std::erase_if(d.core, [](const auto& i) { return people::build_place(people::known_place(i.h)); });
        if (const int body = body_kind()) {
            for (auto& i : d.core)
                i.h = body_variants::shape_of(i.h, body - 1);
            d.check();
        }
        return d;
    }
    people::Person q = p;
    if (g_own_weight)
        for (const auto& i : p.items)
            if (people::build_place(i.place ? i.place : people::known_place(i.h)))
                q.extra.erase(i.h);
    q.marks = g_marks_of == p.file;  // her freckle pieces go on only with her own head and body
    const auto f = people::fit(q, g_kinds, build, body_kind());
    if (no)
        *no = f.no;
    return f.no.empty() ? f.donor : rule::Donor{};
}
// The complexion of the person whose look is on: their own tans and flushes go on with it, and their freckles, each by
// its switch.
// A woman's tans, flushes and freckles into the menu's pickers, where they can be turned down or swapped: from what the
// game was seen to put on her, and from the pieces of hers that carry such a layer. A sort she has none of is turned off.
struct Got {
    uint32_t id[3] = {};
    int at[3] = {};  // each zone's strength
    int pct = 0;     // the strongest: the bar
    int share(int z) const { return id[z] ? (at[z] * 100 + pct / 2) / pct : 100; }
};
// The pickers of the open tab can show this layer (Jason has none for the chest's): which one, else -1.
int in_pickers(uint32_t id, int* zone = nullptr)
{
    const int k = skin::listed(id, zone);
    return g_side && k == skin::PICK_AREOLA ? -1 : k;
}
std::array<Got, skin::PICKS> skin_of(const people::Person& p)
{
    std::array<Got, skin::PICKS> got{};
    const auto take = [&](uint32_t id, int pct) {
        int zone = 0;
        const int k = in_pickers(id, &zone);
        if (k < 0)
            return;
        pct = std::clamp(pct, 1, 100);
        if (!got[k].id[zone])
            got[k].id[zone] = skin::in_place(id), got[k].at[zone] = pct;
        got[k].pct = std::max(got[k].pct, pct);
    };
    if (!p.plain) {
        for (const auto& t : p.skin)
            take(t.id, t.pct);
        for (const auto& i : p.items)
            if (const uint32_t l = skin_tables::carried_by(i.h))
                take(l, 100);
    }
    return got;
}
void bring_skin(const people::Person& p, bool marks, bool tints, bool only_hers = false)
{
    const auto got = skin_of(p);
    for (int k = 0; k < skin::PICKS; ++k) {
        if (!(skin::of_marks(k) ? marks : tints))
            continue;
        if (got[k].pct || !only_hers)  // hers, or none: the last woman's do not stay in the pickers
            for (int z = 0; z < 3; ++z)
                skin::pick(k, z, got[k].id[z]), skin::share(k, z, got[k].share(z));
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
const people::Person* hair_source(int zone)
{
    const people::Person* p = zone >= 0 && zone < people::HAIR_ZONES ? person(g_marks_of) : nullptr;
    return p && !p->builtin ? p : nullptr;
}
void wear_skin()
{
    std::vector<skin::Complexion> v;
    const people::Person *m = person(g_marks_of), *t = person(g_tints_of);
    const auto add = [&](const people::Person* p, int only) {  // (what the pickers can show is in the pickers)
        if (p && !p->plain)
            for (const auto& x : p->skin)
                if (in_pickers(x.id) < 0 && !skin::blotch(x.id))  // (a file from before 0.7.6 can hold the blotch)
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
    static double nexts[2] = {};
    double& next = nexts[g_side];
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
        keep_learned(p);
        logf("people: %s's skin as the game made it (* goes on %s):%s", p.file.c_str(), rule::who->name, all.c_str());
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
fs::path characters_dir() { return data_dir() / L"characters"; }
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
Character* character(const std::string& file);
// What "reset" goes back to on the Skin tab: the skin of the saved character she is, else that of the women whose freckles
// and tan she has. Nothing of it is 0 only because it is a reset.
struct SkinOwn {
    int amount[skin::COUNT] = {};
    int body = 0;  // body skin normal variant
    int legs = 0, chest = 0;  // the drawings of their veins
    uint32_t pick[skin::PICKS][3] = {};
    int share[skin::PICKS][3] = {{100, 100, 100}, {100, 100, 100}, {100, 100, 100}, {100, 100, 100}, {100, 100, 100}};
};
std::string g_char_text, g_char_text_of;  // the character's file, read once; emptied when one is written
SkinOwn skin_own()
{
    SkinOwn o;
    if (g_char_text_of != g_character || g_character.empty()) {
        g_char_text.clear(), g_char_text_of = g_character;
        if (std::ifstream f(characters_dir() / (g_character + ".txt")); !g_character.empty() && f)
            g_char_text.assign(std::istreambuf_iterator<char>(f), {});
    }
    std::string l, look, marks = "?", tints = "?";
    for (std::istringstream f(g_char_text); std::getline(f, l);) {
        char w[80] = {};
        int k[3] = {};
        unsigned h = 0;
        const auto is = [&](const char* form, int n) { return sscanf(l.c_str(), form, &k[0], &k[1], &k[2]) == n; };
        const auto put = [&](int what, int v) { o.amount[what] = std::clamp(v, skin::two_way(what) ? -100 : 0, 100); };
        if (sscanf(l.c_str(), "look %79s", w) == 1)
            look = w;
        else if (sscanf(l.c_str(), "marksof %79s", w) == 1)
            marks = strcmp(w, "none") ? w : "";
        else if (sscanf(l.c_str(), "tintsof %79s", w) == 1)
            tints = strcmp(w, "none") ? w : "";
        else if (is("skin %d %d %d", 3))
            put(0, k[0]), put(1, k[1]), put(2, k[2]);
        else if (is("colour %d %d", 2))
            put(skin::TONE, k[0]), put(skin::WARM, k[1]);
        else if (is("layers %d %d", 2))
            put(skin::FLUSH, k[0]), put(skin::SPOTS, k[1]);
        else if (is("body %d", 1))
            o.body = std::clamp(k[0], 0, 3);
        else if (is("cold %d", 1))
            put(skin::COLD, k[0]);
        else if (is("hue %d", 1))
            put(skin::HUE, k[0]);
        else if (int bars[5]; veins_of(l, bars)) {
            for (int i = 0; i < 4; ++i)
                if (bars[i] >= 0)
                    put(VEIN_BARS[i], bars[i]);
            if (bars[4] >= 0)
                o.chest = bars[4];
        }
        else if (is("veinlook %d %d", 2))
            put(skin::BLUE_VEINS, k[0]), o.legs = std::clamp(k[1], 0, skin::tone::LEG_KINDS - 1);
        else if (is("areola %d", 1))
            put(skin::AREOLA, k[0]);
        else if (is("conditions %d", 1))
            put(skin::MARKS, o.pick[skin::PICK_MARK][0] || o.pick[skin::PICK_MARK][1] ? k[0] : 0);
        else if (int to = -1; sscanf(l.c_str(), "pick %d %d %x", &k[0], &k[1], &h) == 3 && (to = moved_to(k[0], k[1], h)) >= 0)
            o.pick[to][k[1]] = skin::in_place(h), o.amount[skin::PICK_WHAT[to]] = o.amount[skin::SPOTS];
        else if (sscanf(l.c_str(), "pick %d %d %x", &k[0], &k[1], &h) == 3 && k[0] >= 0 && k[0] < skin::PICKS && k[1] >= 0 && k[1] < 3)
            o.pick[k[0]][k[1]] = skin::choice_at(k[0], k[1], h) ? skin::in_place(h) : 0;
        else if (is("share %d %d %d", 3) && k[0] >= 0 && k[0] < skin::PICKS && k[1] >= 0 && k[1] < 3)
            o.share[share_of(o.pick, k[0], k[1])][k[1]] = std::clamp(k[2], 1, 100);
    }
    if (look == g_look && marks == g_marks_of && tints == g_tints_of)
        return o;
    o = {};  // no character, or another woman was put on since
    for (int k = 0; k < skin::PICKS; ++k)
        if (const people::Person* p = person(skin::of_marks(k) ? g_marks_of : g_tints_of)) {
            const Got got = skin_of(*p)[k];
            o.amount[skin::PICK_WHAT[k]] = got.pct;
            for (int z = 0; z < 3; ++z)
                o.pick[k][z] = got.id[z], o.share[k][z] = got.share(z);
        }
    return o;
}
bool skin_is(const SkinOwn& o)  // nothing changed since
{
    if (skin::g_body_variant.load() != o.body)
        return false;
    for (int w = 0; w < skin::COUNT; ++w)
        if (skin::g_amount[w] != o.amount[w])
            return false;
    if ((o.amount[skin::LEG_VEINS] && skin::g_leg_kind != o.legs) || (o.amount[skin::VEINS] && skin::g_chest_kind != o.chest))
        return false;
    for (int k = 0; k < skin::PICKS; ++k)
        for (int z = 0; z < 3; ++z)
            if (o.amount[skin::PICK_WHAT[k]] && (skin::g_pick[k][z] != o.pick[k][z] || skin::g_share[k][z] != o.share[k][z]))
                return false;
    return true;
}
void skin_back(const SkinOwn& o)
{
    skin::body_variant(o.body);
    for (int w = 0; w < skin::COUNT; ++w)
        skin::set(w, o.amount[w]);
    skin::leg_kind(o.legs), skin::chest_kind(o.chest);
    for (int k = 0; k < skin::PICKS; ++k)
        for (int z = 0; z < 3; ++z)
            skin::pick(k, z, o.pick[k][z]), skin::share(k, z, o.share[k][z]);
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
        f << "# A saved character: who Lucia looks like and everything set on her (sliders, skin, eyes, bounce).\n"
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
    g_character = file, g_char_text_of.clear();
    std::sort(g_characters.begin(), g_characters.end(), [](const auto& a, const auto& b) { return a.name < b.name; });
    return file;
}
void change_to(const std::string& file, int build = -1);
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
void read_plain()  // Lucia herself, as the game dresses her in a fresh game (without her stock tattoo), or Jason himself
{
    const Who& w = *rule::who;
    g_lucia_own = {};
    for (const uint32_t h : w.own)
        g_lucia_own.core.push_back({h, 0x44e21c90});
    g_lucia_own.model = 1, g_lucia_own.head = w.head, g_lucia_own.upper = w.upper, g_lucia_own.lower = w.lower, g_lucia_own.face = w.face;
    if (!w.man) {
        g_lucia_own.under.insert(0x776b20b8);
        g_lucia_own.bare = {anatomy::LUCIA_NIPPLES, 0};  // her own, when she is bare (check() is not run on her)
    }
    people::Person own;
    if (std::ifstream f(people_dir() / (std::string(w.file) + ".txt")); f)
        own = people::read(f);
    own.file = w.file, own.name = worded("Lucia herself"), own.builtin = own.plain = true, own.model = 0, own.stature = 1.435f;
    own.items.clear(), own.dofs.clear(), own.skin.clear();
    g_people.push_back(own);
}
void read_saved()  // everybody of the bucket, the user's own first
{
    std::error_code ec;
    for (const bool shipped : {false, true}) {
        for (fs::directory_iterator it(shipped ? shipped_dir() : people_dir(), ec), end; !ec && it != end && g_people.size() < 300; it.increment(ec)) {
            const auto name = it->path().stem().string();
            if (it->path().extension() != L".txt" || name == "salon" || name == rule::who->file || name == "active" || name == "worn")
                continue;
            std::error_code no;
            if (shipped && (fs::exists(people_dir() / it->path().filename(), no) || fs::exists(people_dir() / L"removed" / it->path().filename(), no)))
                continue;  // the user has her, or took her out
            std::ifstream f(it->path());
            people::Person p = people::read(f);
            p.file = name, p.shipped = shipped;
            if (const auto why = people::allowed(p); !why.empty()) {
                logf("people: %s.txt left out - %s", name.c_str(), why.c_str());
                continue;
            }
            g_people.push_back(p);
        }
    }
    std::sort(g_people.begin() + built_in(), g_people.end(), [](const auto& a, const auto& b) { return a.name < b.name; });
    std::string l;
    unsigned h = 0;
    if (std::ifstream f(people_dir() / L"worn.txt"); f)
        while (std::getline(f, l))
            if (sscanf(l.c_str(), "%x", &h) == 1 && h)
                g_worn_ever.insert(h);
}
void read_active();
void read_men()
{
    g_people.clear(), g_look = g_shape_of = rule::who->file;
    read_plain(), read_saved(), read_active();
}
void read_people()  // at the start, after donor.txt and body.txt
{
    if (g_side)
        return read_men();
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
    read_plain(), read_saved();
    eyes_read();
    read_active();
}
void read_active()  // what was on when the game was left
{
    std::string l;
    skin::g_body_variant.store(0), skin::tan_shape(0);
    g_sliders.clear(), g_old = {}, g_marks_of.clear(), g_tints_of.clear();
    g_nude_on = false, g_own_weight = false, g_kept.clear();
    bool fresh = false, global = false;  // written by this version; by 0.6: one set of sliders already
    g_build = false;  // a folder of 0.9.15 and before has no such line: Lucia gets her own fat and muscle back with the update
    if (std::ifstream f(people_dir() / L"active.txt"); f) {
        while (std::getline(f, l)) {
            char w[80] = {};
            int on = 0;
            if (sscanf(l.c_str(), "build %d", &on) == 1)
                g_build = on != 0;
            else if (sscanf(l.c_str(), "look %79s", w) == 1)
                g_look = w;
            else if (sscanf(l.c_str(), "shape %79s", w) == 1)
                g_shape_of = w;
            else if (sscanf(l.c_str(), "marksof %79s", w) == 1)
                g_marks_of = strcmp(w, "none") ? w : "", fresh = true;
            else if (sscanf(l.c_str(), "tintsof %79s", w) == 1)
                g_tints_of = strcmp(w, "none") ? w : "", fresh = true;
            else if (sscanf(l.c_str(), "character %79s", w) == 1)
                g_character = w;
            else if (l.rfind("nude ", 0) == 0)
                g_nude_on = l == "nude 1";
            else if (sscanf(l.c_str(), "ownweight %d", &on) == 1)
                g_own_weight = on != 0;
            else
                global |= l.rfind("copy ", 0) == 0, settings_in(l);
        }
    }
    characters_read();
    if (!person(g_shape_of))
        g_shape_of = g_people[0].file;
    if (!fresh && !g_side) {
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
    rule::Donor d = p ? donor_of(*p, g_build, &no) : rule::Donor{};
    if (!d.ready()) {
        logf("people: %s cannot be used (%s) - %s", g_look.c_str(), no.c_str(), g_people[0].name.c_str());
        g_look = g_people[0].file, p = &g_people[0], d = donor_of(*p, g_build);
    }
    use_donor(d, p->outfit);
    wear_skin();
    if (!fresh && !g_side)
        save_active();
    g_said = active_text(), g_undo.clear();
    logf("people: %zu in %s bucket; look %s, proportions %s, %zu sliders of the user's", g_people.size(), g_side ? "Jason's" : "the", g_look.c_str(), g_shape_of.c_str(), g_sliders.size());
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
    bool build = false;      // their build comes too
    std::string keep_shape;  // whose proportions stay; empty: the new person's go on as well
    // the best so far, when some outfit of theirs does not bring every piece
    bool have = false;
    rule::Donor best;
    size_t best_kit = 0, best_lost = 0;
} g_change;
void change_to(const std::string& file, int build)  // build: -1: as her switch says
{
    const people::Person* p = person(file);
    if (!p)
        return;
    if (!p->builtin)
        if (const auto why = people::allowed(*p); !why.empty())
            return say(why);
    g_change = {};
    if (p->plain) {  // always there: nothing to load
        if (coll_valid(g_hold) && state_is(g_hold, g_hold_look.data()))
            coll_release(g_hold);
        g_hold = NO_COLL, g_model_word = 0, g_hold_next = 0;
        use_donor(g_lucia_own, 0);
        g_have.lost(g_now);
        g_look = g_shape_of = file, g_build = false;
        wear_skin(), set_shape(), save_active(), iris::again(1.0);
        return say("Lucia looks like herself now.");
    }
    g_change.on = true, g_change.file = file, g_change.since = g_now, g_change.build = build < 0 ? p->build : build != 0;
    say("Loading " + p->name + "...", 30);
}
// A piece the game does not take. When it is a body skin the user chose, a woman who has it is asked for; one that does not come
// in ten seconds is given up, and she keeps her own.
enum class Body { Other, Wait, Lost };
Body body_wait(uint32_t h)
{
    static uint32_t what = 0;
    static double since = 0, last = -1e9;
    if (!skin::g_body_variant.load() || !body_variants::known(h))
        return Body::Other;
    if (h != what || g_now - last > 2)
        what = h, since = g_now;
    last = g_now;
    if (g_now - since < 10)
        return owners::need(h, true), Body::Wait;
    what = 0;
    logf("body skin: %08x could not be had - her own instead", h);
    skin::body_variant(0), save_active();
    say("That body skin could not be loaded: she keeps her own.", 6);
    return Body::Lost;
}
void body_missing(uint32_t h)  // ... of the one who is on Lucia (after a load)
{
    if (const people::Person* p = person(g_look); body_wait(h) == Body::Lost && p)
        use_donor(donor_of(*p, g_build), g_kit);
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
    if (coll_valid(g_hold) && state_is(g_hold, g_hold_look.data()))
        coll_release(g_hold);
    g_hold = NO_COLL;
    c.kit = kit;
    model_outfit_id(c.id, c.kits[kit], c.outfit);
    g_model_word = c.word, g_model_id = c.id, g_model_outfit = c.outfit;
    use_donor(d, c.kits[kit]);
    g_have.lost(g_now), g_have.next = g_now + 1, g_hold_next = 0;
    g_look = c.file, g_build = c.build, g_shape_of = c.keep_shape.empty() ? c.file : c.keep_shape;
    wear_skin();
    set_shape();
    g_undoing = true, save_active(), g_undoing = false;  // the end of the change the user asked for: no step of its own
    if (!p.builtin)
        learn_groups(p), keep_learned(p);
    iris::again(1.0);
    std::string left;
    if (!p.builtin)
        for (const auto& i : people::fit(p, g_kinds, c.build).left) {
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
    rule::Donor d = donor_of(*p, c.build, &no);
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
        if (bad >= 0)
            if (const Body b = body_wait(h); b != Body::Other)
                return;  // looked at again: it is there by then, or her own body is taken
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
// A man's body hair comes with his freckles.
constexpr const char* BRING_NAMES_OF[2][4] = {{"head and body", "proportions", "freckles", "tan"}, {"head and body", "proportions", "body hair and freckles", "tan"}};
const char* bring_name(int i) { return BRING_NAMES_OF[g_side][i]; }
std::string bring_text(const people::Person& p)
{
    std::string t;
    for (int i = 0; i < 4; ++i)
        if (p.bring[i])
            t += (t.empty() ? "" : ", ") + std::string(bring_name(i));
    if (p.bring[0] && p.build && !g_own_weight && brings_build(p))
        t += ", build";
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
    const bool build = b[0] ? p->build && brings_build(*p) : g_build;
    if (b[1])
        g_shape_of = file, g_sliders.clear();  // the sliders show hers now
    if (b[2])
        g_marks_of = file;
    if (b[3]) {  // her complexion: the colour bars of the last woman or character do not stay on her (a cold tint made one blue)
        g_tints_of = file;
        for (const int w : {skin::TONE, skin::WARM, skin::COLD, skin::HUE})
            skin::set(w, 0);
    }
    bring_skin(*p, b[2], b[3]);
    const std::string shape = g_shape_of;
    if (look != g_look || pieces || build != g_build) {
        change_to(look, build);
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
    if (g_side)
        g_look_now.store(true);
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
    std::sort(g_people.begin() + built_in(), g_people.end(), [](const auto& a, const auto& b) { return a.name < b.name; });
    logf("people: %s is back in the bucket: a saved character uses them", file.c_str());
    return true;
}

// A saved character goes on: its people, its sliders, its skin, eyes and bounce. The nude view stays as the user has it.
// Lucia set to a saved state: a character's file, or what active.txt held before (undo). name: what the messages call it;
// character: the saved character she is made from now ("" none).
bool state_use(std::istream& f, const std::string& name, std::string character)
{
    std::vector<std::string> lines;
    std::string l, look, shape, marks_of, tints_of;
    bool sources = false, undo = name.empty();
    int build = 0;  // a character saved till 0.9.15 says nothing of it: Lucia's own. Its file stays as it is.
    while (std::getline(f, l) && lines.size() < 600) {
        char w[80] = {};
        if (undo && sscanf(l.c_str(), "character %79s", w) == 1)
            character = w;
        else if (sscanf(l.c_str(), "look %79s", w) == 1)
            look = w;
        else if (sscanf(l.c_str(), "build %d", &build) == 1)
            continue;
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
    const std::string who = undo ? "Undo" : name;
    if (!lp || !sp)
        return say(who + ": " + (lp ? shape : look) + " is no longer in the bucket."), false;
    for (const people::Person* p : {lp, sp})
        if (!p->builtin)
            if (const auto why = people::allowed(*p); !why.empty())
                return say(who + ": " + why), false;
    const bool pieces = freckle_pieces(g_marks_of, g_look);
    const auto kept = g_kept;
    const int was_body = body_kind();
    settings_clear();
    for (const auto& x : lines)
        settings_in(x);
    if (!sources)  // a character of before 0.7: her freckles and tan were those of whoever she looked like
        marks_of = g_old.marks ? look : "", tints_of = g_old.tints ? look : "";
    person_back(marks_of), person_back(tints_of);
    g_marks_of = person(marks_of) ? marks_of : "", g_tints_of = person(tints_of) ? tints_of : "";
    g_character = character;
    if (g_kept != kept)
        kept_changed();
    if (g_look != lp->file || pieces != freckle_pieces(g_marks_of, lp->file) || (!lp->plain && (build != 0) != g_build) || was_body != body_kind() || g_change.on) {
        change_to(lp->file, build != 0);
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
        say(undo ? "Undone." : name + " is on Lucia now.");
    return true;
}
void character_use(const std::string& file)
{
    const Character* c = character(file);
    std::ifstream f(characters_dir() / (file + ".txt"));
    if (!c || !f)
        return say("That character's file is gone.");
    state_use(f, c->name, file);
}
// One step back: what she was before the last change.
void undo()
{
    if (g_undo.empty())
        return say("Nothing to undo.");
    std::istringstream f(g_undo.back());
    g_undo.pop_back();
    g_undoing = true;
    const bool ok = state_use(f, "", "");
    g_undoing = false;
    if (!ok)
        g_said = active_text();
}
// Her look put on anew, after one of her other layers was switched: her proportions stay.
// Whose look, build and proportions she has, or gets as soon as the one on the way is loaded.
std::string look_to() { return g_change.on ? g_change.file : g_look; }
bool build_to() { return g_change.on ? g_change.build : g_build; }
std::string shape_to() { return !g_change.on ? g_shape_of : g_change.keep_shape.empty() ? g_change.file : g_change.keep_shape; }
void look_now(const std::string& file, bool build)
{
    const std::string shape = shape_to();
    change_to(file, build);
    if (g_change.on)
        g_change.keep_shape = shape;
    else if (person(shape))
        g_shape_of = shape, set_shape();
}
void look_again(const std::string& file)
{
    if (g_look == file)
        look_now(file, g_build);
}
// A woman's switches work at once while something of hers is on Lucia, or was until one of them took it off (as long as her
// page is open). Otherwise they are for the next "Put on Lucia".
std::string g_live;
bool live(const people::Person& p)
{
    return !p.plain && (look_to() == p.file || shape_to() == p.file || g_marks_of == p.file || g_tints_of == p.file || g_live == p.file);
}
bool on_her_now(const people::Person& p)  // all that is switched on for her
{
    const std::string* who[4] = {&g_look, &g_shape_of, &g_marks_of, &g_tints_of};
    bool any = false;
    for (int i = 0; i < 4; ++i)
        if (p.bring[i]) {
            if (*who[i] != p.file)
                return false;
            any = true;
        }
    return any && !g_change.on && (!p.bring[0] || g_build == (p.build && brings_build(p)));
}
// Has she any freckles (2) or tan and flush (3) of her own?
bool has_own(const people::Person& p, int part)
{
    if (g_side && part == 2 && std::any_of(p.items.begin(), p.items.end(), [](const auto& i) { const int z = i.place ? people::hair_zone(i.place) : zone_of(i.h); return z >= 0 && z < people::HAIR_ZONES; }))
        return true;
    const auto got = skin_of(p);
    for (int k = 0; k < skin::PICKS; ++k)
        if (skin::of_marks(k) == (part == 2) && got[k].pct)
            return true;
    return (part == 2 && !p.builtin && people::fit(p, g_kinds).marks) || std::any_of(p.skin.begin(), p.skin.end(), [](const auto& x) { return in_pickers(x.id) < 0 && !skin::blotch(x.id); });
}
// One switch of hers was turned (0 to 3: bring, 4: build): that part goes on or comes off. The others, whoever's they are,
// the sliders and the colour bars stay.
void switch_now(const people::Person& p, int part)
{
    const std::string file = p.file;
    const bool on = part == 4 ? p.build : p.bring[part], build = p.build && brings_build(p);
    const auto pieces = [&] { return freckle_pieces(g_marks_of, look_to()); };
    const bool had = pieces();
    g_live = file;
    if (part == 0 || part == 4) {
        if (part == 0 ? on == (look_to() == file) : look_to() != file || build == build_to())
            return;
        look_now(part == 0 && !on ? rule::who->file : file, build);
    } else if (part == 1) {
        if (on == (shape_to() == file))
            return;
        g_shape_of = on ? file : rule::who->file, set_shape();
        if (g_change.on)
            g_change.keep_shape = g_shape_of;
    } else {
        std::string& who = part == 2 ? g_marks_of : g_tints_of;
        if (on == (who == file))
            return;
        who = on ? file : "";
        const people::Person* from = on ? &p : person(rule::who->file);
        bring_skin(*from, part == 2, part == 3);
        wear_skin(), ++g_rev;
        if (g_side)
            g_look_now.store(true);
        if (pieces() != had)
            look_now(look_to(), build_to());
    }
    save_active();
    if (!g_change.on)
        say(on ? "On Lucia now." : "Taken off: Lucia has her own again.");
}
// "Use Lucia's weight and muscle": on her at once. The switches, sliders and saved characters it goes over stay as they are.
void own_weight_set(bool on)
{
    const people::Person* p = person(g_look);
    const auto core = [&] { return p ? donor_of(*p, g_build).core : Row{}; };
    const Row before = core();
    g_own_weight = on;
    set_shape(), kept_changed(), save_active();
    if (core() != before)
        look_again(g_look);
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
// The nearest woman to whoever is played (Jason can save her as well), whoever she is; a man only when no woman is near.
// Somebody the player faces counts as nearer than somebody behind them: the user means the one they are looking at.
void look_near()
{
    g_near = {};
    const uintptr_t me = player_ptr();
    if (!me)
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
        if (p == me || side_of(p) >= 0 || !rd(p + 0x20, arch) || arch < 0x10000 || !rd(arch + 0x60, m) || !m)
            continue;
        const auto h = entity_guid(p);
        if (!exists(h))
            continue;
        const auto o = coords_of(h);
        const float d = std::sqrt((o.x - c.x) * (o.x - c.x) + (o.y - c.y) * (o.y - c.y) + (o.z - c.z) * (o.z - c.z));
        if (!(d < REACH) || ped_is(h, vise::natives::PED::IS_PED_HUMAN) == 0)  // an animal
            continue;
        const auto* w = people::listed(m, g_side != 0);
        const int male = w ? g_side : ped_is(h, vise::natives::PED::IS_PED_MALE);
        const bool woman = male == g_side;  // the right one for whom the menu is about; no answer: not taken for one
        if (static bool said = false; male < 0 && !said)
            said = true, logf("people: the game does not say who is a man or a woman here - only women known by name can be saved");
        const float ahead = d > 0.05f ? ((o.x - c.x) * fx + (o.y - c.y) * fy) / d : 1.f, score = d * (1.6f - 0.6f * std::clamp(ahead, 0.f, 1.f));
        if (g_near.ped && (g_near.ok != woman ? g_near.ok : score >= best))
            continue;
        best = score;
        g_near = {p, h, m, d, w ? w->name : woman ? (g_side ? "A man without a name" : "A woman without a name") : male ? "a man" : "a woman", woman, w != nullptr};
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
            if (d.has && !rule::in(OUTFIT_OWNED, d.id))
                v.emplace_back(d.id, d.value);
    return v;
}
std::string g_grabbed_file;  // who was saved last
void grab_of(const Near& n)
{
    g_grabbed_file.clear();
    logf("people: saving a %s: model %016llx, %s, %.1f m away", g_side ? "man" : "woman", static_cast<unsigned long long>(n.model), n.listed ? "known by name" : "not known by name", n.away);
    people::Person p;
    p.model = n.model, p.name = people::clean_name(n.listed ? n.name : g_side ? "Man" : "Woman"), p.female = !g_side, p.male = g_side != 0;
    for (const auto& i : capture(n.h))
        p.items.push_back({i.h, i.v, iris::place_of(i.h)});
    uintptr_t arch = 0;
    float frame = 0;
    if (rd(n.ped + 0x20, arch) && rd(arch + 0x1CC, frame) && std::isfinite(frame) && frame >= 0.8f && frame <= 1.25f)
        p.stature = frame * 1.435f;
    if (const auto why = people::allowed(p); !why.empty()) {
        logf("people: %016llx is refused, size %.3f, %zu pieces", static_cast<unsigned long long>(p.model), p.stature, p.items.size());
        return say(p.name + ": " + why);
    }
    vise::NativeCall nc{};
    nc.push_handle(n.h);
    if (call(nat::GET_EQUIPPED_OUTFIT_FOR_PED, nc))
        p.outfit = static_cast<uint32_t>(nc.return_u64());
    p.dofs = controls_now(n.ped);
    g_grab = {true, n.ped, n.h, p, g_now + 0.4};
}
void grab_start()
{
    if (g_grab.on)
        return;
    look_near();
    if (g_near.name.empty())
        return say("Nobody is within 6 metres.");
    if (!g_near.ok)
        return say(!g_side ? "Only a man is near: only women can be used." : "Nobody for Jason is near: only men can be used.");
    grab_of(g_near);
}
// The key while the menu is closed: the woman nearest to the player for Lucia, else the man nearest for Jason.
void grab_any()
{
    {
        const Side one(0);
        if (look_near(); g_near.ok || g_near.name.empty())
            return grab_start();
    }
    const Side one(1);
    grab_start();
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
    learn_groups(p);  // while she is here: the names of her layers
    const auto body = people::fit(p, g_kinds);
    for (const auto& o : g_people)
        if (o.model == p.model && (o.builtin || people::fit(o, g_kinds).donor.core == body.donor.core))
            return g_grabbed_file = o.file, say(o.name + " is in the bucket already.");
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
    std::sort(g_people.begin() + built_in(), g_people.end(), [](const auto& a, const auto& c) { return a.name < c.name; });
    g_grabbed_file = p.file;
    say((g_side ? "Saved for Jason: " : "Saved: ") + p.name + (body.no.empty() ? "" : ". " + body.no));
}

// ---- Any woman of the game, without looking for her: VISE makes her for a moment high over the player, out of the picture.
// She is read and saved the way somebody who stands near is, and taken out of the world again.
struct Fetch {
    enum Step { Off, Load, Come, Settle, Read, Late } step = Off;
    int at = 0;  // of people::folk()
    double since = 0;
    vise::Vec3 where{};
    std::vector<InSlot> before;  // who was there already
    uintptr_t ped = 0;
    vise::NativeHandle h{};
    std::string done;  // her file, for the menu to open
} g_fetch;
constexpr uint64_t VISE_CREATE_PED = 0x5649534550454431ull;  // VISE::_CREATE_PED: (model u64, Vec3, heading f32) -> i32, 1 when it was taken
constexpr float FETCH_UP = 25.f;
bool model_call(uint64_t native, uint64_t model)
{
    vise::NativeCall nc{};
    nc.push_u64(model);
    return call(native, nc) && nc.return_bool();
}
void fetch_gone()  // out of the world, if she is in it
{
    auto& f = g_fetch;
    if (f.h.valid() && exists(f.h) && ped_live(f.ped) && entity_guid(f.ped) == f.h) {
        alignas(16) vise::NativeHandle h = f.h;
        vise::NativeCall nc{};
        nc.push_u64(reinterpret_cast<uint64_t>(&h));
        call(vise::natives::PED::DELETE_PED, nc);
    }
    f.h = {}, f.ped = 0;
}
void fetch_end(const std::string& why = "")
{
    fetch_gone();
    model_call(vise::natives::STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED, people::folk()[g_fetch.at].model);
    const std::string done = why.empty() ? g_grabbed_file : "";
    g_fetch = {}, g_fetch.done = done;
    if (!why.empty())
        say(why);
}
void fetch_start(int at)
{
    if (at < 0 || at >= static_cast<int>(people::folk().size()))
        return;
    if (g_fetch.step != Fetch::Off || g_grab.on)
        return say("One at a time: another woman is still being fetched.");
    if (g_people.size() >= 300)
        return say("The bucket is full (300 people).");
    const uint64_t model = people::folk()[at].model;
    if (std::binary_search(std::begin(tables::CHILD_MODELS), std::end(tables::CHILD_MODELS), model))
        return;
    if (!player_ptr() || g_loading || g_saving)
        return say("Not now: the game is not ready.");
    g_fetch = {}, g_fetch.step = Fetch::Load, g_fetch.at = at, g_fetch.since = g_now;
    model_call(vise::natives::STREAMING::REQUEST_MODEL, model);
    logf("people: fetching %s, model %016llx", people::folk()[at].name, static_cast<unsigned long long>(model));
    say(std::string("Fetching ") + people::folk()[at].name + "...", 20);
}
void fetch_tick()
{
    auto& f = g_fetch;
    if (f.step == Fetch::Off)
        return;
    if (g_loading) {  // the world is made anew: she is not in it
        const bool told = f.step == Fetch::Late;
        g_fetch = {};
        return told ? void() : say("The game is loading: she was not fetched.");
    }
    if (g_saving)
        return;
    const auto& w = people::folk()[f.at];
    const std::string name = w.name;
    if (f.step == Fetch::Load) {
        if (!model_call(vise::natives::STREAMING::HAS_MODEL_LOADED, w.model))
            return g_now - f.since > 10 ? fetch_end(name + " did not load. The game may not have her here.") : void();
        const uintptr_t me = player_ptr();
        const auto mine = me ? entity_guid(me) : vise::NativeHandle{};
        if (!exists(mine))
            return fetch_end("Not now: the game is not ready.");
        f.where = coords_of(mine), f.where.z += FETCH_UP, f.before = ped_slots();
        vise::NativeCall nc{};
        nc.push_u64(w.model), nc.push_vec3(f.where), nc.push_f32(0.f);
        if (!call(VISE_CREATE_PED, nc) || nc.return_i32() != 1)
            return fetch_end("This VISE cannot bring her here. Stand near her and use " + std::string("\"Save the woman nearest\"."));
        f.step = Fetch::Come, f.since = g_now;
        return;
    }
    if (f.step == Fetch::Come || f.step == Fetch::Late) {
        for (const uintptr_t p : came_since(f.before)) {
            uintptr_t arch = 0;
            uint64_t m = 0;
            if (!rd(p + 0x20, arch) || arch < 0x10000 || !rd(arch + 0x60, m) || m != w.model)
                continue;
            const auto h = entity_guid(p);
            if (!exists(h))
                continue;
            const auto o = coords_of(h);
            if (std::fabs(o.x - f.where.x) > 4 || std::fabs(o.y - f.where.y) > 4 || o.z < f.where.z - FETCH_UP * 0.8f || o.z > f.where.z + 5)
                continue;  // somebody of the street with the same model
            f.ped = p, f.h = h;
            if (f.step == Fetch::Late)  // too late: away with her
                return fetch_gone(), void(g_fetch = {});
            vise::NativeCall mine{}, still{};
            mine.push_handle(h), mine.push_bool(true), mine.push_bool(true);
            call(vise::natives::ENTITY::SET_ENTITY_AS_MISSION_ENTITY, mine);
            still.push_handle(h), still.push_bool(true);
            call(vise::natives::ENTITY::FREEZE_ENTITY_POSITION, still);
            f.step = Fetch::Settle, f.since = g_now;
            return;
        }
        if (f.step == Fetch::Come && g_now - f.since > 6) {
            say(name + " did not come. Try once more, or stand near her and save her.");
            model_call(vise::natives::STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED, w.model);
            f.step = Fetch::Late, f.since = g_now;
        } else if (f.step == Fetch::Late && g_now - f.since > 20)
            g_fetch = {};
        return;
    }
    if (!ped_live(f.ped) || !(entity_guid(f.ped) == f.h))
        return g_grab.on = false, fetch_end(name + " was gone before she could be read. Try once more.");
    if (f.step == Fetch::Settle) {
        if (g_now - f.since < 1)
            return;
        const auto shape = controls_now(f.ped);
        if ((capture(f.h).size() < 3 || shape.empty()) && g_now - f.since < 5)
            return;  // not dressed yet
        grab_of({f.ped, f.h, w.model, 0, name, true, true});
        if (!g_grab.on)
            return fetch_end(g_say.empty() ? name + " could not be read." : g_say);
        f.step = Fetch::Read;
    } else if (!g_grab.on)  // read and saved, or it was said why not
        fetch_end();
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
    const fs::path gone = people_dir() / L"removed" / (file + ".txt");
    if (p->shipped)  // her own file stays where it is: this one keeps her out
        ec = write_file(gone, [&](std::ostream& f) { people::write(f, *p); }) ? std::error_code() : std::make_error_code(std::errc::io_error);
    else
        fs::rename(people_dir() / (file + ".txt"), gone, ec);
    if (ec)
        return say("Could not remove the file.");
    std::erase_if(g_people, [&](const auto& x) { return x.file == file; });
    say(name + " was removed.");
}
