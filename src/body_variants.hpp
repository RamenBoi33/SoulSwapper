// The standard woman's body mesh comes in three body-skin normal variants (classic, toned, heavy) and four skin-tone
// variants. The upper and lower pieces are children of a body-shape parent and carry the tone; swapping only the shape
// keeps the skin colour that matches the head. Read from the game's own character kit data (1.0.2.1).
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
namespace body_variants {
// 0: classic (regular), 1: toned (lean/muscular), 2: heavy (heavier normal)
enum Shape { CLASSIC, TONED, HEAVY, SHAPES };
inline constexpr const char* NAMES[4] = {"as she is", "classic", "toned", "heavy"};
inline constexpr int TONES = 4;
// [tone][upper/lower][shape]
inline constexpr uint32_t VARIANT[TONES][2][SHAPES] = {
    {{0x6675a3a8, 0xd1478b4f, 0x499da9b2}, {0x06bed6f8, 0x88eb74e6, 0x09a9d095}},  // 0x9311440f
    {{0xd16402d4, 0xc842ddd5, 0x5c9871da}, {0x19c25032, 0xb50cef8a, 0x19cc4248}},  // 0xa15ae0a2
    {{0x806b7d17, 0xa6577e3d, 0xbc717a02}, {0x2d338191, 0x085575a3, 0xa1137023}},  // 0xbcd99747
    {{0x4a597a36, 0x0001dc74, 0x2ab6b041}, {0xab917c53, 0xd1f69b2d, 0x634a1faf}},  // 0xc68aaaa9
};
struct Found {
    int tone = -1, part = 0, shape = 0;
    constexpr bool ok() const { return tone >= 0; }
};
constexpr Found find(uint32_t piece)
{
    for (int t = 0; t < TONES; ++t)
        for (int p = 0; p < 2; ++p)
            for (int s = 0; s < SHAPES; ++s)
                if (VARIANT[t][p][s] == piece)
                    return {t, p, s};
    return {};
}
constexpr bool known(uint32_t piece) { return find(piece).ok(); }
// The same tone and body part with the chosen normal variant; unknown pieces stay as they are.
constexpr uint32_t shape_of(uint32_t piece, int shape)
{
    const Found f = find(piece);
    return !f.ok() || shape < 0 || shape >= SHAPES ? piece : VARIANT[f.tone][f.part][shape];
}
}  // namespace body_variants
