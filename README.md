<p align="center"><img src="art/header.webp" alt="Soul Swapper" width="100%"></p>

# Soul Swapper

A small mod for GTA VI **1.0.2.1** under Vodka with VISE. It gives Lucia the head, face, body and skin of a woman
saved from the game's world, and leaves everything else to the game: hair, hair colour, makeup, nails, clothes,
accessories, fat and muscle all keep working as the game does them.

A few women come with it, and you can save your own.

**State: experimental.** Written for one game build. It checks the game's code before it hooks anything and stays off
if that is not 1.0.2.1's. Expect rough edges.

- [What you need](#what-you-need)
- [Install](#install)
- [First steps](#first-steps)
- [Features](#features)
- [How it differs from Modmee](#how-it-differs-from-modmee)
- [If something is wrong](#if-something-is-wrong)
- [Build from source](#build-from-source)
- [Credits](#credits) and [licence](#licence)

<p align="center"><img src="art/face.png" width="36" alt=""> <img src="art/face.png" width="64" alt=""> <img src="art/face.png" width="36" alt=""></p>

## What you need

| | |
|---|---|
| Game | GTA VI, build **1.0.2.1**. On any other build the mod stays off. |
| Runner | Vodka **0.9.0** |
| Mod loader | VISE **0.9.7**, with its `plugins` folder |
| Keys | `F5` and `F3` free, or [your own keys](#change-the-keys). Vodka's performance overlay must not be on either, see [below](#free-the-keys). |
| Not at the same time | The Modmee Character Editor. Only one of the two can be on, see [below](#with-modmee-installed). |

## Install

Download `SoulSwapper-<version>.zip` from the **Releases** page of this repository. It holds:

```
soulswapper.asi        the mod
soulswapper\           starter data: settings, four saved women, bikini outfits
README.md, LICENSE, NOTICE*.md
```

**First install**

1. Close the game.
2. Copy `soulswapper.asi` **and** the `soulswapper` folder into the `plugins` folder of your Vodka install, so you have
   `plugins\soulswapper.asi` and `plugins\soulswapper\soulswapper.ini`.
3. [Free the keys](#free-the-keys): Vodka's performance overlay must not be on `F5` or `F3`.
4. Start the game and press `F5`.

### Free the keys

Soul Swapper uses `F5` for its menu and `F3` to save the nearest woman. Vodka's **performance overlay** has a key of
its own (`F9` unless you changed it). Before you play, make sure that key is **off, or set to a key that is neither
`F5` nor `F3`**. In Vodka 0.9.0 the overlay key is set in the in-game settings (`F10`) or in the launcher.

If you would rather keep Vodka's key, change Soul Swapper's instead.

### Change the keys

Both keys are set in `plugins\soulswapper\soulswapper.ini`, a text file you can edit with Notepad. Nothing has to be done
in the game or in the mod's menu, and a change made while the game runs is picked up within a second.

```ini
menu_key = F5
add_key = F3
```

| You can write | Examples |
|---|---|
| A function key, a letter or a digit | `F5`, `F12`, `K`, `7` |
| A number pad key | `Num0` to `Num9` |
| One of these named keys | `Insert`, `Home`, `End`, `PageUp`, `PageDown`, `Pause`, `ScrollLock` |
| One of these signs | `` ` `` `-` `=` `[` `]` `\` `'` `,` `.` `/` |
| Ctrl, Alt or Shift in front | `Ctrl+F5`, `Alt+K`, `Ctrl+Shift+Home` |
| No key for saving a woman | `add_key = none` (the menu has the same thing as an entry) |

A key the file cannot read is left as it was, and the log names it.

**Updating**

Close the game and replace `plugins\soulswapper.asi` only. Leave your `plugins\soulswapper` folder alone: it holds your
saved women, characters, bikini outfits, eye colours and settings, and copying the starter folder over it would
replace your settings with the starter ones.

**Updating from 0.7.15 or 0.7.16**

Up to 0.7.16 the mod's files were named `modelswap`. From 0.8.0 they are named `soulswapper`:

1. Close the game.
2. **Delete `plugins\modelswap.asi`** and copy `soulswapper.asi` into `plugins`. With both files there, the new one
   stays off and says so in its log.
3. Do **not** copy the starter `soulswapper` folder. On its first start the mod renames your `plugins\modelswap` folder
   to `plugins\soulswapper` and `modelswap.ini` to `soulswapper.ini`, with everything you saved in it.

**Removing**

Close the game and delete `plugins\soulswapper.asi`. Lucia is the game's own again. Delete `plugins\soulswapper` as well if
you do not want to keep what you saved.

To switch it off without removing it, set `enabled = 0` in `plugins\soulswapper\soulswapper.ini`. That can be done while
the game runs; Lucia is the game's own from her next change of clothes.

### With Modmee installed

Soul Swapper stops itself when it finds Modmee loaded as well. Keep the one you are not using out of `plugins`, for
example in `plugins\.disabled`. From a copy of this source placed beside the `plugins` folder, `switch.ps1` moves them
for you:

```
powershell -ExecutionPolicy Bypass -File switch.ps1 soulswapper
powershell -ExecutionPolicy Bypass -File switch.ps1 modmee
powershell -ExecutionPolicy Bypass -File switch.ps1 status
```

<p align="center"><img src="art/face.png" width="64" alt=""></p>

## First steps

| Key | What it does |
|---|---|
| `F5` | Opens and closes the Soul Swapper menu |
| `F3` | Saves the woman nearest to Lucia, without opening the menu |

Both can be changed in a text file, see [change the keys](#change-the-keys).

The menu works with the keyboard and the mouse: click an entry, drag a bar, middle-click and drag to move the camera.
The game's own controls are off while it is open.

1. Press `F5`, open **Saved women**, pick one and choose **Put on Lucia**.
2. Open **Body and skin** to change proportions and skin.
3. Open **Eye colour** to give her a colour of your own.
4. When you like her, **Save as a new character**.

To add a woman of your own, stand next to her in the game and press `F3`.

<p align="center"><img src="art/face.png" width="36" alt=""> <img src="art/face.png" width="36" alt=""> <img src="art/face.png" width="36" alt=""> <img src="art/face.png" width="36" alt=""> <img src="art/face.png" width="36" alt=""></p>

## Features

**Saved women**

- Stand near a woman, save her, put her on Lucia. They are kept in the mod's folder, not in a save game, so they are
  there in every playthrough.
- Each saved woman has her own switches for what comes across: head, face and body (with their skin colour);
  proportions; freckles and moles; tan and flush. A switch that is off does not take anything away from Lucia, it only
  stops that part from coming across. So one woman's head can go with another's proportions and a third's freckles.

**Body and skin**

- One set of proportion sliders in tabs, with a reset for each tab.
- **Bounce** as its own tab.
- **Skin** as its own tab: lighter / darker, paler / redder, a cold tint, tan lines (ready-made sets or your own mix),
  sunburn and flush, freckles and moles, cellulite, stretch marks. Every layer is one the game has for its own people.
- Skin that is brought over from a saved woman shows up in these pickers.

**Eye colour**

- Hue, saturation and brightness bars, and colours you save under a name.
- As many colours in a row as you like.
- The colour also shows on the Lucia in the pause menu and in previews.
- **Her own eyes instead** gives the game's eyes back.

**Characters**

- Lucia as she is now, whole, under a name: save, load, save over, rename.

**View**

- A camera beside the menu that follows the tab you are on, with **Reset camera**.
- **Show her in a bikini**, with several outfits you save yourself from what she is wearing.
- **Test in game**: play on as she is, to see her move before you save.

**What stays the game's**

- Hair, hair colour, eyebrows and lashes, makeup, nails, clothes, accessories, fat and muscle. Salons and shops work
  on Lucia as they do without the mod.

**What it never does**

- Tattoos, clothes, badges and jewellery do not come across from another person.
- Only adult women can be saved.

<p align="center"><img src="art/face.png" width="64" alt=""> <img src="art/face.png" width="36" alt=""> <img src="art/face.png" width="64" alt=""></p>

## How it differs from Modmee

Soul Swapper was made from the Modmee Character Editor's code (see [credits](#credits)) and does one part of what
Modmee does. Modmee is a full character editor. If you want to build and edit a whole character from a mod, use
Modmee.

| | Soul Swapper |
|---|---|
| What it changes | Head, face, body, skin and eye colour. Nothing else. |
| Everything else | Left to the game: salons and shops work on Lucia as they do without the mod. |
| Where the women come from | Any adult woman you stand next to in the game. |
| Mixing | Per woman: head from one, proportions from another, freckles from a third. |
| Menu | One menu with tabs, keyboard and mouse, a camera that follows the tab. |
| Settings | One readable text file, read again while the game runs. |
| Safety | Compares the game's code at every place it hooks with build 1.0.2.1 and stays off on a mismatch. |
| Size | About 13,000 lines of source, a little over half of them from Modmee. |

What you give up: Soul Swapper has no character creator, no outfit or tattoo editing and no men.

<p align="center"><img src="art/face.png" width="36" alt=""> <img src="art/face.png" width="64" alt=""> <img src="art/face.png" width="36" alt=""></p>

## If something is wrong

The mod writes what it does to `plugins\soulswapper\soulswapper.log`. A line starting with `NOT RUNNING:` says why it is
off.

| What you see | Likely reason |
|---|---|
| A key opens Vodka's performance overlay as well | Both use the same key: [free the keys](#free-the-keys) or [change the keys](#change-the-keys) |
| `F5` does nothing | The file is not in `plugins`, VISE is not loaded, or the log says `NOT RUNNING` |
| `NOT RUNNING: this is not game build 1.0.2.1` | Another game build. The mod does not guess. |
| `NOT RUNNING: Modmee is on as well` | Move one of the two out of `plugins` |
| `NOT RUNNING: the game's code at ... is not 1.0.2.1's` | Something changed a game routine the mod uses. Update to 0.8.1 or later: it works beside another mod's hook where it can, and otherwise its log names the mod and lists the loaded plugins. Send those log lines with a report. |
| `NOT RUNNING: the game's routine at ... is changed already, by another mod (name)` | That mod and Soul Swapper change the same routine. Only one of the two can be on. |
| `NOT RUNNING: the old modelswap.asi is still in the plugins folder` | Delete `plugins\modelswap.asi` |
| "Eye colour does not work with this game or renderer version." | The eye colour part checks the renderer as well and stays off when it does not know it |
| A saved woman says "proportions only" | Her head is not a piece of its own in the game, so only her proportions can come across |

Eye colours are made on your computer from the game's own eye texture and kept in `plugins\soulswapper\eyes`. That
folder can be deleted while the game is closed; it is filled again as needed.

## Build from source

Visual Studio 2022 (toolset 14.44) with its CMake.

- `build-install.bat` builds, runs the three test programs and installs `soulswapper.asi` into `..\plugins`
  (set `SOULSWAPPER_PLUGINS` for another folder). The game must be closed. On a first install it copies `defaults\` to
  `plugins\soulswapper\`; data that is already there is never overwritten.
- `sh build.sh` builds and tests only.
- `python tools\make_release.py` makes `release\SoulSwapper-<version>.zip` from the built file, `defaults\` and the
  notices.

No game files, meshes or textures are part of this source or of the release zip. The tables in `src\*_tables.hpp` are
lists of the game's own identifiers; the scripts in `tools\` made them from dumps that are not included.
`src\face.hpp` is the menu's face, made by `tools\gen_face.py` from a larger copy of `art\face.png`. The pictures in
`art\` are the author's own and are only used by this page.

`src\controls.hpp` is every control the game knows (all are off while the menu is open), read out of the game's exe
by `tools\gen_controls.py`; run it again for another game build.

<p align="center"><img src="art/face.png" width="64" alt=""></p>

## Credits

- Made from **Modmee Character Editor 0.41.1** (GPL-3.0): the calls into the game, the dress hook, the eye colour
  engine and the bounce spring. Changed December 2026; see `NOTICE.md`.
- Built on research, layouts and item tables by **KLVS and Z-ROX** (GPL-3.0-or-later, `NOTICE-Z-ROX.md`).
- Wardrobe catalogue: VISE (letilav0, MIT) and Kerosene (ACDevkit, MIT), see `NOTICE-wardrobe.md`.
- `third_party/vise`: VISE SDK headers (letilav0, MIT).

## Licence

GPL-3.0-or-later, see `LICENSE`. The release zip is built from this source. If you pass the mod on, pass on this
source and these notices too.

<p align="center"><img src="art/face.png" width="160" alt=""></p>
