// Soul Swapper: the head, skin and body of one adult NPC on Lucia. Everything else of hers is the game's.
// Copyright (c) 2026. SPDX-License-Identifier: GPL-3.0-or-later (see LICENSE, NOTICE.md)
// The game layouts, call sequences and the dress hook come from Modmee 0.41.1, built on research by KLVS and Z-ROX.
//
//   game.hpp   the game: memory, natives, outfits, body controls
//   hook.hpp   the jump at the game's one dress routine
//   rule.hpp   what she wears (pure, tested outside the game)
//   people.hpp the people of the bucket (pure), bucket.hpp saving and changing to them
//   iris.hpp   her eye colour; skin.hpp cellulite, tan lines, stretch marks, tone.hpp her skin colour; jiggle.hpp bounce
//   menu.hpp   the menu; view.hpp the picture and the controls while it is open
//   this file  when: the hook's answer, and a check once a second
#include <vise.hpp>
#include <vise_game.hpp>
#include <windows.h>
#include <tlhelp32.h>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdarg>
#include <cstddef>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <mutex>
#include <sstream>
#include <tuple>
#include <utility>
#include "controls.hpp"
#include "game_owned.hpp"
#include "iris_any.hpp"
#include "people.hpp"
#include "rule.hpp"
#include "sites.hpp"
#include "skin_tables.hpp"
#include "face.hpp"

namespace {
#include "game.hpp"
#include "hook.hpp"
bool iris_elsewhere();  // (both.hpp) the other one's eyes hold a colour of ours
#include "iris.hpp"
bool g_loading = true, g_saving = false;  // hands off: a loading screen, a save under way
#include "skin.hpp"
void shapes_while_paused();
#include "jiggle.hpp"
#include "view.hpp"
namespace fs = std::filesystem;
bool ask(uint64_t native)
{
    vise::NativeCall nc{};
    return call(native, nc) && nc.return_bool();
}

// ---- Settings and files (plugins\soulswapper)
struct Config {
    bool enabled = true, camera = true;
    bool remember_salon = false;  // 0.10.0 test: the game's own hair and makeup, never her remembered salon choices
    rule::Settings rule;
    std::map<uint32_t, float> sliders;  // over the salon woman's proportions
};
Config g_cfg;
rule::Donor g_donor;
bool g_plain = false;  // the donor is Lucia herself: always in memory
rule::Kinds g_kinds;
rule::Memory g_memory;
// Her salon choices as the rule may use them: none while remember_salon is off (the file stays as it is).
const rule::Memory& memory()
{
    static const rule::Memory none;
    return g_cfg.remember_salon ? g_memory : none;
}
rule::Learner g_learner;
std::vector<std::pair<uint32_t, float>> g_body;  // the donor's face and body shape
std::map<uint32_t, float> g_shape;               // what is written on her: a person's shape with the user's sliders over it
std::unordered_set<uint32_t> g_mine;             // ... the controls the user set
std::unordered_set<uint32_t> g_back_to;          // ... ours once, the game's again
uint32_t g_kit = 0x3f4d392b;                     // the donor's outfit her pieces come with
fs::path data_dir() { return g_side ? g_dir / L"jason" : g_dir; }  // Jason's files are in a folder of his own
fs::file_time_type g_ini_time{};
uint32_t g_rev = 1;  // counted up when the settings or the memory change

std::string trim(std::string s)
{
    const auto a = s.find_first_not_of(" \t\r\n");
    return a == std::string::npos ? "" : s.substr(a, s.find_last_not_of(" \t\r\n") - a + 1);
}
void set_shape();
// The two keys of the mod, set in soulswapper.ini: a key code in the low 16 bits, Shift / Ctrl / Alt above it. 0: no key.
constexpr uint32_t KEY_SHIFT = 1u << 16, KEY_CTRL = 1u << 17, KEY_ALT = 1u << 18;
uint32_t key_of(std::string s);
std::atomic<uint32_t> g_menu_key{VK_F5}, g_add_key{VK_F3};
// Is this press the key `bind`? Ctrl and Alt have to be as the setting says; Shift only counts where the setting names it.
bool key_hit(uint32_t bind, uint32_t vk, bool shift, bool ctrl, bool alt)
{
    return bind && (bind & 0xffff) == vk && ctrl == ((bind & KEY_CTRL) != 0) && alt == ((bind & KEY_ALT) != 0) && (shift || !(bind & KEY_SHIFT));
}
void read_ini(bool first)
{
    std::error_code ec;
    const auto when = fs::last_write_time(g_dir / L"soulswapper.ini", ec);
    if (ec || (!first && when == g_ini_time))
        return;
    std::ifstream f(g_dir / L"soulswapper.ini");
    if (!f)
        return;  // an editor is writing it: next second
    g_ini_time = when;
    Config c;
    std::string l, section;
    while (std::getline(f, l)) {
        l = trim(l.substr(0, l.find(';')));
        if (l.empty())
            continue;
        if (l[0] == '[') {
            section = l;
            continue;
        }
        const auto eq = l.find('=');
        if (eq == std::string::npos)
            continue;
        const std::string key = trim(l.substr(0, eq)), val = trim(l.substr(eq + 1));
        if (section == "[proportions]") {
            unsigned id = 0;
            float v = 0;
            if (sscanf(key.c_str(), "%x", &id) == 1 && sscanf(val.c_str(), "%f", &v) == 1 && std::isfinite(v) && std::fabs(v) <= 2.f) {
                if (rule::in(GAME_OWNED, id))
                    logf("ini: %08x is a fat or muscle control - the game's, left out", id);
                else
                    c.sliders[id] = v;
            } else
                logf("ini: '%s' not understood", l.c_str());
        } else if (key == "enabled")
            c.enabled = val != "0";
        else if (key == "hide_tattoos")  // (till 0.9.13 "tattoos", which hid them on every install: not read any more)
            c.rule.hide_tattoos = val == "1";
        else if (key == "menu_camera")
            c.camera = val != "0";
        else if (key == "remember_salon")
            c.remember_salon = val == "1";
        else if (key == "menu_key" || key == "add_key") {
            if (const uint32_t k = key_of(val))
                (key == "menu_key" ? g_menu_key : g_add_key).store(k);
            else if (key == "add_key" && (val == "none" || val == "off" || val.empty()))
                g_add_key.store(0);  // no key for it: the menu still has "Save the woman nearest to you"
            else
                logf("ini: %s '%s' is not a key", key.c_str(), val.c_str());
        }
        else if (key == "drop") {
            std::string w;
            std::istringstream s(val);
            while (std::getline(s, w, ','))
                if (unsigned h = 0; sscanf(w.c_str(), "%x", &h) == 1)
                    c.rule.drop.insert(h);
        }
    }
    g_cfg = c;
    if (!first)
        set_shape();
    ++g_rev;
    logf("settings %s: enabled %d, tattoos hidden %d, %zu pieces never on, %zu proportions of yours over %zu of hers; salon choices %s", first ? "read" : "read again", c.enabled,
         c.rule.hide_tattoos, c.rule.drop.size(), c.sliders.size(), g_body.size(), c.remember_salon ? "remembered" : "left to the game");
}
void read_memory()
{
    std::string l;
    unsigned h = 0, v = 0;
    int kind = 0;
    std::ifstream r(data_dir() / L"remembered.txt");
    while (std::getline(r, l))
        if (sscanf(l.c_str(), "past %x", &h) == 1)
            g_memory.past.insert(h);
        else if (sscanf(l.c_str(), "%d %x:%x", &kind, &h, &v) == 3) {
            // old files gave nails and toenails one kind (18): the piece's place, when known, says which it is
            int k = kind;
            if (const uint32_t place = rule::place_of(h))
                for (const auto& p : LOOK_PLACES)
                    if (p.place == place) {
                        k = p.kind;
                        break;
                    }
            if (const int known = g_kinds.of(h); known >= 0)
                k = known;
            if (!rule::salon(k))
                continue;
            g_memory.look[k] = {h, v};
            if (g_kinds.of(h) < 0)
                g_kinds.live[h] = static_cast<uint8_t>(k);
        }
}
bool read_data()
{
    std::string l;
    unsigned h = 0, v = 0;
    std::ifstream d(g_dir / L"donor.txt");
    while (std::getline(d, l)) {
        unsigned long long m = 0;
        if (sscanf(l.c_str(), "core %x:%x", &h, &v) == 2)
            g_donor.core.push_back({h, v});
        else if (sscanf(l.c_str(), "off %x:%x", &h, &v) == 2)
            g_donor.off.insert(h);
        else if (sscanf(l.c_str(), "face %x", &h) == 1)
            g_donor.face = h;
        else if (sscanf(l.c_str(), "model %llx", &m) == 1)
            g_donor.model = m;
    }
    if (const auto why = g_donor.check(); !why.empty()) {
        logf("NOT STARTED: donor.txt - %s", why.c_str());
        return false;
    }
    float x = 0;
    std::ifstream b(g_dir / L"body.txt");
    while (std::getline(b, l))
        if (l[0] != '#' && sscanf(l.c_str(), "%x %f", &h, &x) == 2 && std::isfinite(x) && !rule::in(GAME_OWNED, h))
            g_body.emplace_back(h, x);
    read_memory();
    logf("donor %016llx: %zu pieces go on, %zu never; %zu body controls; %zu salon choices remembered", static_cast<unsigned long long>(g_donor.model), g_donor.core.size(),
         g_donor.off.size(), g_body.size(), g_memory.look.size());
    return true;
}
void write_memory()
{
    const auto file = data_dir() / L"remembered.txt", tmp = data_dir() / L"remembered.tmp";
    std::error_code ec;
    fs::create_directories(data_dir(), ec);
    {
        std::ofstream f(tmp, std::ios::trunc);
        f << "# Her salon choices, kept by the mod: kind piece:variant. past = what she had before.\n";
        char b[64];
        for (const uint32_t h : g_memory.past)
            snprintf(b, sizeof b, "past %08x\n", h), f << b;
        for (const auto& [kind, i] : g_memory.look)
            snprintf(b, sizeof b, "%d %08x:%08x\n", kind, i.h, i.v), f << b;
        if (!f.flush())
            return;
    }
    MoveFileExW(tmp.c_str(), file.c_str(), MOVEFILE_REPLACE_EXISTING);
}

// ---- Outfits of ours, put together and asked for; kept while they may be needed again
struct Out {
    uint32_t state = 0;
    uint8_t look[12] = {};
    Row want;
    double used = 0;
    double photo = 0;  // a menu picture needed it then (0: never): kept ready
    bool stale = false;  // made before the donor's pieces left memory, or its record is gone: never handed over again
};
std::map<int, Out> g_outs;
int g_out_id = 0;
std::map<uint32_t, double> g_refused;  // a piece the game would not take: left out for a minute

// ---- Every Lucia in the world: the played one, the companion, copies in cutscenes, shops and menus
struct Ped {
    uintptr_t ptr = 0;
    vise::NativeHandle h{};
    int on = -1;    // our outfit on her
    int pend = -1;  // ours, waiting for its files
    bool pend_check = true;  // the ped's clothes/styles must still be what the pending outfit was made from
    Row pend_base;           // what she wore besides body/head/skin when the pending outfit was asked for
    double pend_at = 0, seen = 0;
    bool ours = false;    // the last look at her found the donor's body on her
    Item eyes{};          // the eye piece she had on then
    Row tried;            // put on from the check, and how often: never without end
    int tries = 0;
    bool redo = false;    // dressed right, but her skin has to be put together anew
    uint32_t tried_rev = 0;
    double shape_at = 0;
    struct Fight {
        int n = 0, moved = 0;
        double t = 0;
        float gv = 0;
    };
    std::unordered_map<uint32_t, Fight> fights;
    std::unordered_set<uint32_t> let_go;  // controls an animation drives
    std::map<uint32_t, float> natural, wrote;  // what the game had there, and what we put
    std::map<uint32_t, float> games;           // the game's own fat and muscle, as last seen (for the log)
    std::unordered_set<uint32_t> returned;     // given back to the game
    ULONGLONG dressed = 0;                     // when the game last dressed her (the wall clock: the tick's stands still in a pause)
    bool told = false;                         // the log has her proportions in the pause menu
};
std::vector<Ped> g_peds;

SRWLOCK g_mx = SRWLOCK_INIT;          // everything above: the tick holds it, the hook asks for it
std::atomic<ULONGLONG> g_tick_ms{0};  // when the script tick last ran (it stands still while the game's pause menu is open)
void eyes_while_paused();
std::atomic<DWORD> g_owner{0};        // the thread whose tick holds it
std::atomic<DWORD> g_inside{0};       // the thread inside the hook's own work
struct LookNow {  // look at every Lucia and every Jason at the next tick: each has a flag, all are put up together
    std::atomic<uint8_t> v{0};
    void store(bool b) { b ? void(v.store(3)) : void(v.fetch_and(static_cast<uint8_t>(~(1 << g_side)))); }
    bool load() const { return v.load() >> g_side & 1; }
    bool exchange(bool b)
    {
        const bool was = v.fetch_and(static_cast<uint8_t>(~(1 << g_side))) >> g_side & 1;
        if (b)
            store(true);
        return was;
    }
} g_look_now;
double g_next_look = 0, g_lost_since = 0;
std::atomic<uint32_t> g_missed{0}, g_faults{0};
rule::Hold g_have;       // the donor's pieces are in memory (g_have.ready), or asked for again
// The menus' pictures of her. The game dresses a copy that lives a quarter of a second to a few seconds, in a stored look
// that can have no head: ours has to be ready at that moment. The last looks asked for are kept (photos.txt) and ready.
constexpr uintptr_t PHOTO_CALLER = 0x6e853a;
constexpr size_t PHOTOS = 3;
std::vector<Row> g_photos;  // as the game asked, newest last
bool g_photos_new = false;
uint32_t g_photos_rev = 0;
uint32_t g_epoch = 1;    // one more after every load
// While her shape or skin is being changed in the menu she can stand there nude ("View her nude"), and has her clothes back
// after it. Jason too ("View him nude"). Each has a switch and a state of their own (both.hpp swaps them): the mod is at work
// on both every tick, and one's nude view must never undress the other.
bool g_try_out = false;                 // the menu is closed and she stays as it showed her
bool g_nude_on = false;                 // the user's switch
std::atomic<bool> g_nude_now{false};    // ... and the menu is open, or "Test in game"
int g_nude_side = 0;                    // ... for this one: the menu's tab
bool nude_now() { return g_nude_now.load() && g_nude_side == g_side; }
// The man's piece for the lower body Jason has now: his own, or the one nearest the skin colour of another man's body.
uint32_t man_piece_wanted() { return anatomy::man_piece_for(g_plain || !g_donor.ready() ? rule::who->lower : g_donor.lower); }
struct Nude {
    bool on = false;
    uintptr_t ped = 0;
    Row clothes;   // hers, to come back
    Row bare;      // her nipples, vulva and pubic hair (his piece) as the game had them, to come back with the clothes
    int id = -1;   // our outfit without the clothes
} g_nude;
uint32_t g_given = 0, g_later = 0, g_back = 0, g_emptied = 0, g_lost = 0, g_own = 0;

Ped* ped_of(uintptr_t p, bool add)
{
    for (auto& x : g_peds)
        if (x.ptr == p)
            return &x;
    if (!add || g_peds.size() >= 32)
        return nullptr;
    g_peds.push_back({});
    g_peds.back().ptr = p;
    return &g_peds.back();
}
bool out_used(int id)
{
    if (const auto o = g_outs.find(id); o != g_outs.end() && o->second.photo > 0)
        return true;
    return std::any_of(g_peds.begin(), g_peds.end(), [&](const Ped& p) { return p.on == id || p.pend == id; });
}
void out_release(const Out& o)
{
    if (state_is(o.state, o.look))
        release_raw(o.state), ++g_back;
    else  // a load has emptied it already: its place may be another outfit's now
        ++g_emptied;
}
void out_stale(int id)
{
    const auto o = g_outs.find(id);
    if (o == g_outs.end())
        return;
    o->second.stale = true, o->second.photo = 0, o->second.used = g_now;  // given back later: she may still have it on
    for (auto& p : g_peds) {
        if (p.on == id)
            p.on = -1;
        if (p.pend == id)
            p.pend = -1;
    }
}
// The game no longer knows the donor's pieces: what was made of them would go on without her face or legs.
void lose_donor(uint32_t piece)
{
    if (!g_have.ready || g_plain)
        return;
    g_have.lost(g_now), ++g_lost;
    for (auto& [id, o] : g_outs)
        if (rule::has(o.want, g_donor.head))
            out_stale(id);
    logf("the donor's pieces left memory (%08x is not known) - asked for again", piece);
}
// Asked of the game itself, before anything of hers is handed over: a load or a switch lets her go at any moment.
bool donor_here()
{
    if (!g_have.ready)
        return false;
    if (g_plain)
        return true;
    for (const auto& i : g_donor.core)
        tag_allow(i.h, i.v);
    const int bad = refused_raw(g_donor.core.data(), static_cast<uint32_t>(g_donor.core.size()));
    if (bad >= 0)
        lose_donor(g_donor.core[bad].h);
    return g_have.ready;
}
namespace owners { void need(uint32_t h, bool missed); }
// Our outfit of these pieces: its number, or -1. A piece the game refuses is left out, unless it is the donor's.
int out_for(Row want)
{
    if (!g_have.ready && rule::has(want, g_donor.head))
        return -1;
    const auto refused = [](uint32_t h) {
        const auto r = g_refused.find(h);
        return r != g_refused.end() && g_now - r->second < 60 && !rule::has(g_donor.core, h);
    };
    // nipples the game does not have in memory now (their owner is not loaded): Lucia's own, which are there with her
    for (auto& i : want)
        if (rule::nipple(i.h) && i.h != anatomy::LUCIA_NIPPLES && refused(i.h))
            i = {anatomy::LUCIA_NIPPLES, 0x44e21c90};
    std::erase_if(want, [&](const Item& i) { return refused(i.h); });
    for (const auto& i : want)  // its tag, also for an outfit made before and used again
        if (rule::lower_piece(i.h))
            tag_allow(i.h, i.v);
    for (int tries = 0; tries < 6; ++tries) {
        for (auto& [id, o] : g_outs)
            if (!o.stale && o.want == want) {
                const int f = fits_raw(o.look, nullptr);
                if (f == 0 || f == -3) {  // a load has thrown its record away: made anew below
                    out_stale(id);
                    break;
                }
                o.used = g_now;
                return id;
            }
        if (g_outs.size() >= 16) {
            auto old = g_outs.end();
            for (auto it = g_outs.begin(); it != g_outs.end(); ++it)
                if (!out_used(it->first) && (old == g_outs.end() || it->second.used < old->second.used))
                    old = it;
            if (old == g_outs.end())
                return -1;
            out_release(old->second);
            g_outs.erase(old);
        }
        Out o;
        uint32_t bad = 0;
        for (const auto& i : want)
            tag_allow(i.h, i.v);
        const int made = want.size() > OUTFIT_MAX ? 0 : make_raw(want.data(), static_cast<uint32_t>(want.size()), o.look, &o.state, &bad);
        if (made == 1) {
            o.want = want, o.used = g_now;
            g_outs[++g_out_id] = o;
            return g_out_id;
        }
        if (made != -1 || bad >= want.size())
            return -1;
        const uint32_t h = want[bad].h;
        if (rule::has(g_donor.core, h)) {
            lose_donor(h);
            return -1;
        }
        g_refused[h] = g_now;
        owners::need(h, true);
        if (rule::nipple(h) && h != anatomy::LUCIA_NIPPLES && !rule::has(want, anatomy::LUCIA_NIPPLES)) {
            logf("the game refused nipples %08x (not in memory) - Lucia's own instead", h);
            want[bad] = {anatomy::LUCIA_NIPPLES, 0x44e21c90};
            continue;
        }
        logf("the game refused %08x - left out", h);
        want.erase(want.begin() + bad);
    }
    return -1;
}
bool body_piece(uint32_t h);  // defined below (also used to compare only the pieces other than body/head/skin)
bool same_pieces(Row a, Row b)
{
    const auto less = [](const Item& x, const Item& y) { return x.h == y.h ? x.v < y.v : x.h < y.h; };
    std::sort(a.begin(), a.end(), less), std::sort(b.begin(), b.end(), less);
    return a == b;
}
// What a look wears besides the body, head and skin: clothes, hair, make-up and the other style slots.
Row dressed_parts(const Row& r)
{
    Row out;
    out.reserve(r.size());
    for (const auto& i : r)
        if (!body_piece(i.h))
            out.push_back(i);
    return out;
}
std::string diff(const Row& from, const Row& to)
{
    std::string s;
    char b[16];
    for (const auto& i : from)
        if (!rule::has(to, i.h))
            snprintf(b, sizeof b, "-%08x ", i.h), s += b;
    for (const auto& i : to)
        if (!rule::has(from, i.h))
            snprintf(b, sizeof b, "+%08x ", i.h), s += b;
    return s;
}
// Layers the user keeps on every body (a scar, a drawn-on mark), whoever's they are. They are no part of the donor: the game
// may not have one in memory, and then it is left out for a while (out_for) and the body stays whole.
std::vector<people::Piece> g_kept;
// The one switch over all the others: Lucia's own weight and muscle on every woman and character. Nothing of theirs is forgotten.
bool g_own_weight = false;
bool muted(const people::Piece& k) { return g_own_weight && people::build_place(k.place); }
uint32_t place_now(uint32_t h);
bool is_kept(uint32_t h) { return std::any_of(g_kept.begin(), g_kept.end(), [&](const auto& k) { return k.h == h; }); }
Row with_kept(Row r)
{
    if (r.empty())
        return r;
    for (const auto& k : g_kept) {
        if (muted(k)) {
            std::erase_if(r, [&](const Item& i) { return i.h == k.h; });
            continue;
        }
        // a layer of the woman's own at that place, which came with her body, goes before it
        const bool taken = std::any_of(g_donor.core.begin(), g_donor.core.end(), [&](const Item& i) { return i.h != k.h && place_now(i.h) == k.place; });
        if (taken && !rule::has(g_donor.core, k.h))
            std::erase_if(r, [&](const Item& i) { return i.h == k.h; });
        else if (!taken && !rule::has(r, k.h))
            r.push_back({k.h, k.v});
    }
    return r;
}
// Given up on by the game a moment ago: not a reason to dress her again.
bool given_up(uint32_t h)
{
    const auto r = g_refused.find(h);
    return r != g_refused.end() && g_now - r->second < 60;
}
// Lucia's own shape, the piece the game last had on her. It makes way for a woman's build and for the nude view's undressed
// skin, and comes back after them. Nothing is made up: a Lucia never seen with one gets none.
Item g_her_shape{};
bool nude_skin(uint32_t h);
#include "hair.hpp"
// Whose row it is: hers as the game has it now; an old one, that says nothing about now; or that of a copy the mod made. The
// game makes such a copy with the shape Lucia started with, whatever she has become: hers goes on it, never the other way.
enum class From { Her, Old, Copy };
From from_of(uintptr_t ped);
// The game draws one kind of body on the whole of her: that of the first piece in the row that names one. Her shape piece names
// one, for the muscles of that weight and strength, and so do the kinds of "Body skin": the user's choice goes first, or it
// shows only while she has the shape she started with (0x2792478 in 1.0.2.1).
Row choice_first(Row r)
{
    if (!g_side && skin::g_body_variant.load() && std::any_of(r.begin(), r.end(), [](const Item& i) { return body_variants::known(i.h); }))
        std::stable_partition(r.begin(), r.end(), [](const Item& i) { return !rule::body_shape(i.h); });
    return r;
}
Row with_shape(const Row& game, Row r, From from)
{
    if (r.empty())
        return r;
    if (from == From::Copy && g_her_shape.h)
        for (auto& i : r)
            if (rule::body_shape(i.h) && !rule::has(g_donor.core, i.h) && !is_kept(i.h) && !(g_nude.on && nude_skin(i.h)))
                i = g_her_shape;
    for (const auto& i : game)
        if (from == From::Her && rule::body_shape(i.h) && !rule::has(g_donor.core, i.h) && !is_kept(i.h) && !g_donor.off.count(i.h) && !(g_nude.on && nude_skin(i.h)))
            g_her_shape = i;
    if (std::any_of(g_kept.begin(), g_kept.end(), [&](const auto& k) { return rule::body_shape(k.h) && rule::has(r, k.h); }))
        std::erase_if(r, [](const Item& i) { return rule::body_shape(i.h) && !is_kept(i.h); });
    else if (g_her_shape.h && !g_cfg.rule.drop.count(g_her_shape.h) && !rule::brings_shape(g_donor) && std::none_of(r.begin(), r.end(), [](const Item& i) { return rule::body_shape(i.h); }))
        r.insert(r.begin(), g_her_shape);
    return choice_first(std::move(r));
}
Row wanted(const Row& game, From from = From::Her)
{
    const Row r = with_kept(rule::dress(game, g_learner.trusted(game, g_epoch, g_donor, g_kinds), g_donor, g_cfg.rule, g_kinds, memory()));
    return with_shape(game, with_hair(game, r, from == From::Her, from == From::Copy), from);
}

void keep_photo(int id)
{
    g_outs[id].photo = g_now > 0 ? g_now : 0.001;
    for (;;) {
        size_t n = 0;
        Out* old = nullptr;
        for (auto& [k, o] : g_outs)
            if (o.photo > 0 && (++n, !old || o.photo < old->photo))
                old = &o;
        if (n <= PHOTOS)
            return;
        old->photo = 0;
    }
}
// Whole and ready now: in the same clothes, else the one used last. -1: none.
int ready_photo(const Row& game, uint64_t token)
{
    const Row clothes = rule::clothes_of(game, g_kinds);
    int best = -1;
    bool same = false;
    for (const auto& [id, o] : g_outs) {
        if (o.stale || !rule::worn(o.want, g_donor, g_cfg.rule, g_kinds) || fits_raw(o.look, &token) != 1)
            continue;
        const bool s = rule::clothes_of(o.want, g_kinds) == clothes;
        if (best < 0 || (s && !same) || (s == same && o.used > g_outs[best].used))
            best = id, same = s;
    }
    return best;
}
void read_photos()
{
    std::ifstream f(data_dir() / L"photos.txt");
    std::string l;
    while (std::getline(f, l)) {
        Row r;
        std::istringstream s(l);
        for (std::string w; s >> w;)
            if (Item i; sscanf(w.c_str(), "%x:%x", &i.h, &i.v) == 2)
                r.push_back(i);
        if (!r.empty() && r.size() <= OUTFIT_MAX && g_photos.size() < PHOTOS)
            g_photos.push_back(r);
    }
}
// On the tick: the pictures' outfits asked for ahead, again when her salon choices or the settings change.
void prime_photos()
{
    if (g_photos_new) {
        g_photos_new = false;
        std::error_code ec;
        fs::create_directories(data_dir(), ec);
        std::ofstream f(data_dir() / L"photos.txt", std::ios::trunc);
        char b[24];
        for (const auto& r : g_photos) {
            for (const auto& i : r)
                snprintf(b, sizeof b, "%08x:%08x ", i.h, i.v), f << b;
            f << "\n";
        }
    }
    if (g_photos_rev == g_rev)
        return;
    g_photos_rev = g_rev;
    for (const auto& r : g_photos)
        if (const Row want = wanted(r, From::Old); !want.empty())
            if (const int id = out_for(want); id >= 0)
                keep_photo(id);
}

// ---- The hook: the game dresses a ped. On the game's thread; no natives here.
alignas(16) uint8_t g_slots[16][16];
uint32_t g_slot = 0;
void hand(HookRegs* r, const Out& o)
{
    uint8_t* s = g_slots[g_slot++ % 16];
    memcpy(s, o.look, 12);
    memset(s + 12, 0, 4);
    r->rdx = reinterpret_cast<uint64_t>(s);
}
// The donor is out of memory: the game's outfit goes on as it is if it has Lucia's own whole body, else hers is put into it.
void answer_own(HookRegs* r, uintptr_t ped, uint64_t token, const Row& game)
{
    if (rule::own_whole(game))
        return;
    const Row want = rule::own(game, g_donor, g_cfg.rule, g_kinds, memory());
    Ped* p = ped_of(ped, true);
    if (want.empty() || !p)
        return;
    p->seen = g_now, p->tries = 0, p->ours = false;
    const int id = out_for(want);
    if (id < 0)
        return;
    const bool now = fits_raw(g_outs[id].look, &token) == 1;
    if (now)
        hand(r, g_outs[id]), p->on = id;
    else
        p->pend = id, p->pend_at = g_now, p->pend_check = true, p->pend_base = dressed_parts(game);
    ++g_own;
    logf("dressed %p: the donor is not in memory and the game's outfit has no whole body - Lucia's own %s: %s", reinterpret_cast<void*>(ped), now ? "at once" : "follows",
         diff(game, want).c_str());
}
void answer(HookRegs* r, uintptr_t ped, uint64_t token, bool photo)
{
    g_look_now.store(true);
    if (Ped* p = ped_of(ped, false); p && p->pend >= 0) {
        // The game asks again for the very outfit we gave it while the new one loads: an echo, not a change.
        const auto on = g_outs.find(p->on);
        if (on != g_outs.end() && !memcmp(on->second.look, reinterpret_cast<const uint8_t*>(r->rdx), 12))
            return;
        p->pend = -1;  // older than this change, whatever we do about it below
    }
    if (!g_cfg.enabled || g_loading || (g_saving && !photo) || !ped_live(ped))
        return;
    static Item raw[OUTFIT_MAX];  // (under g_mx)
    uint32_t n = 0;
    if (!read_raw(reinterpret_cast<const uint8_t*>(r->rdx), raw, &n) || !n)
        return;
    const Row game(raw, raw + n);
    if (!donor_here()) {
        if (!g_saving && !rule::foreign(game))
            answer_own(r, ped, token, game);
        return;
    }
    const Row want = wanted(game, from_of(ped));
    Ped* p = ped_of(ped, true);
    if (want.empty() || !p)
        return;
    p->seen = g_now, p->tries = 0, p->dressed = GetTickCount64(), p->told = false;
    if (photo && (g_photos.empty() || g_photos.back() != game)) {
        std::erase(g_photos, game);
        g_photos.push_back(game);
        if (g_photos.size() > PHOTOS)
            g_photos.erase(g_photos.begin());
        g_photos_new = true;
    }
    if (same_pieces(want, game) && choice_first(game) == game) {
        p->on = -1, p->ours = p->ours || rule::has(want, g_donor.head);
        return;
    }
    if (g_saving) {  // a picture during a save (its copy is no part of the save): one that is ready, nothing new asked for
        if (const int ready = ready_photo(game, token); ready >= 0) {
            hand(r, g_outs[ready]);
            p->on = ready, p->ours = true;
            ++g_given;
            logf("menu picture during a save: %zu pieces that were ready", g_outs[ready].want.size());
        }
        return;
    }
    const int id = out_for(want);
    if (id < 0)
        return;
    if (photo)
        keep_photo(id);
    if (fits_raw(g_outs[id].look, &token) == 1) {
        hand(r, g_outs[id]);
        p->on = id, p->ours = true;
        ++g_given;
        logf("dressed %p (%s): given ours at once, %u -> %zu pieces: %s", reinterpret_cast<void*>(ped), ped == player_ptr() ? "played" : "copy or companion", n, want.size(),
             diff(game, want).c_str());
        return;
    }
    // files still loading: keep the last outfit only when its clothes and styles are the same (a body-only change),
    // so a garment she just switched off never flashes back while the new one loads
    if (photo)
        if (const int ready = ready_photo(game, token); ready >= 0)
            p->on = ready;
    const auto was = g_outs.find(p->on);
    bool keep = was != g_outs.end() && fits_raw(was->second.look, &token) == 1;
    if (keep && !photo) {
        // Keep the last look while the new files load unless this was only taking pieces off or changing their
        // style: that must not flash back the garment or style she just changed. A different outfit preview
        // (new pieces) keeps the whole previous look so the player's skin never disappears while it loads.
        const Row before = dressed_parts(was->second.want), after = dressed_parts(want);
        if (!same_pieces(before, after))
            keep = std::any_of(after.begin(), after.end(), [&](const Item& i) { return !rule::has(before, i.h); });
    }
    if (keep)
        hand(r, was->second);
    p->pend = id, p->pend_at = g_now, p->pend_check = !keep, p->pend_base = dressed_parts(game);
    ++g_later;
    logf("dressed %p (%s): ours follows when its files are in%s, %u -> %zu pieces: %s", reinterpret_cast<void*>(ped), ped == player_ptr() ? "played" : "copy or companion",
         keep ? " (the last one stays till then)" : "", n, want.size(), diff(game, want).c_str());
}
void enter(int side);
bool untouched();
struct Side {  // the mod is about this one for a while, then about whoever it was about before
    const int was = g_side;
    explicit Side(int side) { enter(side); }
    ~Side() { enter(was); }
    Side(const Side&) = delete;
};
template <class F>
void both_sides(F f)  // Lucia, then Jason
{
    for (const int side : {0, 1}) {
        const Side one(side);
        f();
    }
}
void eyes_follow_both(double now, double every) { both_sides([&] { iris::follow_all(now, every); }); }
void answer_safe(HookRegs* r, uintptr_t ped, uint64_t token, bool photo)
{
    try {
        const int side = side_of(ped);
        if (side < 0)  // gone in this very moment
            return;
        const Side one(side);
        if (!untouched())
            answer(r, ped, token, photo);
    } catch (...) {
        g_faults.fetch_add(1);
    }
}
bool lock_wait()  // the tick is over in well under a millisecond; never more than 4 ms, the game must not hang
{
    LARGE_INTEGER f, a, b;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&a);
    for (;;) {
        if (TryAcquireSRWLockExclusive(&g_mx))
            return true;
        QueryPerformanceCounter(&b);
        if ((b.QuadPart - a.QuadPart) * 1000 >= f.QuadPart * 4)
            return false;
        SwitchToThread();
    }
}
void on_dress(HookRegs* r)
{
    const uintptr_t ped = r->rcx;
    if (side_of(ped) < 0)
        return;
    const DWORD tid = GetCurrentThreadId();
    if (g_owner.load() == tid || g_inside.load() == tid)
        return;  // our own put-on
    uint8_t look[12];
    if (r->rdx < 0x10000 || !safe_read(r->rdx, look, 12) || (look[8] & 0xF) == 1)
        return;  // one piece added on top (a bag, a parachute): the game's
    if (!lock_wait()) {
        g_missed.fetch_add(1);
        g_look_now.store(true);
        return;
    }
    g_inside.store(tid);
    uint64_t token = 0, caller = 0;
    rd(reinterpret_cast<uintptr_t>(r) + sizeof(HookRegs), caller);
    rd(reinterpret_cast<uintptr_t>(r) + sizeof(HookRegs) + 0x28, token);
    answer_safe(r, ped, token, caller == g_base + PHOTO_CALLER && ped != player_ptr());
    g_inside.store(0);
    ReleaseSRWLockExclusive(&g_mx);
}
void hook_cb(HookRegs* r)
{
    __try {
        on_dress(r);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_faults.fetch_add(1);
        if (g_inside.load() == GetCurrentThreadId()) {
            g_inside.store(0);
            ReleaseSRWLockExclusive(&g_mx);
        }
    }
}

// ---- The donor's model and pieces, held in memory
void body_missing(uint32_t h);
uint32_t g_hold = NO_COLL;
uint16_t g_model_word = 0;
uint32_t g_model_id = INVALID_MODEL;
IdOut g_model_outfit{};
std::array<uint8_t, 12> g_hold_look{};
double g_hold_next = 0;
void hold_donor()
{
    if (g_plain) {
        if (!g_have.ready && !g_loading)
            g_have.ready = true, ++g_rev, g_look_now.store(true);
        return;
    }
    if (g_now < g_hold_next)
        return;
    if (g_have.ready) {
        g_hold_next = g_loading ? 0 : g_now + 0.25;  // looked at as soon as the loading screen is gone
        if (g_loading || donor_here())
            return;
    }
    g_hold_next = g_now + 0.05;
    if (!g_model_word) {
        g_hold_next = g_now + 0.25;
        g_model_id = model_id_of(g_donor.model);
        const uint32_t kit = g_model_id == INVALID_MODEL ? 0 : first_outfit(g_donor.model, g_kit);
        if (!kit || !model_outfit_id(g_model_id, kit, g_model_outfit))
            return;  // the game's model list is not there yet
        g_model_word = request_model_wearing(g_model_id, g_model_outfit);
        g_have.since = g_now, g_have.next = g_now + 2;
        logf("asked for the donor's model with outfit %08x (request %04x)", kit, g_model_word);
        return;
    }
    // The old request went with the game's script and its number may be another's by now: replaced, never given back.
    if (g_have.ask(g_now, g_loading)) {
        const uint16_t w = request_model_wearing(g_model_id, g_model_outfit);
        if (w & MODEL_REQUEST_INDEX_MASK)
            g_model_word = w;
        if (coll_valid(g_hold) && state_is(g_hold, g_hold_look.data()))
            request_raw(g_hold);
    }
    if (!model_outfit_loaded(g_model_id, g_model_outfit))
        return;
    for (const auto& i : g_donor.core)
        tag_allow(i.h, i.v);
    if (const int bad = refused_raw(g_donor.core.data(), static_cast<uint32_t>(g_donor.core.size())); bad != -1) {
        if (bad >= 0 && !g_loading)
            body_missing(g_donor.core[bad].h);
        return;
    }
    if (coll_valid(g_hold) && !state_is(g_hold, g_hold_look.data()))
        g_hold = NO_COLL;  // emptied by a load
    if (!coll_valid(g_hold)) {
        g_hold = coll_new();
        size_t in = 0;
        for (const auto& i : g_donor.core)
            in += coll_insert(g_hold, i) ? 1 : 0;
        if (!coll_valid(g_hold) || in != g_donor.core.size() || !request_raw(g_hold)) {
            coll_release(g_hold);
            g_hold = NO_COLL;
            g_hold_next = g_now + 0.5;
            logf("the game took %zu of %zu pieces of the donor's - asked again", in, g_donor.core.size());
            return;
        }
        state_look(g_hold, g_hold_look.data());
    }
    g_have.ready = true;
    ++g_rev;  // what was given up on is tried again, the pictures are made anew
    g_look_now.store(true);
    logf("the donor's pieces are in memory (%.1f s)", g_now - g_have.since);
}

#include "bucket.hpp"
#include "copy.hpp"
#include "owners.hpp"
#include "both.hpp"
#include "menu.hpp"

// ---- The tick
void world_state()
{
    static bool was = true, black = false;
    const bool screen = ask(nat::GET_IS_LOADING_SCREEN_ACTIVE), dark = ask(nat::IS_SCREEN_FADED_OUT);
    const bool save = ask(nat::IS_SAVE_IN_PROGRESS) || ask(nat::IS_AUTOSAVE_QUEUED);
    if (g_saving && !save)  // what the game changed meanwhile (she goes to bed: a save) is looked at now
        g_look_now.store(true);
    g_loading = screen, g_saving = save;
    if (screen && !was)
        ++g_epoch, nude_off_both(), logf("loading screen");
    if ((was && !screen) || (black && !dark))
        g_look_now.store(true), both_sides([] { iris::again(1.0); });
    was = screen, black = dark;
}
// ---- A load. The game clears every texture pool that came after its start and stops itself (a breakpoint) if one is still in
// use. Our eye colours are such pools, and the tick does not always get to see the loading screen first: so this hangs on the
// routine that begins the clearing (its list of things to end, and 8 for "a load").
const Site S_SESSION{0x02225CC0, {0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83, 0xec, 0x20, 0x48, 0x89, 0xcf}};
constexpr uintptr_t RVA_SESSION = 0x07127458;
Hook* g_session = nullptr;
void session_ends()
{
    const bool eyes = iris::t.entry != 0, his = iris_elsewhere();
    ++g_epoch, g_loading = true, nude_off_both();
    for (const int side : {0, 1}) {
        const Side one(side);
        g_her_shape = {}, g_hair.own.clear();
        for (bool& b : g_hair.gone)
            b = false;
        iris::reset();  // both: the game stops itself at a load that finds one still in use
        iris::again(1.5);
    }
    iris::quiet = g_now + 1.5;
    g_look_now.store(true);
    logf("a load begins: %s", eyes || his ? "the eye textures of ours are given back first" : "no eye texture of ours is in use");
}
void session_safe()
{
    try {
        session_ends();
    } catch (...) {
        g_faults.fetch_add(1);
    }
}
void session_locked()
{
    const DWORD tid = GetCurrentThreadId();
    if (g_owner.load() == tid || g_inside.load() == tid)
        return session_safe();
    for (int i = 0; i < 500; ++i, Sleep(1))
        if (TryAcquireSRWLockExclusive(&g_mx)) {
            g_inside.store(tid);
            session_safe();
            g_inside.store(0);
            ReleaseSRWLockExclusive(&g_mx);
            return;
        }
    g_faults.fetch_add(1);
}
void session_cb(HookRegs* r)
{
    if (r->rcx != g_base + RVA_SESSION || static_cast<uint32_t>(r->rdx) != 8)
        return;
    __try {
        session_locked();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_faults.fetch_add(1);
        if (g_inside.load() == GetCurrentThreadId()) {
            g_inside.store(0);
            ReleaseSRWLockExclusive(&g_mx);
        }
    }
}
void put_on(Ped& p, int id, const char* why)
{
    const Out& o = g_outs[id];
    uint64_t a = 0;
    uint32_t b = 0;
    memcpy(&a, o.look, 8), memcpy(&b, o.look + 8, 4);
    vise::NativeCall nc{};
    nc.push_handle(p.h);
    nc.push_u64(a);
    nc.push_u64(b);
    nc.push_bool(false);
    const bool ok = call(nat::APPLY_INVENTORY_ITEM_TO_PED, nc) && nc.return_bool();
    p.pend = -1;
    if (ok)
        p.on = id;
    logf("put on %p: %zu pieces after %.2f s (%s)%s", reinterpret_cast<void*>(p.ptr), o.want.size(), g_now - p.pend_at, why, ok ? "" : " - the game said no");
}
void write_shape(Ped& p, bool played)
{
    if (!p.ours || g_now < p.shape_at)
        return;
    // At every tick, copies too: a cutscene shows a copy of her, and the game puts its own proportions back on it now and
    // then (at a cut, or a fat or muscle control every few seconds). At four times a second they showed for up to a
    // quarter of one, a head that grew and shrank, and a fight with an animation never ended for a slider of the user's
    // (45 writes in 3 s let go of one; four a second never get there): she "pulsed" through the cutscenes of 0.10.0.
    p.shape_at = 0;
    (void)played;
    const uintptr_t store = store_of(p.ptr);
    if (!store)
        return;
    int moved = 0;
    std::string how;
    for (const Dof& c : controls_of(store)) {
        if (rule::in(GAME_OWNED, c.id)) {  // never ours: does the game itself change them?
            const float v = c.has ? c.value : 0.f;
            if (const auto was = p.games.find(c.id); was != p.games.end() && std::fabs(v - was->second) > 0.1f && moved++ < 6) {
                char b[48];
                snprintf(b, sizeof b, " %08x %.2f>%.2f", c.id, was->second, v), how += b;
            }
            p.games[c.id] = v;
        }
        const auto want = g_shape.find(c.id);
        const auto put = p.wrote.find(c.id);
        if (put == p.wrote.end() ? want != g_shape.end() && !p.natural.count(c.id) : std::fabs(c.value - put->second) > 1e-3f) {
            static std::map<uint32_t, double> told;  // once in ten seconds each: the game may do it at every frame
            if (put != p.wrote.end() && g_mine.count(c.id) && std::fabs(c.value - put->second) > 0.05f && g_now >= told[c.id])
                told[c.id] = g_now + 10, logf("shape: the game moved control %08x (a slider of the user's) from our %.3f to %.3f on %p", c.id, put->second, c.has ? c.value : 0.f, reinterpret_cast<void*>(p.ptr));
            p.natural[c.id] = c.has ? c.value : 0.f;  // the game's own, as it is now
        }
        if (want == g_shape.end()) {
            if (put != p.wrote.end() && g_back_to.count(c.id) && p.returned.insert(c.id).second) {
                logf("shape: control %08x back to the game's %.3f on %p (it had %.3f of ours)", c.id, p.natural.count(c.id) ? p.natural[c.id] : 0.f, reinterpret_cast<void*>(p.ptr), put->second);
                set_param(store, c.id, p.natural.count(c.id) ? p.natural[c.id] : 0.f);
                p.wrote.erase(c.id);
            }
            continue;
        }
        if (p.let_go.count(c.id) || (c.has && std::fabs(c.value - want->second) < 1e-4f))
            continue;
        auto& f = p.fights[c.id];
        if (g_now - f.t > 3)
            f = {0, 0, g_now, c.value};
        else if (std::fabs(c.value - f.gv) > 1e-4f)
            ++f.moved, f.gv = c.value;
        const bool mine = g_mine.count(c.id) != 0;
        if (++f.n > 45 || (!mine && f.n > 8 && f.moved >= 3)) {
            p.let_go.insert(c.id);
            logf("control %08x is moved by the game's animation - left to it on %p", c.id, reinterpret_cast<void*>(p.ptr));
            continue;
        }
        set_param(store, c.id, want->second);
        p.wrote[c.id] = want->second, p.returned.erase(c.id);
    }
    if (moved)
        logf("shape: the game changed %d of her fat and muscle controls on %p:%s", moved, reinterpret_cast<void*>(p.ptr), how.c_str());
}
// Which part of her a piece covers, by its place on the body: 1 chest, 2 hips, 3 both. Open jackets and vests do not count.
int cover_of(uint32_t place)
{
    switch (place) {
    case 0x1fa32872: case 0xac82ad6b: case 0xe067789f: case 0x596dbab8: return 3;  // swimsuits, dresses, whole outfits
    case 0x1b3e549c: case 0x34596ce1: case 0x3f50f104: case 0x690ffee0: case 0x70d4be6a: case 0x96b79275: case 0xa997270c: case 0xb7174333: return 1;
    case 0x1d4c528a: case 0x4e347dc1: case 0x768bc00a: case 0x917311a8: case 0xa0e3ab7f: return 2;
    default: return 0;
    }
}
uint32_t place_now(uint32_t h)  // the game's word, else the tables'; kept once known
{
    static std::unordered_map<uint32_t, uint32_t> known;
    if (const auto it = known.find(h); it != known.end())
        return it->second;
    if (const uint32_t p = g_base ? iris::place_of(h) : 0)
        return known[h] = p;
    return people::known_place(h);
}
bool body_piece(uint32_t h) { return rule::anatomy_piece(h) || rule::has(g_donor.core, h) || rule::has(rule::who->body, h) || rule::has(rule::who->own, h) || rule::in(tables::HEADS, h) || rule::in(tables::BODY_MESHES, h); }
// Clothes, and what lies under them without being in any list of clothes: it can hold the very place a bikini needs.
bool garment(uint32_t h)
{
    if (g_kinds.clothing(h))
        return true;
    if (rule::body_shape(h) && !nude_skin(h))  // how fat and fit she is
        return false;
    if (g_kinds.of(h) >= 0 || body_piece(h) || is_kept(h))  // (her other layers the user switched on are her body)
        return false;
    const uint32_t place = place_now(h);
    if (rule::tattoo_place(place))  // hers, from a shop or a mod: it stays on her skin
        return false;
    return cover_of(place) != 0 || people::place_kind(place) == 0;
}
Row garments(const Row& r)
{
    Row c;
    std::copy_if(r.begin(), r.end(), std::back_inserter(c), [](const Item& i) { return garment(i.h); });
    return c;
}
Row in_clothes(Row r, const Row& clothes)
{
    std::erase_if(r, [](const Item& i) { return garment(i.h); });
    for (const auto& i : clothes)
        if (!rule::has(r, i.h))
            r.push_back(i);
    return r;
}
std::string with_places(const Row& r)
{
    std::string s;
    char b[32];
    for (const auto& i : r)
        snprintf(b, sizeof b, " %08x@%08x", i.h, place_now(i.h)), s += b;
    return s;
}
// Lucia's undressed skin, as the game puts it on her in the shower: the layer with her nipples' and pubic detail (place
// 0458b227) and 22a15897 (place 1e047664). Clothes to the game's lists; here they are skin.
constexpr Item NUDE_SKIN[] = {{0x7998a2d4, 0x44e21c90}, {0x22a15897, 0x44e21c90}};
constexpr uint32_t NUDE_PLACE[] = {0x0458b227, 0x1e047664};
bool nude_skin(uint32_t h) { return std::any_of(std::begin(NUDE_SKIN), std::end(NUDE_SKIN), [&](const Item& i) { return i.h == h; }); }
// A piece of a woman's skin over a part of her body (the game's group): by her saved file, else by the game's catalogue.
bool body_skin(uint32_t h)
{
    if (const people::Person* p = person(g_look); p && p->groups.count(h))
        return p->groups.at(h) == people::GROUP_BODY_SKIN;
    static std::unordered_map<uint32_t, uint32_t> known;
    if (const auto it = known.find(h); it != known.end())
        return it->second == people::GROUP_BODY_SKIN;
    const uint32_t g = g_base ? iris::group_of(h) : 0;
    if (g)
        known[h] = g;
    return g == people::GROUP_BODY_SKIN;
}
// Clothes the game itself would call so: of its lists, or at a place that covers her. Not a layer of hers it cannot place.
bool real_clothes(uint32_t h) { return g_kinds.clothing(h) || cover_of(place_now(h)) != 0; }
// What she has but her clothes; what they hid shows, as the game has it when she undresses: her nipples (the rule makes them
// the ones that fit the donor's body), her pubic hair and the skin under her clothes. Lucia's undressed skin only where the
// woman has none of her own: her own piece at that place (a pregnant belly, a dancer's own layer) or her own body skin stays,
// and the nipple layer gives way to the one of the areola picker (the woman's own nipple colour, or the user's).
Row nude_man(const Row& row);
Row nude(const Row& row)
{
    if (rule::who->man)
        return nude_man(row);
    Row r;
    for (const auto& i : row)
        if (!garment(i.h) && !rule::anatomy_piece(i.h))
            r.push_back(i);
    const auto hers = [&](const Item& i) { return !rule::has(LUCIA_BODY, i.h) && !rule::has(LUCIA_OWN, i.h) && !nude_skin(i.h); };
    const bool own_top = skin::g_pick[skin::PICK_AREOLA][1].load() != 0;
    // The game's undressed shape goes with the slim Lucia it starts with. One she got by weight or training stays, or it would not show.
    const bool changed = std::any_of(r.begin(), r.end(), [&](const Item& i) { return rule::body_shape(i.h) && hers(i); });
    const bool own_skin = changed || rule::brings_shape(g_donor) || std::any_of(r.begin(), r.end(), [&](const Item& i) { return hers(i) && !is_kept(i.h) && body_skin(i.h); });
    Row add{{anatomy::LUCIA_NIPPLES, 0x44e21c90}, {anatomy::LUCIA_BODY_HAIR, 0x44e21c90}};
    for (size_t k = 0; k < std::size(NUDE_SKIN); ++k) {
        const bool taken = std::any_of(r.begin(), r.end(), [&](const Item& i) { return hers(i) && place_now(i.h) == NUDE_PLACE[k]; });
        if (!taken && !(k == 0 ? own_top : own_skin))
            add.push_back(NUDE_SKIN[k]);
    }
    std::erase_if(r, [](const Item& i) { return nude_skin(i.h); });
    if (rule::has(add, NUDE_SKIN[1].h))  // her undressed shape in place of her dressed one, as the game does it
        std::erase_if(r, [&](const Item& i) { return rule::body_shape(i.h) && !hers(i); });
    r.insert(r.end(), add.begin(), add.end());
    return r;
}
// Jason as the game has him in the shower: all but his clothes, with the man's piece that fits the lower body he has. His own
// is in his outfit always; another man's body of another skin colour gets the one nearest its colour (its owner is asked
// for beforehand, owners.hpp). Nothing of Lucia's undressed skin. By the body he is to have, not the one he has: a man switched
// to while he is bare is dressed from Jason's own body, and the piece of that stayed on him (Boobie Ike, 0.10.0).
Row nude_man(const Row& row)
{
    Row r;
    for (const auto& i : row)
        if (!garment(i.h) && !rule::anatomy_piece(i.h) && !nude_skin(i.h))
            r.push_back(i);
    r.push_back({man_piece_wanted(), anatomy::MAN_VARIANT});
    return r;
}
// The row she should have for the menu's sake: her own, or the same nude, or back in her clothes. Her clothes are the ones
// she wore when the view came on; only clothes the game puts on her meanwhile take their place (a woman switched to while
// nude brings layers of hers that may look like clothes, and they are not hers to wear again).
Row for_menu(const Ped& p, bool played, const Row& row)
{
    auto& u = g_nude;
    if (u.on && u.ped != p.ptr)
        return row;
    Row now = garments(row);
    std::erase_if(now, [](const Item& i) { return nude_skin(i.h); });
    const bool ours = u.on && u.id >= 0 && p.on == u.id;  // our outfit without them is what she was given last
    const bool fresh = u.on && !ours && std::any_of(now.begin(), now.end(), [&](const Item& i) { return real_clothes(i.h) && !rule::has(u.clothes, i.h); });
    if (played && nude_now()) {
        // always her bare row: whether her nipples and vulva show is the nude view's say, not what the last look happened to have
        if (!u.on) {
            if (now.empty())
                return nude(row);
            u.on = true, u.ped = p.ptr, u.clothes = now, u.bare.clear(), u.id = -1;
            for (const auto& i : row)
                if (rule::anatomy_piece(i.h))
                    u.bare.push_back(i);
            logf("nude: %s clothes come off; %s wore%s", rule::who->man ? "his" : "her", rule::who->man ? "he" : "she", with_places(row).c_str());
        } else if (fresh) {
            u.clothes = now;
            logf("nude: the game dressed %s anew:%s", rule::who->man ? "him" : "her", with_places(now).c_str());
        }
        return nude(row);
    }
    if (!u.on)
        return row;
    if (fresh || std::all_of(u.clothes.begin(), u.clothes.end(), [&](const Item& i) { return rule::has(row, i.h); })) {  // she has them back
        u = {};
        if (g_side)
            man_tags_off();
        return row;
    }
    Row back = in_clothes(row, u.clothes);
    std::erase_if(back, [](const Item& i) { return rule::anatomy_piece(i.h) || nude_skin(i.h); });  // covered again: as bare as before, no more
    back.insert(back.end(), u.bare.begin(), u.bare.end());
    return back;
}
// What a Lucia really wears, once a second and after every change: she is put right where the hook could not.
void look_at(Ped& p, bool played)
{
    const Row row = capture(p.h);
    if (row.empty() || rule::foreign(row)) {
        p.ours = false;
        return;
    }
    p.ours = rule::has(row, g_donor.head) && rule::has(row, g_donor.upper);
    if (played && g_lower_tag && p.pend < 0 && std::none_of(row.begin(), row.end(), [](const Item& i) { return rule::lower_piece(i.h); })) {
        lower_tag_off();
        logf("the women's lower layer: off again (she is covered)");
    }
    if (played && g_side && !g_man_tags.empty() && p.pend < 0 && !g_nude.on) {
        man_tags_off();
        logf("the man's piece's tag: off again (he is covered)");
    }
    const Item eyes = p.eyes;
    p.eyes = {};
    for (const auto& i : row)
        if (i.h == g_donor.face || i.h == rule::who->face)
            p.eyes = i;
    if (played && !(eyes == p.eyes))
        iris::again(0.5);
    if (!g_have.ready) {  // she is usually back within a second or two: only a longer gap gets Lucia's own body
        if (p.pend >= 0 || g_now - g_have.since < 6 || rule::own_whole(row) || p.tries >= 3)
            return;
        const int id = out_for(rule::own(row, g_donor, g_cfg.rule, g_kinds, memory()));
        if (id < 0)
            return;
        ++p.tries, p.pend = id, p.pend_at = g_now, p.pend_check = true, p.pend_base = dressed_parts(row);
        logf("%p: the donor is still not in memory and her body is not whole - Lucia's own goes on", reinterpret_cast<void*>(p.ptr));
        return;
    }
    const Row base = for_menu(p, played, row);
    if (g_side)
        g_nude_bare = g_nude.on;
    const bool dressed = same_pieces(garments(base), garments(row));
    if (played && p.ptr == player_ptr() && dressed && !g_nude.on && g_cfg.remember_salon && !ask(nat::IS_CUTSCENE_PLAYING)) {  // (not from the menu's copy: she was in no salon)
        std::string said;
        if (g_learner.observe(row, g_epoch, g_now, g_donor, g_kinds, g_memory, &said)) {
            logf("salon: %s", said.c_str());
            write_memory();
            ++g_rev;
        }
    }
    if (p.pend >= 0)
        return;
    const Row want = wanted(base, from_of(p.ptr));
    if (want.empty())
        return;
    const auto there = [&](const Item& i) { return rule::has(row, i.h) || !rule::has(want, i.h); };
    const bool right = dressed && rule::worn(row, g_donor, g_cfg.rule, g_kinds) && std::all_of(memory().look.begin(), memory().look.end(), [&](const auto& m) { return there(m.second); }) &&
                       std::all_of(g_donor.core.begin(), g_donor.core.end(), there) &&  // a layer of hers switched on goes on too
                       std::all_of(g_kept.begin(), g_kept.end(), [&](const auto& k) { return muted(k) || given_up(k.h) || there({k.h, k.v}); }) && hair_right(row, want) &&
                       std::all_of(want.begin(), want.end(), [&](const Item& i) { return !rule::man_piece(i.h) || rule::has(row, i.h); });  // the man's piece of his colour
    if (right && !p.redo) {
        p.tries = 0;
        return;
    }
    if (p.tries >= 3 && p.tried_rev == g_rev && same_pieces(p.tried, want)) {
        // The game will not have it so: left alone till she is dressed again. But not with half a body: the donor is asked for anew.
        static double next = 0;
        const bool eyes = !g_donor.face || rule::has(row, g_donor.face) ||
                          std::any_of(row.begin(), row.end(), [&](const Item& i) { return i.h != LUCIA_EYES && rule::eye_piece(i.h, g_kinds); });
        if (g_now >= next && !(rule::has(row, g_donor.head) && rule::has(row, g_donor.upper) && rule::has(row, g_donor.lower) && eyes)) {
            next = g_now + 20;
            lose_donor(g_donor.face ? g_donor.face : g_donor.head);
        }
        return;
    }
    if (p.tried_rev != g_rev || !same_pieces(p.tried, want))
        p.tried = want, p.tried_rev = g_rev, p.tries = 0;
    if (!donor_here())
        return;
    if (const auto on = g_outs.find(p.on); on != g_outs.end() && same_pieces(on->second.want, want))
        out_stale(p.on);  // it went on and pieces are missing all the same: made anew, not put on again
    const int id = out_for(want);
    if (id < 0)
        return;
    if (nude_now() && g_nude.on && !dressed)
        g_nude.id = id;
    ++p.tries;
    p.pend = id, p.pend_at = g_now, p.pend_check = true, p.pend_base = dressed_parts(row);
    logf("%p (%s) %s: %s", reinterpret_cast<void*>(p.ptr), played ? "played" : "copy or companion", right ? "gets her skin details" : !dressed ? "changes for the menu" : "is not right", diff(row, want).c_str());
    p.redo = false;
}
// Her skin is put together when an outfit goes on: the same clothes again, as a new outfit.
void skin_anew()
{
    for (auto& [id, o] : g_outs)
        if (rule::has(o.want, g_donor.head))
            out_stale(id);
    for (auto& p : g_peds)
        p.redo = p.ours, p.tries = 0, p.tried.clear();
    ++g_rev;
    g_look_now.store(true);
}
void find_peds()
{
    std::vector<uintptr_t> now;
    for (const uintptr_t p : live_peds())
        if (is_mine(p))
            now.push_back(p);
    std::erase_if(g_peds, [&](const Ped& p) { return std::find(now.begin(), now.end(), p.ptr) == now.end(); });
    for (const uintptr_t p : now)
        if (Ped* x = ped_of(p, true)) {
            const auto h = entity_guid(p);
            if (!(h == x->h)) {  // new, or another one in the same place
                if (x->h.valid())
                    *x = Ped{}, x->ptr = p;
                x->h = h;
            }
        }
}
bool module_here(const wchar_t* prefix)  // a loaded file whose name begins so
{
    HANDLE s = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, GetCurrentProcessId());
    if (s == INVALID_HANDLE_VALUE)
        return false;
    bool hit = false;
    MODULEENTRY32W m{};
    m.dwSize = sizeof m;
    for (BOOL ok = Module32FirstW(s, &m); ok && !hit; ok = Module32NextW(s, &m))
        hit = _wcsnicmp(m.szModule, prefix, wcslen(prefix)) == 0;
    CloseHandle(s);
    return hit;
}
std::string modules_like(const wchar_t* ending)  // the loaded files whose names end so, for the log
{
    std::string out;
    HANDLE s = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, GetCurrentProcessId());
    if (s == INVALID_HANDLE_VALUE)
        return out;
    MODULEENTRY32W m{};
    m.dwSize = sizeof m;
    const size_t n = wcslen(ending);
    for (BOOL ok = Module32FirstW(s, &m); ok; ok = Module32NextW(s, &m))
        if (const size_t l = wcslen(m.szModule); l >= n && _wcsicmp(m.szModule + l - n, ending) == 0) {
            out += out.empty() ? "" : ", ";
            for (const wchar_t* c = m.szModule; *c; ++c)
                out += *c < 128 ? static_cast<char>(*c) : '?';
        }
    CloseHandle(s);
    return out;
}
bool modmee_here()
{
    char v[8];
    if (GetEnvironmentVariableA("MODMEE_DRESS_HOOK", v, sizeof v))
        return true;
    HANDLE s = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, GetCurrentProcessId());
    if (s == INVALID_HANDLE_VALUE)
        return false;
    bool hit = false;
    MODULEENTRY32W m{};
    m.dwSize = sizeof m;
    for (BOOL ok = Module32FirstW(s, &m); ok && !hit; ok = Module32NextW(s, &m))
        hit = _wcsnicmp(m.szModule, L"modmee", 6) == 0;
    CloseHandle(s);
    return hit;
}
enum class State { Start, Run, Off } g_state = State::Start;
void stop(const std::string& why)
{
    g_state = State::Off;
    logf("NOT RUNNING: %s", why.c_str());
    g_host.log(VISE_LOG_WARN, "[soulswapper] not running: " + why);
}
void start()
{
    static double next = 0;
    g_want_open.store(false), g_want_add.store(false);  // pressed too early
    if (g_now < next)
        return;
    next = g_now + 1;
    if (!g_base && !find_image()) {
        if (g_now > 120)
            stop("this is not game build 1.0.2.1");
        return;
    }
    if (modmee_here())
        return stop("Modmee is on as well. Only one of the two can be: run switch.ps1");
    if (module_here(L"modelswap"))  // this mod under its old file name: two of them would both dress her
        return stop("the old modelswap.asi is still in the plugins folder. Delete it: soulswapper.asi replaces it");
    // The routines this mod calls. One that another mod has put its own jump on still does its work, through that mod:
    // the game calls it the same way. Anything else there is not this build.
    std::string hooked;
    for (const Site* s : ALL_SITES)
        if (!site_ok(*s)) {
            char b[200], hex[3 * 16 + 1] = {};
            uint8_t found[16] = {};
            const std::string who = detour_of(g_base + s->rva);
            if (!who.empty()) {
                snprintf(b, sizeof b, "%s%08x (%s)", hooked.empty() ? "" : ", ", s->rva, who.c_str());
                hooked += b;
                continue;
            }
            if (safe_read(g_base + s->rva, found, sizeof found))
                for (int i = 0; i < 16; ++i)
                    snprintf(hex + 3 * i, 4, "%02x ", found[i]);
            logf("plugins loaded: %s", modules_like(L".asi").c_str());
            snprintf(b, sizeof b, "the game's code at %08x is not 1.0.2.1's: it reads %s(a game update, another Vodka or VISE version, or another mod)", s->rva, hex);
            return stop(b);
        }
    static std::string told;
    if (hooked != told) {
        told = hooked;
        if (!hooked.empty())
            logf("note: another mod has its own code on game routines this mod calls: %s. Going on; plugins loaded: %s", hooked.c_str(), modules_like(L".asi").c_str());
    }
    if (!find_lucia())
        return;  // the model list is not there yet
    if (const std::string why = hook_install(); !why.empty())
        return stop(why);
    hook_attach(&hook_cb);
    if (const std::string why = hook_put(g_session, S_SESSION, "SOULSWAPPER_SESSION"); why.empty())
        InterlockedExchangePointer(&g_session->cb, reinterpret_cast<void*>(&session_cb)), iris::load_seen = true;
    else
        logf("eyes: off, a load cannot be noticed in time: %s", why.c_str());
    g_state = State::Run;
    logf("running: the dress routine's hook is in, Lucia's model known");
}
// Somebody of the bucket who does not come back into memory for a minute: the salon woman again, never Lucia without a look.
void donor_lost_long()
{
    if (g_have.ready || g_loading || g_saving || g_change.on || g_look == "salon" || g_plain)
        g_lost_since = g_now;
    else if (g_now - g_lost_since > 60) {
        g_lost_since = g_now;
        const std::string name = person(g_look) ? person(g_look)->name : g_look;
        change_to(g_people[0].file);
        say(name + " did not load any more: back to " + (g_side ? "Jason himself." : "the Pearl House Salon woman."), 10);
    }
}
void run_one(bool missed);
void run()
{
    static double next_slow = 0, next_say = 60;
    world_state();
    if (g_now >= next_slow) {
        next_slow = g_now + 1;
        const uint32_t rev = g_rev;
        read_ini(false);
        if (rev != g_rev)
            g_look_now.store(true);
        for (const int side : {0, 1}) {
            const Side one(side);
            if (rev != g_rev)
                set_shape();
            for (auto it = g_outs.begin(); it != g_outs.end();)
                if (!out_used(it->first) && g_now - it->second.used > 120) {
                    out_release(it->second);
                    it = g_outs.erase(it);
                } else
                    ++it;
        }
    }
    if (g_now >= next_say) {
        next_say = g_now + 300;
        logf("so far: %u outfits answered at once, %u a moment later, %u missed, %u faults; %zu Lucias, %zu outfits kept; the donor left memory %u times, Lucia's own body %u times; %u outfits given back, %u emptied by a load",
             g_given, g_later, g_missed.load(), g_faults.load(), g_peds.size(), g_outs.size(), g_lost, g_own, g_back, g_emptied);
    }
    read_places(g_kinds);
    {
        const Side one(g_menu_side);
        menu_tick();
    }
    static uint32_t seen = 0;
    const uint32_t m = g_missed.load();
    const bool missed = m != seen;
    seen = m;
    for (const int side : {0, 1}) {
        const Side one(side);
        run_one(missed);
    }
    if (!g_cfg.enabled || g_loading || g_saving)
        return;
    eyes_follow_both(GetTickCount64() / 1000.0, 0.25);  // the sleeping one, a preview: the same eye colour
}
void run_one(bool missed)  // for Lucia, then for Jason
{
    grab_tick();
    fetch_tick();
    change_tick();
    owners::tick();
    complexion_tick();
    if (!g_side)
        jiggle::tick(g_loading);
    static bool asked = false;  // proportions of ours: the pause menu's copy of her gets them after the pose routine
    if (!asked && !g_loading && !g_shape.empty()) {
        asked = true;
        const std::string why = jiggle::pose_hook();
        logf(why.empty() ? "shape: the pause menu's copy of her will get her proportions too" : "shape: the pause menu's copy of her keeps the game's proportions - %s", why.c_str());
    }
    hold_donor();
    donor_lost_long();
    if (skin::tick())
        skin_anew();
    if (g_side && g_cfg.enabled && !g_loading && !g_saving)
        iris::preset::tick();
    if (!g_cfg.enabled || g_loading || g_saving || (untouched() && !copy::here() && (!g_side || g_now >= iris::preset::busy)))
        return;
    if (g_have.ready)
        prime_photos();
    const uintptr_t her = shown();  // the played one, or the menu's copy of her
    if (missed)  // a change we did not see: what waits may be older than it
        for (auto& p : g_peds)
            p.pend = -1;
    // Every Lucia still where she was? (a memory read each: a ped the game has let go of is never handed to it)
    std::erase_if(g_peds, [](const Ped& p) { return !ped_live(p.ptr) || !is_mine(p.ptr); });
    if (g_side && iris::preset::owed && std::any_of(g_peds.begin(), g_peds.end(), [](const Ped& p) { return p.eyes.h != 0; })) {  // his skin was put together with, or without, the preset
        iris::preset::owed = false;
        if (std::any_of(g_peds.begin(), g_peds.end(), [](const Ped& p) { return p.eyes.h == iris::preset::PIECE; }))
            skin_anew();
    }
    if (g_look_now.exchange(false) || g_now >= g_next_look) {
        g_next_look = g_now + 1;
        find_peds();
        for (auto& p : g_peds)
            if (exists(p.h))
                look_at(p, p.ptr == her);
    }
    for (auto& p : g_peds) {
        if (p.pend >= 0 && p.h.valid() && exists(p.h)) {
            const int f = fits_raw(g_outs[p.pend].look, nullptr);
            if (f == 1 && rule::has(g_outs[p.pend].want, g_donor.head) && !donor_here())
                continue;  // (lose_donor took it off the list)
            if (f == 1) {
                // The ped may have changed clothes or styles directly since the pending outfit was made (a shop
                // preview or purchase does not always come through the dress hook). Never put the old look over it.
                if (p.pend_check) {
                    const Row now = capture(p.h);
                    if (!now.empty() && !same_pieces(dressed_parts(now), p.pend_base)) {
                        logf("the look on %p changed since it was asked for - the pending outfit is dropped", reinterpret_cast<void*>(p.ptr));
                        p.pend = -1;
                        g_look_now.store(true);
                    }
                }
                if (p.pend >= 0) {
                    put_on(p, p.pend, "its files are in");
                    g_look_now.store(true);
                }
            } else if (f != -1 || g_now - p.pend_at > 10) {
                logf("the outfit for %p did not come in (%d)", reinterpret_cast<void*>(p.ptr), f);
                const int gone = p.pend;
                p.pend = -1;
                if (f != -1)
                    out_stale(gone);  // its record is gone: the next look at her makes a new one
            }
        }
        write_shape(p, p.ptr == her);
        if (p.ptr == her)
            iris::tick(her, p.pend >= 0 ? Item{} : p.eyes, g_epoch, false);
    }
}
void tick_body()
{
    try {
        g_state == State::Start ? start() : run();
    } catch (...) {
        if (g_faults.fetch_add(1) < 5)
            logf("a fault in the tick was caught");
    }
}
// The copy of her in the pause menu is made after the script tick has stopped, and is gone before it runs again: her eye
// colour is given from the overlay's thread then. That callback was there before, for the menu, and the host calls it
// every frame: what is added to a frame of play is the comparison of two times below. Nothing but the eyes is done here.
void eyes_while_paused()
{
    const ULONGLONG ms = GetTickCount64(), last = g_tick_ms.load();
    if (g_state != State::Run || !last || ms - last < 300 || g_loading || !TryAcquireSRWLockExclusive(&g_mx))
        return;
    __try {
        if (GetTickCount64() - g_tick_ms.load() >= 300)
            eyes_follow_both(ms / 1000.0, 0.05);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_faults.fetch_add(1);
    }
    ReleaseSRWLockExclusive(&g_mx);
}
double clock_now()
{
    static const ULONGLONG t0 = GetTickCount64();
    return static_cast<double>(GetTickCount64() - t0) / 1000.0;
}
// Her proportions go on at the tick, and the pause menu's copy of her never sees one: she had the woman's body there with
// the game's own proportions (a flat chest and a six-pack, 0.9.19). Only a copy the game dressed as the tick stopped or
// after that, never a Lucia of the world: a load may be taking those apart. The game's routine for a control takes memory
// by its own threads' data, so this may not run on the overlay's thread as the eyes do: the pose routine's threads are
// the game's.
bool made_for_a_pause(ULONGLONG dressed, ULONGLONG last_tick, ULONGLONG now) { return last_tick && now >= last_tick + 300 && dressed && dressed + 2000 > last_tick; }
void shapes_locked(ULONGLONG last, ULONGLONG ms)
{
    if (g_loading || !g_cfg.enabled || g_shape.empty())
        return;
    g_now = std::max(g_now, clock_now());
    const uintptr_t me = player_ptr();
    for (auto& p : g_peds) {
        if (p.ptr == me || !p.ours || !made_for_a_pause(p.dressed, last, ms) || !ped_live(p.ptr) || !is_mine(p.ptr))
            continue;
        write_shape(p, true);
        if (p.told || p.wrote.empty())
            continue;
        p.told = true;
        std::string how;
        int apart = 0;
        for (const auto& [id, v] : p.wrote)
            if (const auto was = p.natural.find(id); was != p.natural.end() && std::fabs(was->second - v) > 0.2f && apart++ < 24) {
                char b[48];
                snprintf(b, sizeof b, " %08x %.2f>%.2f", id, was->second, v), how += b;
            }
        for (const auto& [id, v] : p.games)
            if (v) {
                char b[48];
                snprintf(b, sizeof b, " (the game's %08x %.2f)", id, v), how += b;
            }
        logf("shape: the pause menu's copy %p gets her proportions, %zu controls, %d of them far from the game's:%s", reinterpret_cast<void*>(p.ptr), p.wrote.size(), apart, how.c_str());
    }
}
void shapes_safe(ULONGLONG last, ULONGLONG ms)
{
    try {
        for (const int side : {0, 1}) {
            const Side one(side);
            shapes_locked(last, ms);
        }
    } catch (...) {
        g_faults.fetch_add(1);
    }
}
void shapes_while_paused()  // after every pose: in play this is the comparison of two times
{
    static std::atomic<ULONGLONG> next{0};
    static std::atomic<int> faults{0};
    const ULONGLONG ms = GetTickCount64(), last = g_tick_ms.load();
    if (!last || ms < last + 300 || ms < next.load() || faults.load() >= 3 || g_state != State::Run || g_inside.load() == GetCurrentThreadId() || !TryAcquireSRWLockExclusive(&g_mx))
        return;
    __try {
        if (g_tick_ms.load() == last)
            next.store(ms + 100), shapes_safe(last, ms);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        faults.fetch_add(1), g_faults.fetch_add(1);
    }
    ReleaseSRWLockExclusive(&g_mx);
}
void VISE_CALL on_tick(void*, double)
{
    if (g_state == State::Off || g_inside.load() == GetCurrentThreadId())
        return;
    AcquireSRWLockExclusive(&g_mx);
    g_owner.store(GetCurrentThreadId());
    g_now = clock_now();
    g_tick_ms.store(GetTickCount64());
    tick_body();
    g_owner.store(0);
    ReleaseSRWLockExclusive(&g_mx);
}
vise_handle_t g_tick{}, g_hud{}, g_key{};
const vise_host_api_v1* g_api = nullptr;
}  // namespace

VISE_PLUGIN_ENTRY(const vise_host_api_v1* host, vise_plugin_info_v1* info)
{
    if (g_api)
        return VISE_ERR_ALREADY_REGISTERED;
    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&on_tick), &self);
    wchar_t path[MAX_PATH] = {};
    GetModuleFileNameW(self, path, MAX_PATH);
    std::error_code ec;
    for (auto d = fs::path(path).parent_path(); g_dir.empty() && d.has_relative_path(); d = d.parent_path()) {  // (VISE may run a copy from plugins\.vise-hot)
        // Up to 0.7.16 the mod's files were named modelswap: a data folder of that name is taken over once, as it is.
        if (!fs::exists(d / L"soulswapper", ec) && fs::exists(d / L"modelswap" / L"donor.txt", ec))
            fs::rename(d / L"modelswap", d / L"soulswapper", ec);  // (fails while the old modelswap.asi is loaded too: start() says so)
        if (fs::exists(d / L"soulswapper" / L"donor.txt", ec))
            g_dir = d / L"soulswapper";
    }
    if (g_dir.empty())
        return VISE_ERR_NOT_SUPPORTED;
    if (!fs::exists(g_dir / L"soulswapper.ini", ec) && fs::exists(g_dir / L"modelswap.ini", ec))
        fs::rename(g_dir / L"modelswap.ini", g_dir / L"soulswapper.ini", ec);
    fs::rename(g_dir / L"soulswapper.log", g_dir / L"soulswapper.last.log", ec);
    g_log = _wfsopen((g_dir / L"soulswapper.log").c_str(), L"w", _SH_DENYWR);
    logf("Soul Swapper " SOULSWAPPER_VERSION);
    g_host = vise::Host(host);
    // the first 88 bytes of the host's table are all this needs (ABI 1.1)
    constexpr unsigned need = offsetof(vise_host_api_v1, resolve_native_name) + sizeof(vise_host_api_v1::resolve_native_name);
    if (!host || host->size < need || host->abi_major != 1 || host->abi_minor < 1 || !host->register_tick || !host->unregister_tick || !host->invoke_native) {
        logf("NOT STARTED: this VISE is too old or not complete");
        return VISE_ERR_ABI_MISMATCH;
    }
    if (!g_host.has_capability("script_tick") || !g_host.has_natives()) {
        logf("NOT STARTED: this VISE has no game natives or no tick");
        return VISE_ERR_NOT_SUPPORTED;
    }
    if (!read_data())
        return VISE_ERR_NOT_SUPPORTED;
    read_ini(true);
    for (const int side : {1, 0}) {
        const Side one(side);
        if (side)
            read_memory();
        read_people();
        set_shape();
        read_photos();
    }
    iris::tidy_cache();
    if (const auto st = vise::fill_info(info, "Soul Swapper", SOULSWAPPER_VERSION, "built on Modmee (KLVS and Z-ROX research)"); st != VISE_OK)
        return st;
    info->abi_minor = 1;  // the menu's callbacks are ABI 1.4: used when the host has them, not required
    if (const auto st = g_host.register_tick(on_tick, nullptr, &g_tick); st != VISE_OK) {
        logf("NOT STARTED: no tick (%d)", static_cast<int>(st));
        return st;
    }
    g_api = host;
    // the menu: without it (an older VISE) the look in people\active.txt is worn all the same
    if (g_host.has_overlay_draw() && g_host.has_keyboard() && g_host.register_hud(on_hud, nullptr, &g_hud) == VISE_OK) {
        if (g_host.register_key(on_key, nullptr, &g_key) == VISE_OK) {
            g_ui_thread = CreateThread(nullptr, 0, &ui_run, self, 0, nullptr);
            logf("menu: %s opens it, %s saves the nearest person", key_name(g_menu_key.load()).c_str(), key_name(g_add_key.load()).c_str());
        } else
            logf("menu: this VISE gives no keys");
    } else
        logf("menu: this VISE cannot draw");
    return VISE_OK;
}
VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1* host)
{
    if (!host || host != g_api)
        return;
    if (g_key.id)
        g_host.unregister_key(g_key);
    if (g_hud.id)
        g_host.unregister_hud(g_hud);
    g_grabbed.store(false), g_ui_stop.store(true);
    if (g_ui_thread)
        WaitForSingleObject(g_ui_thread, 3000), CloseHandle(g_ui_thread), g_ui_thread = nullptr;
    g_host.unregister_tick(g_tick);
    skin::stop();
    jiggle::stop();
    hook_let_go(g_session);
    hook_detach();  // waits until no thread is inside the callback
    AcquireSRWLockExclusive(&g_mx);
    if (g_state == State::Run)
        both_sides([] { iris::reset(); }), iris::preset::hidden ? iris::preset::set(false) : 0;
    g_state = State::Off;
    for (const int side : {0, 1}) {
        const Side one(side);
        for (auto& [id, o] : g_outs)
            out_release(o);
        g_outs.clear();
        if (coll_valid(g_hold) && state_is(g_hold, g_hold_look.data()))
            coll_release(g_hold);
        release_model(g_model_word);
    }
    tags_off();
    ReleaseSRWLockExclusive(&g_mx);
    logf("stopped: %u outfits answered at once, %u a moment later, %u missed, %u faults", g_given, g_later, g_missed.load(), g_faults.load());
    if (g_log)
        fclose(g_log), g_log = nullptr;
    g_api = nullptr;
}
