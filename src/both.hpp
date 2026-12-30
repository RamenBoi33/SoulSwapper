// Two people, one mod. Everything the mod keeps about somebody (who they look like, the outfits made for them, their sliders, their
// saved people and characters) is there once, and is about Lucia. Jason's lies put by and is swapped in while the mod works on him:
// so what works for her works for him, and neither can get anything of the other's. A swap is a few dozen pointers.
// Only under g_mx. Included inside soulswapper.cpp's namespace, after everything it names. SPDX-License-Identifier: GPL-3.0-or-later
auto kept_of_one()
{
    return std::tie(g_donor, g_plain, g_memory, g_learner, g_body, g_shape, g_mine, g_back_to, g_kit, g_outs, g_peds, g_have, g_photos, g_photos_new, g_photos_rev, g_nude_on, g_nude, g_kept, g_own_weight,
                    g_her_shape, g_hair, g_hold, g_model_word, g_model_id, g_model_outfit, g_hold_look, g_hold_next, g_next_look, g_lost_since, g_people, g_salon, g_lucia_own, g_look, g_shape_of, g_build,
                    g_marks_of, g_tints_of, g_worn_ever, g_sliders, g_character, g_undo, g_said, g_said_at, g_characters, g_char_text, g_char_text_of, g_change, g_live, g_near, g_grab, g_grabbed_file,
                    g_fetch, owners::g_wants, owners::g_time, iris::t, iris::want, iris::next_try, iris::tries, iris::told, iris::note, iris::others, iris::follow_next);
}
template <class T>
struct Values;
template <class... T>
struct Values<std::tuple<T&...>> {
    using type = std::tuple<T...>;
};
Values<decltype(kept_of_one())>::type g_other = kept_of_one();  // of the one it is not about, at first as empty as the other
void enter(int side)
{
    if (side == g_side || side < 0 || side > 1)
        return;
    auto now = kept_of_one();
    [&]<size_t... I>(std::index_sequence<I...>) {
        using std::swap;
        (swap(std::get<I>(now), std::get<I>(g_other)), ...);
    }(std::make_index_sequence<std::tuple_size_v<decltype(now)>>{});
    g_side = side;
    rule::who = WHOS[side];
}
bool iris_elsewhere() { return std::get<iris::Tint>(g_other).entry != 0; }
// A load: neither stands there nude any more.
void nude_off_both()
{
    g_nude = {};
    std::get<Nude>(g_other) = {};
    g_nude_bare = false;
}
// Nothing was ever changed on Jason, and nothing is set: he is left to the game altogether.
bool untouched() { return g_side && g_plain && g_worn_ever.empty() && g_kept.empty() && g_sliders.empty() && g_shape.empty() && g_back_to.empty() && !g_hair.any() && !skin::g_set[1].used && !g_change.on && iris::want < 0; }
