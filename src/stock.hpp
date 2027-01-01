// Lucia's own body, face and skin pieces (Modmee story_body.inc, and her stock tattoo layer 0493f95d), and her stock hair and
// hair colours (never a salon choice).
#pragma once
#include <cstdint>
#include <span>
inline constexpr uint32_t LUCIA_BODY[] = {0xadb206b7,0x9b098d4e,0x144e6ee3,0x9a20772d,0x343c3d48,0x07d27af3,0x492eee75,0x2e50b2e8,0x20b0fcc8,0x117d2b10,0x09ee558b,0x3556a951,0xc59b1098,0x5305781b,0x9d40f390,0x776b20b8,0x72c83830,0x9df06b83,0xc4a50ff5,0x1058a252,0x5ba5864b,0x49400ca6,0x446b58a5,0x0493f95d};
// Her own whole head, face, skin and body as the game dresses her (fresh game, without the tattoo layer): what she gets while the
// donor's pieces are out of memory and the game's outfit has no whole body of its own.
inline constexpr uint32_t LUCIA_OWN[] = {0x2e50b2e8,0x5305781b,0xadb206b7,0x9b098d4e,0x144e6ee3,0x9a20772d,0x07d27af3,0x492eee75,0x776b20b8,0x72c83830};
// The pieces at place 1e047664: how fat or slim a body is, as the game has it. Lucia always wears one of the game's choosing (9d40f390
// or 0493f95d dressed, 22a15897 in the shower), and without it her fat is 0. 0.9.16 and before took the first two off her.
inline constexpr uint32_t BODY_SHAPES[] = {0x01b58f25,0x0493f95d,0x154286cd,0x22a15897,0x29a6278b,0x3d95302f,0x4515b980,0x4eec8703,0x4f23a9d1,0x595dfcfc,0x60b2aa8f,0x7a9cf563,0x8595c4c1,0x9d40f390,0xac77002e,0xbe097ca3,0xbe8672b5,0xc7ac1e45,0xc91ce06d,0xd3dd051d,0xd6304f1e,0xd88fe72d,0xdd206574,0xe3213548,0xf8be3faf};
inline constexpr uint32_t LUCIA_EYES = 0x9b098d4e;  // her own eye look (face/eyes piece)
inline constexpr uint32_t LUCIA_WHOLE[] = {0x9b098d4e,0x144e6ee3,0x492eee75,0x07d27af3};  // eyes, head, upper, lower
// Her natural brows, lashes, brow colour and eye (contact lens) colour. The game's own, like her hair: they stay as the game
// has them, and a made-up pair from the salon (kinds 15 and 16) stands in for all four.
inline constexpr uint32_t LUCIA_FACE_HAIR[] = {0x2e50b2e8,0x5305781b,0x776b20b8,0x72c83830};
inline constexpr uint32_t FACE_HAIR_PLACES[] = {0x7c50ad43,0x83a664e7,0xbb5a1e47,0xbc5d1108};  // brows, lashes, eye colour, brow colour
inline constexpr uint32_t LUCIA_STOCK_LOOK[] = {0x02b84ee7,0xafa8b4c2,0x18661102,0xc3705dc9};
// Jason's anatomy: an outfit with one of these is not hers.
inline constexpr uint32_t JASON_BODY[] = {0x1ffa54dc,0xb9bab173,0x25789079,0x90355d25};
// places on a body that hold hair, hair colour, makeup, nails and tattoos: place, kind
struct LookPlace { uint32_t place; uint8_t kind; };
inline constexpr LookPlace LOOK_PLACES[] = {{0x0242a48f,15},{0x5438003c,0},{0x637bc818,16},{0x7c50ad43,7},{0x83a664e7,9},{0x83bc550a,1},{0x864b03ae,0},{0xb7f3eca1,18},{0xbb5a1e47,10},{0xbc5d1108,8},{0xc9469a2b,19},{0xd45cc3ce,50}};

// Jason's own (Modmee story_body.inc, a fresh game): the same lists for him. His hair, beard, body hair, underwear and dog tags are not in
// them: they stay as the game has them. Unlike Lucia's his own skin layers are in JASON_OWN too, so that Jason himself is all the game's.
inline constexpr uint32_t JASON_OWN[] = {0x025f155a,0x5d08bce5,0xbf43d9dd,0x90355d25,0x1ffa54dc,0x9bb292b4,0x25789079,0xb9bab173,0xbdbfef4d,0x1aa4451f,0xaf03009b,0xaf85056d,0x9b355f82,0x879757f2,0x404369b4,0x4763f298,0x0a10293e,0x97cea2b6};
inline constexpr uint32_t JASON_ALL[] = {0x025f155a,0x5d08bce5,0xbf43d9dd,0x90355d25,0x1ffa54dc,0x9bb292b4,0x25789079,0xb9bab173,0xbdbfef4d,0x1aa4451f,0xaf03009b,0xaf85056d,0x9b355f82,0x879757f2,0x404369b4,0x4763f298,0x0a10293e,0x97cea2b6,0x8595c4c1};
inline constexpr uint32_t JASON_WHOLE[] = {0x90355d25,0x1ffa54dc,0xb9bab173,0x25789079};
inline constexpr uint32_t JASON_FACE_HAIR[] = {0x025f155a,0x5d08bce5,0xbdbfef4d,0x1aa4451f};
inline constexpr uint32_t JASON_STOCK_LOOK[] = {0x6324c736,0xca00e972};
// Whom the mod is about at the moment.
struct Who {
    const char* name;
    const char* file;    // of himself or herself in the bucket
    bool man;
    std::span<const uint32_t> body, own, whole, face_hair, stock, foreign;
    uint32_t head, upper, lower, face, teeth, common;
    uint64_t model;      // the story's
    const char* player;  // the other model of them
};
inline constexpr Who LUCIA_WHO{"Lucia", "lucia", false, LUCIA_BODY, LUCIA_OWN, LUCIA_WHOLE, LUCIA_FACE_HAIR, LUCIA_STOCK_LOOK, JASON_BODY,
                               0x144e6ee3, 0x492eee75, 0x07d27af3, 0x9b098d4e, 0x9a20772d, 0xadb206b7, 0x6B13B6B43F959856ull, "player_lucia"};
inline constexpr Who JASON_WHO{"Jason", "jason", true, JASON_ALL, JASON_OWN, JASON_WHOLE, JASON_FACE_HAIR, JASON_STOCK_LOOK, LUCIA_WHOLE,
                               0x1ffa54dc, 0xb9bab173, 0x25789079, 0x90355d25, 0x9bb292b4, 0xbf43d9dd, 0xFBF1DAE41545B75Dull, "player_jason"};
inline constexpr const Who* WHOS[2] = {&LUCIA_WHO, &JASON_WHO};
