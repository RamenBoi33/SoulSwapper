// The four lists of the search page: where each of tables::WOMEN goes, told by her name in the game's files.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <cctype>
#include <iterator>
#include <string>
#include <string_view>
#include <vector>
#include <span>
#include "men_tables.hpp"
namespace women {
enum Group { STORY, MISSION, AMBIENT, REST, GROUPS };
inline constexpr const char* NAMES[GROUPS] = {"Story characters", "Mission characters", "Ambient characters", "The rest"};
// Names that start like this say only in code who she is.
inline constexpr const char* CODED[] = {"ci ", "cmp", "com ", "com-", "con ", "cti ", "ex ", "fro ", "fro-", "ie ", "ie-", "sws ", "csc-", "css-", "aft-", "ag ", "ag-", "ft-", "ho-", "sfh-"};
inline Group group_of(std::string_view name)
{
    std::string n;
    for (const char c : name)
        n += static_cast<char>(tolower(static_cast<unsigned char>(c)));
    if (n.rfind("m ", 0) == 0)
        return MISSION;
    for (const char* c : CODED)
        if (n.rfind(c, 0) == 0)
            return REST;
    // One of many is "... woman 07"; a woman of the story has her own name.
    // ... or "... man 07".
    const size_t end = n.rfind("man ");
    const bool numbered = end != std::string::npos && end + 6 == n.size() && isdigit(static_cast<unsigned char>(n[end + 4])) && isdigit(static_cast<unsigned char>(n[end + 5]));
    return numbered || n.find(" gang") != std::string::npos ? AMBIENT : STORY;
}
// The places in tables::WOMEN, or in tables::MEN, of each group, by name; worked out once.
inline const std::vector<int>& of(int group, bool men = false)
{
    const auto sorted = [](std::span<const tables::Woman> all) {
        std::vector<std::vector<int>> v(GROUPS);
        for (int i = 0; i < static_cast<int>(all.size()); ++i)
            v[group_of(all[i].name)].push_back(i);
        for (auto& g : v)
            std::sort(g.begin(), g.end(), [&](int a, int b) { return std::string_view(all[a].name) < all[b].name; });
        return v;
    };
    static const auto women = sorted(tables::WOMEN), them = sorted(tables::MEN);
    return (men ? them : women)[group];
}
}  // namespace women
