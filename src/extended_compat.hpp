// ExtendedShops compatibility: the public API header is copied unchanged (MIT-style notice in the header itself).
// Soul Swapper only reads this table. It never calls release_slot and never changes anything in ExtendedShops.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "../third_party/extendedshops_api.h"
#include <cstdint>
#include <unordered_set>
#include <vector>

namespace compat {
struct ExtendedShops {
    const ES_Api* api = nullptr;
    double next_check = 0;
    bool got_changes = false;
    uint32_t changes = 0;
    bool was_ready = false;
    bool shop_open = false;
    std::unordered_set<uint32_t> active; // styles ExtendedShops keeps on Lucia in the loaded save

    uint32_t original(uint32_t h) const
    {
        return api && api->size >= ES_API_SIZE_1_2 && api->original_kit ? api->original_kit(h) : h;
    }

    void refresh_active()
    {
        active.clear();
        if (!api || api->size < ES_API_SIZE_1_1 || !api->active_styles)
            return;
        constexpr uint32_t kLuciaModel = 0x3F959856u; // the model hash the mod API wants
        uint32_t n = api->active_styles(kLuciaModel, nullptr, 0);
        if (!n || n > 4096)
            return;
        std::vector<uint32_t> kits(n);
        const uint32_t got = api->active_styles(kLuciaModel, kits.data(), n);
        kits.resize(got < n ? got : n);
        for (const uint32_t kit : kits) {
            active.insert(kit);
            active.insert(original(kit)); // fitted copies, in case the API ever hands one out
        }
    }

    void refresh(double now)
    {
        if (!api) {
            if (now < next_check)
                return;
            next_check = now + 1.0;
            api = es_api_get();
            if (!api)
                return;
            got_changes = false;
        }
        const bool ready = !api->is_ready || api->is_ready() != 0;
        shop_open = api->is_shop_open && api->is_shop_open() != 0;
        const uint32_t count = api->change_count ? api->change_count() : 0;
        if (ready && (!was_ready || !got_changes || count != changes)) {
            was_ready = true;
            got_changes = true;
            changes = count;
            refresh_active();
        } else if (!ready) {
            was_ready = false;
            active.clear();
        }
    }

    bool present() const { return api != nullptr; }
    bool owns_styles() const { return api != nullptr; }
    bool in_shop() const { return shop_open; }
    // A kit ExtendedShops brings as a virtual item (a style or an NPC garment). The game's own outfit-state add can
    // refuse it while its model is not in the kit store yet: that is temporary, not a piece to leave out for good.
    bool managed_kit(uint32_t h) const
    {
        if (!api)
            return false;
        if (api->find_style) {
            ES_StyleInfo info{};
            info.size = sizeof info;
            if (api->find_style(h, &info))
                return true;
        }
        if (api->size >= ES_API_SIZE_1_3 && api->find_garment) {
            ES_GarmentInfo info{};
            info.size = sizeof info;
            if (api->find_garment(h, &info))
                return true;
        }
        return false;
    }
};
inline ExtendedShops g_ext;
} // namespace compat
