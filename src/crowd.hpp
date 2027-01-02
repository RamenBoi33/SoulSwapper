// Why do people shout at her? Only with log_reactions = 1 in soulswapper.ini, for a report. Reads and questions only: nothing in
// the game is changed here.
// The game has rules about what somebody wears ("outfit conditions": tags of the pieces with a weight each, added up, true from
// some sum on). One is called nudeoutfit: bodies carry nude_upper, nude_lower and the like, clothes covered_breasts,
// covered_genitals ... Whenever an outfit is looked at anew (game+0xFA26E0) its answer is kept with the person, and if it is
// yes the people around are told. So: does it say yes on a swapped Lucia who is dressed? And what do the people who speak up
// answer to? The same is counted with the swap off, to hold one against the other. Every piece with points of that rule is
// named with them: a body, or clothes of another mod, with one point too many is what makes a dressed Lucia nude to the game.
// Included inside soulswapper.cpp's namespace. SPDX-License-Identifier: GPL-3.0-or-later
std::string modules_like(const wchar_t* ending);
namespace crowd {
constexpr uint32_t RVA_RULES = 0x0AB569E0, RVA_BRAIN_STRIDE = 0x0ABBEECC, RVA_BRAIN_INDEX = 0x0ABBEED8, RVA_BRAIN_POOL = 0x0ABBEEE8;
constexpr uint32_t NUDE = 0x434fa23f, NUDE_LOWER = 0x48b570b9, EVENTS = 0x124, NO_BRAIN = 2;
constexpr uint64_t MATCHES = 0x96E960A6566F49B5ull;    // (Ped, u32) -> b
constexpr uint64_t SPEAKS = 0x56C92433B5671DD7ull;     // (Ped) -> u32, the kind of line being said, 0: silent
constexpr uint64_t RECEIVED = 0x07451A88ADFCFC70ull;   // (Ped, event, ms) -> b
constexpr uint64_t INSULTS = 0x1991F7DB3CDE4539ull;    // (Ped, Ped) -> b
struct Name { uint32_t h; const char* s; };
inline constexpr Name NAMES[] = {{NUDE, "nudeoutfit"}, {NUDE_LOWER, "nudeloweroutfit"}, {0x69685eda, "nude_upper"}, {0x2c79412e, "nude_upper_male"}, {0x815a8488, "nude_lower"},
    {0xe960d617, "nude_genitals"}, {0x89b3762e, "covered_upper"}, {0x43f93ca4, "covered_breasts"}, {0x462c114b, "covered_nipples"}, {0xc12ad045, "covered_cleavage"},
    {0x17259839, "covered_genitals"}, {0x4fb8605e, "covered_butt"}, {0x2d0fc0ec, "covered_legs"}, {0x4412a663, "covered_legs_upper"}, {0x1a4587a8, "covered_back"},
    {0xad85dc5f, "covered_belly"}, {0xadc0ab25, "covered_arms"}, {0x7aff10ac, "covered_arms_upper"}, {0x5cd925a4, "covered_arms_lower"}, {0x0170b4b8, "covered_feet"}};
std::string name(uint32_t h)
{
    for (const auto& n : NAMES)
        if (n.h == h)
            return n.s;
    char b[12];
    snprintf(b, sizeof b, "%08x", h);
    return b;
}
struct Weight { uint32_t tag; int8_t points; uint8_t pad[3]; };
struct Rule {  // as the game has it
    uint32_t h, pad;
    uint64_t unknown;
    uintptr_t weights;
    uint16_t n, cap;
    uint32_t pad2;
    float dirt;
    int8_t dirt_points, person_points;
    uint8_t needs, pad3;
    uint64_t rest;
};
static_assert(sizeof(Rule) == 0x30 && offsetof(Rule, weights) == 0x10 && offsetof(Rule, n) == 0x18 && offsetof(Rule, dirt) == 0x20 && offsetof(Rule, needs) == 0x26);
std::vector<uint32_t> rules;  // of the game, all of them
std::vector<Weight> nude_points;  // the weights of nudeoutfit
int nude_needs = 0;
constexpr uint32_t TAGS = 0x002f77d9;  // the property of a piece that holds its tags
// The values of a property in one record of the game's catalogue, added to what is there, each once.
void values_of(uintptr_t record, uint32_t want, std::vector<uint32_t>& out)
{
    uintptr_t props = 0;
    uint16_t n = 0;
    if (!rd(record + 0x30, props) || !props || !rd(record + 0x38, n))
        return;
    for (uint32_t i = 0; i < std::min<uint32_t>(n, 64); ++i) {
        const uintptr_t pr = props + size_t(i) * 0x18;
        uint32_t key = 0, count = 0, v = 0;
        uintptr_t vals = 0;
        if (!rd(pr, key) || key != want || !rd(pr + 0x0C, count) || !rd(pr + 0x10, vals) || !vals)
            continue;
        for (uint32_t k = 0; k < std::min<uint32_t>(count, 64) && rd(vals + 4 * size_t(k), v); ++k)
            if (std::find(out.begin(), out.end(), v) == out.end())
                out.push_back(v);
    }
}
std::vector<uint32_t> tags_of(uint32_t h)  // a piece's own and its parents'
{
    std::vector<uint32_t> out;
    namespace cat = iris::cat;
    cat::Lock lk(g_base + cat::RVA_LOCK);
    cat::Cat c;
    if (!lk.held || !cat::read(c))
        return out;
    for (int depth = 0; depth < 6 && h; ++depth) {
        const uintptr_t e = cat::find(c, h);
        uint32_t parent = 0;
        if (!e || !rd(e + 4, parent))
            break;
        values_of(e, TAGS, out);
        h = parent;
    }
    return out;
}
// " nude_upper:+1" for each tag that counts, and their sum.
std::string points_of(const std::vector<uint32_t>& tags, int& sum)
{
    std::string s;
    for (const Weight& w : nude_points)
        if (std::find(tags.begin(), tags.end(), w.tag) != tags.end()) {
            char b[8];
            snprintf(b, sizeof b, ":%+d", w.points), s += " " + name(w.tag) + b, sum += w.points;
        }
    return s;
}
bool read_rules()             // once, and into the log
{
    uintptr_t at = 0;
    uint16_t n = 0;
    if (!rd(g_base + RVA_RULES, at) || !rd(g_base + RVA_RULES + 8, n) || at < 0x10000 || !n || n > 512)
        return false;
    std::vector<Rule> all(n);
    if (!safe_read(at, all.data(), n * sizeof(Rule)))
        return false;
    logf("reactions: logged from here on (log_reactions = 1); plugins loaded: %s", modules_like(L".asi").c_str());
    logf("reactions: the game has %u rules about outfits", n);
    for (const Rule& r : all) {
        rules.push_back(r.h);
        std::string s;
        for (uint16_t i = 0; i < r.n && i < 40; ++i) {
            Weight w{};
            if (!rd(r.weights + i * sizeof(Weight), w))
                break;
            char b[8];
            snprintf(b, sizeof b, ":%+d", w.points), s += " " + name(w.tag) + b;
            if (r.h == NUDE)
                nude_points.push_back(w), nude_needs = r.needs;
        }
        logf("reactions:   %s from %u on:%s (from %.2f on %+d, the person's own %+d)", name(r.h).c_str(), r.needs, s.c_str(), r.dirt, r.dirt_points, r.person_points);
    }
    return true;
}
int kept_flag(uintptr_t ped)  // what the game keeps with the person: 1 nude, 0 not; NO_BRAIN: cannot be read
{
    uint32_t id = 0, stride = 0;
    uintptr_t index = 0, pool = 0, first = 0;
    uint64_t size = 0;
    uint16_t slot = 0xffff;
    uint8_t v = 0;
    if (!rd(ped + 0x9C, id) || (id & 0x3e0000) != 0x60000 || !rd(g_base + RVA_BRAIN_STRIDE, stride) || !rd(g_base + RVA_BRAIN_INDEX, index) || !rd(g_base + RVA_BRAIN_POOL, pool) || index < 0x10000 ||
        !rd(index + 2 * static_cast<uintptr_t>((id & 0x1ffff) * stride + 0x1a), slot) || slot == 0xffff || !rd(pool + 0x1a0, first) || first < 0x10000 || !rd(pool + 0x1a8, size) || size > 0x100000 ||
        !rd(first + size * slot + 0x69AC, v))
        return NO_BRAIN;
    return v != 0;
}
uint32_t ask(uint64_t what, vise::NativeHandle a, std::initializer_list<uint32_t> more)
{
    vise::NativeCall nc{};
    nc.push_handle(a);
    for (const uint32_t m : more)
        nc.push_u32(m);
    return call(what, nc) ? static_cast<uint32_t>(nc.return_u64()) : 0;
}
bool insults(vise::NativeHandle who, vise::NativeHandle whom)
{
    vise::NativeCall nc{};
    nc.push_handle(who), nc.push_handle(whom);
    return call(INSULTS, nc) && nc.return_bool();
}
struct Count { double time = 0; unsigned lines = 0, insults = 0; std::map<uint32_t, unsigned> said; };
Count counts[2];                          // with the game's own body, with somebody else's
std::map<uintptr_t, uint32_t> speaking;   // who is in the middle of what
std::vector<uint32_t> was_true;
int was_flag = -1;
double next_look = 0, next_ears = 0, next_sum = 300, last_ears = 0;
int told = 0, outfits = 0;
void forget() { speaking.clear(), was_true.clear(), was_flag = -1, last_ears = 0; }
void outfit(uintptr_t me, vise::NativeHandle h, bool swapped)
{
    std::vector<uint32_t> now;
    for (const uint32_t r : rules)
        if (ask(MATCHES, h, {r}) & 1)
            now.push_back(r);
    const int flag = kept_flag(me);
    if (now == was_true && flag == was_flag)
        return;
    const bool nude = flag == 1 || std::find(now.begin(), now.end(), NUDE) != now.end() || std::find(now.begin(), now.end(), NUDE_LOWER) != now.end();
    was_true = now, was_flag = flag;
    if (++outfits > 400)  // enough for any report
        return;
    std::string s;
    for (const uint32_t r : now)
        s += " " + name(r);
    const Ped* p = ped_of(me, false);
    logf("reactions: %s, %s (%s, model %016llx): the game keeps '%s'; %s; true of the outfit:%s", WHOS[side_of(me)]->name, swapped ? "somebody else's body" : "own body", g_look.c_str(),
         static_cast<unsigned long long>(g_donor.model), flag == 1 ? "NUDE" : flag ? "cannot be read" : "dressed",
         g_nude.on ? "the menu's nude view is on" : !p || p->on < 0 ? "dressed by the game" : p->pend >= 0 ? "ours waits for its files" : "our outfit went on", s.empty() ? " nothing" : s.c_str());
    const Row row = capture(h);
    int sum = 0;
    s.clear();
    for (const auto& i : row)
        if (const std::string t = points_of(tags_of(i.h), sum); !t.empty()) {
            char b[32];
            snprintf(b, sizeof b, "  %08x@%08x", i.h, iris::place_of(i.h)), s += b + t;
        }
    logf("reactions:   nude points %d (nude from %d on):%s", sum, nude_needs, s.empty() ? " no piece has any" : s.c_str());
    if (!nude)
        return;
    s.clear();
    for (const auto& i : row) {
        char b[32];
        snprintf(b, sizeof b, " %08x:%08x@%08x", i.h, i.v, iris::place_of(i.h)), s += b;
    }
    logf("reactions:   worn:%s", s.c_str());
}
void ears(uintptr_t me, vise::NativeHandle h, bool swapped)
{
    Count& c = counts[swapped];
    if (last_ears > 0 && g_now - last_ears < 2)
        c.time += g_now - last_ears;
    last_ears = g_now;
    const auto at = coords_of(h);
    std::map<uintptr_t, uint32_t> now;
    for (const uintptr_t p : live_peds()) {
        if (p == me || side_of(p) >= 0)
            continue;
        const auto o = entity_guid(p);
        if (!exists(o))
            continue;
        const auto w = coords_of(o);
        const float dx = w.x - at.x, dy = w.y - at.y, dz = w.z - at.z, away = std::sqrt(dx * dx + dy * dy + dz * dz);
        if (!(away < 20))
            continue;
        const uint32_t kind = ask(SPEAKS, o, {});
        if (!kind)
            continue;
        now[p] = kind;
        const auto was = speaking.find(p);
        if (was != speaking.end() && was->second == kind)
            continue;
        const bool insult = insults(o, h);
        ++c.lines, c.insults += insult;
        const unsigned n = ++c.said[kind];
        if (n > 6 || told >= 400)
            continue;
        ++told;
        std::string s;
        for (uint32_t e = 0; e < EVENTS; ++e)  // what this one heard of in the last seconds
            if (ask(RECEIVED, o, {e, 5000}) & 1)
                s += " " + std::to_string(e);
        logf("reactions: %p, %.0f m away, says %08x%s to the %s body; events:%s", reinterpret_cast<void*>(p), away, kind, insult ? " (an INSULT)" : "", swapped ? "swapped" : "own", s.empty() ? " none" : s.c_str());
    }
    speaking.swap(now);
}
void summary()
{
    for (int k = 0; k < 2; ++k) {
        const Count& c = counts[k];
        if (c.time < 1)
            continue;
        std::vector<std::pair<unsigned, uint32_t>> v;
        for (const auto& [kind, n] : c.said)
            v.push_back({n, kind});
        std::sort(v.rbegin(), v.rend());
        std::string s;
        for (size_t i = 0; i < v.size() && i < 12; ++i) {
            char b[24];
            snprintf(b, sizeof b, " %08x x%u", v[i].second, v[i].first), s += b;
        }
        logf("reactions: %s body: %.1f minutes, %u lines near by (%.1f a minute), %u insults:%s", k ? "swapped" : "own", c.time / 60, c.lines, c.lines * 60 / c.time, c.insults, s.c_str());
    }
}
void tick(uintptr_t me, bool swapped)  // whoever is played
{
    if (!g_base || !me || side_of(me) < 0 || g_loading || g_saving)
        return forget();
    if (!rules.empty() && kept_flag(me) != was_flag)  // at once: it may be for a moment only
        next_look = 0;
    if (g_now < next_look && g_now < next_ears && next_look - g_now < 2)
        return;
    if (rules.empty() && !read_rules())
        return void(next_look = next_ears = g_now + 1);
    const auto h = entity_guid(me);
    if (!exists(h))
        return forget();
    if (g_now >= next_look || next_look - g_now > 2)
        next_look = g_now + 1, outfit(me, h, swapped);
    if (g_now >= next_ears || next_ears - g_now > 2)
        next_ears = g_now + 0.5, ears(me, h, swapped);
    if (g_now >= next_sum)
        next_sum = g_now + 300, summary();
}
}  // namespace crowd
