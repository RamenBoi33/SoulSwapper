// The names of the "Other layers" page: which slider a shape layer sets, or what a skin layer is and where on the body.
// Included by menu.hpp, inside soulswapper.cpp's namespace. Tick only.
// SPDX-License-Identifier: GPL-3.0-or-later
namespace layer_names {
// What a skin layer is, by the slot of the skin its details go in (the same records skin::read_layer goes through).
// Empty: the game does not have the layer in memory yet.
inline std::string of_skin(uint32_t id)
{
    static std::map<uint32_t, std::string> known;
    if (const auto it = known.find(id); it != known.end())
        return it->second;
    const uintptr_t pre = id && skin::g_world.layer ? skin::g_world.layer(id) : 0;
    int8_t slot[29];
    uintptr_t refs = 0;
    uint8_t zone = 0xff;
    if (!pre || !rd(pre + 0x50, zone) || zone > 4 || !safe_read(pre + 0x18, slot, sizeof slot) || !rd(pre + 0x40, refs) || refs < 0x10000)
        return "";
    const char* what = nullptr;
    for (int s = 28; s >= 0 && !what; --s) {  // the marks and spots are in the later slots, the tints in the first
        uint8_t on = 0;
        if (slot[s] < 0 || !rd(refs + size_t(slot[s]) * 0x80 + 0x75, on) || on != 1)
            continue;
        const int g = skin::group_of(s);
        what = g == skin::COLOUR ? "Tan or flush" : g == skin::SPOT ? "Freckles or moles" : s >= 19 && s < 23 ? "Scar or mark" : nullptr;
    }
    constexpr const char* ZONES[] = {", face", ", torso", ", legs", "", ""};
    return known[id] = std::string(what ? what : "Skin detail") + ZONES[zone];
}
inline std::string name(const people::Person& p, const people::Piece& i)
{
    const uint32_t place = i.place ? i.place : people::known_place(i.h), group = people::group(p, i.h);
    if (const uint32_t up = shape_layers::slider_at(place))
        for (const auto& s : people::SLIDERS)
            if (s.up == up) {
                int pct = 0;
                char b[16] = "";
                if (shape_layers::step_of(i.h, pct))
                    snprintf(b, sizeof b, pct ? " %+d %%" : " %d", pct);
                return std::string(s.name) + b;
            }
    if (const std::string s = group == people::GROUP_SKIN ? of_skin(people::drawn(p, i.h)) : ""; !s.empty())
        return s;
    return people::layer_name(group);
}
}  // namespace layer_names
