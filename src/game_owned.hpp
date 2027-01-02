// Fat and muscle controls: the game's.
#pragma once
#include <cstdint>
inline constexpr uint32_t GAME_OWNED[38] = {0x083e8443,0x0978bf99,0x1d70bfc2,0x2267feeb,0x334633c1,0x33c4e1ea,0x37657a6b,0x3f088cd7,0x47164eb7,0x49c5ac98,0x4c92b04a,0x525a6395,0x596b89f1,0x5a7029e5,0x6d8264ca,0x722b3991,0x74a5940e,0x7636ca63,0x798aa11f,0x7e5f130b,0x860a629a,0x97d111cf,0x9e37dc2e,0x9ffec641,0xa981e727,0xab82da7b,0xb0c81e7f,0xb3925c52,0xb65f7951,0xc0fd5915,0xc8a41369,0xe79422cf,0xefc4dbff,0xefc858c0,0xf8ca1901,0xfb039566,0xfbc18785,0xfc1aaed3};
// Controls the game drives from what is worn, not from the body or face: 1192d2c0 is the glasses raised/down
// switch read by Glasses_Accessory_BaseDeformation (1 = raised on top of the head). Saving a person while she
// wears raised glasses captures it; writing it back on someone in down glasses raises theirs.
inline constexpr uint32_t GLASSES_POSE = 0x1192d2c0;
inline constexpr uint32_t OUTFIT_OWNED[1] = {GLASSES_POSE};
