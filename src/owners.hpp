// Pieces the game does not know yet. A piece can be put on only while a model that comes with it is in memory: the nipples and
// the vulva of a body are in nobody's outfit but a nudist's or a dancer's, and a layer kept on every body is another woman's.
// When the game refuses such a piece, a model that has it is asked for, and Lucia is dressed again once it is there.
// Tick only, but for need(). Included inside soulswapper.cpp's namespace.
// SPDX-License-Identifier: GPL-3.0-or-later
namespace owners {
struct Kit {
    uint64_t model = 0;
    uint32_t outfit = 0;  // 0: the model's first
};
struct Want {
    std::vector<Kit> from;  // who has it, tried one after the other
    size_t at = 0;
    bool listed = false, in = false;
    bool missed = false;    // Lucia was dressed without it
    IdOut outfit{};
    uint32_t id = INVALID_MODEL;
    double asked = -9, since = 0, here = 0;
    void again() { in = false, asked = -9, since = g_now, here = 0; }
};
std::map<uint32_t, Want> g_wants;
struct Time {
    bool loading = false;
    double next = 0, early = 0;
} g_time;
int soon = -1;  // the menu is open on this one's tab (0 Lucia, 1 Jason): the nude view may be next

// Every adult whose model has one of the outfits with a nude body's pieces (women, then men for a man's piece); looked for
// once, some models a tick.
struct NudeKit {
    uint32_t name;  // as OUTFIT_WITH has it: the game's own name of the outfit, not the one in the model's list
    Kit kit;
};
std::vector<NudeKit> g_nude_kits;
bool nude_kits()
{
    static size_t at = 0;
    constexpr size_t ALL = std::size(tables::WOMEN) + std::size(tables::MEN);
    for (int k = 0; k < 40 && at < ALL; ++k, ++at) {
        const uint64_t model = at < std::size(tables::WOMEN) ? tables::WOMEN[at].model : tables::MEN[at - std::size(tables::WOMEN)].model;
        const uintptr_t list = reinterpret_cast<uintptr_t (*)(uint64_t)>(g_base + S_PED_OUTFIT_LIST.rva)(model);
        uint32_t n = 0, h = 0;
        uintptr_t data = 0;
        if (!list || !rd(list + 4, n) || !rd(list + 8, data) || !data || n > 1024)
            continue;
        const uint32_t id = model_id_of(model);
        IdOut o{};
        for (uint32_t i = 0; id != INVALID_MODEL && i < n && rd(data + 0x20 * size_t(i), h); ++i)
            if (h && model_outfit_id(id, h, o) && std::any_of(std::begin(anatomy::OUTFIT_WITH), std::end(anatomy::OUTFIT_WITH), [&](const auto& w) { return w.piece == static_cast<uint32_t>(o.v[1]); }))
                g_nude_kits.push_back({static_cast<uint32_t>(o.v[1]), {model, h}});
    }
    static bool said = false;
    if (at < ALL || said)
        return at >= ALL;
    said = true;
    std::string s;
    char b[40];
    for (size_t i = 0; i < std::min<size_t>(g_nude_kits.size(), 40); ++i)
        snprintf(b, sizeof b, " %08x of %016llx", g_nude_kits[i].name, static_cast<unsigned long long>(g_nude_kits[i].kit.model)), s += b;
    logf("owners: %zu outfits with a nude body's pieces:%s", g_nude_kits.size(), s.c_str());
    return true;
}
std::vector<Kit> kits_with(uint32_t h)
{
    std::vector<Kit> v;
    if (rule::anatomy_piece(h)) {
        for (const auto& o : anatomy::OUTFIT_WITH)
            if (o.body == h)
                for (const auto& k : g_nude_kits)
                    if (k.name == o.piece)
                        v.push_back(k.kit);
    }
    for (const auto& p : g_people)
        if (!p.builtin && std::any_of(p.items.begin(), p.items.end(), [&](const auto& i) { return i.h == h; }) && people::allowed(p).empty())
            v.push_back({p.model, p.outfit});
    return v;
}
// The game refused this piece, or it will be wanted soon. Memory only: it may be called while the game dresses her.
void need(uint32_t h, bool missed)
{
    if (!g_wants.count(h) && g_wants.size() >= 64)
        return;
    auto& w = g_wants[h];
    w.missed |= missed;
    if (w.listed && w.at > w.from.size() && g_now - w.since > 120)  // nobody brought it then: perhaps now
        w.at = 0, w.listed = false, w.again();
    if (!w.in)
        return;
    if (missed && w.here > 0 && model_outfit_loaded(w.id, w.outfit))
        ++w.at;  // that one is there and does not bring it: the next
    w.again();
}
void tick()
{
    auto& [loading, next, early] = g_time;
    if (g_loading) {
        loading = true;
        return;
    }
    if (loading) {  // what was asked for before a load is gone
        loading = false;
        for (auto& [h, w] : g_wants)
            if (!w.in)
                w.again();
    }
    if (g_now < next)
        return;
    next = g_now + 0.05;
    if (g_now >= early) {  // what the nude view and the kept layers need is asked for before she stands there without it
        early = g_now + 1;
        const auto known = [](uint32_t h) {
            const Item i{h, people::BASE};
            return refused_raw(&i, 1) < 0;
        };
        if (!g_side && (g_nude_on || soon == g_side))
            for (const uint32_t h : {g_donor.bare.nipples, g_donor.bare.lower})
                if (h && h != anatomy::LUCIA_NIPPLES && !g_wants.count(h) && !known(h))
                    need(h, false);
        if (g_side && (g_nude_on || soon == g_side))  // another man's skin colour: a man's piece that comes with another model
            if (const uint32_t h = man_piece_wanted(); h != anatomy::JASON_PIECE && !g_wants.count(h) && !known(h))
                need(h, false);
        for (auto& [h, w] : g_wants)  // a load lets go of every model: asked for again while the piece is wanted
            if (w.in && (is_kept(h) || (g_side && (zone_of(h) >= 0 || h == man_piece_wanted())) || h == g_donor.bare.nipples || h == g_donor.bare.lower) && !model_outfit_loaded(w.id, w.outfit))
                w.again();
    }
    for (auto& [h, w] : g_wants) {
        if (w.in || w.at > w.from.size())
            continue;
        if (!w.listed) {
            if (rule::anatomy_piece(h) && !nude_kits())
                return;
            w.from = kits_with(h), w.listed = true, w.since = g_now;
        }
        if (w.at >= w.from.size()) {
            logf("owners: nobody of %zu brings %08x", w.from.size(), h);
            w.at = w.from.size() + 1;
            continue;
        }
        const Kit& k = w.from[w.at];
        if (g_now - w.asked > 2) {
            w.id = model_id_of(k.model);
            const uint32_t kit = w.id == INVALID_MODEL ? 0 : first_outfit(k.model, k.outfit);
            if (!kit || !model_outfit_id(w.id, kit, w.outfit)) {
                ++w.at, w.again();
                continue;
            }
            if (!model_outfit_loaded(w.id, w.outfit))
                request_model_wearing(w.id, w.outfit);  // (never given back by hand: it goes with the game's script at the next load)
            w.asked = g_now;
        }
        if (!model_outfit_loaded(w.id, w.outfit)) {
            if (w.here = 0; g_now - w.since > 10)
                ++w.at, w.again();
            continue;
        }
        if (w.here <= 0)
            w.here = g_now;
        if (g_now - w.here < 0.3)
            continue;  // the pieces are listed a moment after the model
        w.in = true;
        g_refused.erase(h);
        logf("owners: %016llx is in memory for %08x%s", static_cast<unsigned long long>(k.model), h, !w.missed ? "" : g_side ? ": Jason is dressed again" : ": Lucia is dressed again");
        if (!w.missed)
            continue;
        w.missed = false;
        for (auto& p : g_peds)
            p.redo = p.ours, p.tries = 0, p.tried.clear();
        g_look_now.store(true);
    }
}
}  // namespace owners
