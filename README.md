<p align="center"><img src="art/header.webp" alt="Soul Swapper" width="100%"></p>

# Soul Swapper

Give Lucia the head, body and skin of any woman in GTA VI, and Jason those of any man. Hair, makeup, clothes, fat and
muscle stay the game's, so salons, shops and the gym work as they always do.

<p align="center">
<img src="art/shot-before.webp" width="330" alt="Lucia as the game has her">
<img src="art/shot-after.webp" width="330" alt="Lucia with a saved woman's head and body, in the same clothes, hair and makeup">
<br><i>Left: Lucia. Right: a saved woman on her, with the same hair, makeup and clothes.</i>
</p>

**You need:** Vodka **0.9.0 or newer**, VISE **0.9.7 or newer**, and game build **1.0.2.1** exactly: the mod stays off on
any other game build. It is still experimental.

## Install

1. Download `SoulSwapper-<version>.zip` from [Releases](../../releases) and close the game.
2. Copy `soulswapper.asi` **and** the `soulswapper` folder into Vodka's `plugins` folder.
3. Make sure Vodka's performance overlay is not on `F5` or `F3`.
4. Start the game and press **F5**.

**Update:** replace `soulswapper.asi` and the `soulswapper\default_people` folder. Leave the rest of `soulswapper` alone:
it holds everything you saved.<br>
**Remove:** delete `soulswapper.asi`. Lucia and Jason are the game's own again.

## How to use it

| Key | |
|---|---|
| `F5` | Open or close the menu |
| `F3` | Save the woman nearest to you, or the nearest man if no woman is near |
| `Tab` | In the menu: switch between Lucia and Jason (on the slider pages: the next tab) |

The menu works with mouse or keyboard. Drag beside it to turn Lucia, and use the wheel to zoom. The steps below are
Lucia's; [Jason's tab](#jason) works the same way.

<p align="center"><img src="art/shot-main.webp" width="760" alt="The menu, with Lucia beside it"></p>

### 1. Save a woman

21 women come with the mod. To add your own, stand near her and press `F3`, or open **Saved women** and search the whole
game: type a name, or fold out a list (story, mission, ambient, the rest).

<p align="center"><img src="art/shot-save.webp" width="760" alt="Standing near a tattoo artist: the menu offers to save her"></p>
<p align="center"><img src="art/menu-find.png" width="380" alt="The search page: a box to type a name in, and four lists"></p>

### 2. Put her on Lucia

Choose what comes across, then **Put on Lucia**. Every woman has her own switches, so you can mix one woman's head with
another's proportions and a third's freckles.

<p align="center"><img src="art/shot-switches.webp" width="760" alt="Vicki's page: the switches for what comes across from her"></p>
<p align="center"><img src="art/shot-swapped.webp" width="760" alt="The tattoo artist, and Lucia next to her with her face"></p>

### 3. Make her yours

**Body and skin** has sliders for her proportions, bounce and skin: tone, tan lines, sunburn, freckles, areolas, marks,
cellulite, stretch marks and veins. **Gear** has sliders for how her hat sits (shift, depth, size, tilt, turn and lean; the
shared ones also shape a hoodie's hood) and a **Glasses position** control (game's, down or raised). **Eye colour** takes
any colour.

<p align="center"><img src="art/shot-body.webp" width="760" alt="The waist sliders"></p>
<p align="center"><img src="art/shot-eyes.webp" width="760" alt="Choosing an eye colour"></p>
<p align="center"><img src="art/menu-skin.png" width="380" alt="The skin sliders"></p>

### 4. Save the character

**Save as a new character** keeps the whole look under a name. **Undo** takes back your last changes, and **Back to
normal Lucia** takes everything off.

### Jason

Jason has a tab of his own in the menu, with his own saved men and characters. What you do there never changes Lucia, and
both keep their looks whoever you play.

<p align="center"><img src="art/shot-jason.webp" width="760" alt="Jason's tab in the menu, open on his body hair, with Jason beside it"></p>

- **Saved men** starts with Jason alone. Stand near a man and save him from there, or search the men of the game.
- **Body hair** has a tab where Lucia has bounce: chest, legs and armpits. Bring another man's with him, keep Jason's own, or have none.
- **Eye colour**, the skin sliders and his proportions work as Lucia's do. Areolas, veins, bounce and **Body skin** are hers only.
- His beard stays the barber's.

## Good to know

- **Vanilla first.** Soul Swapper adds to the game's own customization and does not replace it. Hair, makeup,
  clothes and tattoos are still done in the game's shops and salons. Modmee is the one that is meant to do everything.
- **You can change the one you are not playing.** Open the other tab and a copy of her, or of him, stands beside you until you
  close the menu. What you change goes on the real one. The copy does not come during missions and cutscenes, in vehicles or in the water.
- **Hair and makeup are the game's own.** Up to 0.9.22 the mod remembered Lucia's salon choices and put them back, in every
  playthrough. `remember_salon = 1` in `soulswapper.ini` brings that back.
- **Body skin**, on the Skin tab, swaps a woman's body for the classic, toned or heavy one of the same skin tone. A few bodies in
  the game, Lucia's own among them, come in one kind only; the row says so.
- Lucia keeps her own fat and muscle. To use another woman's build instead, switch on **Her build** on that woman's page.
- While a woman is on Lucia, the switches on that woman's page work at once: off gives Lucia her own back.
- **Use Lucia's weight and muscle**, on the first page, goes over every woman, saved character and fat or muscle slider at once.
  Switch it off and they are all as they were.
- Lucia keeps her own tattoos, from the game's shops or from other mods.
- Another woman's tattoos, clothes and jewellery never come across. Scars and other marks can, under **Other layers** on a woman's page.
- What you save is in the mod's folder, not in a save game, so it is there in every playthrough.
- An update never touches the characters or women you saved. The ones that come with the mod have their own folder, `default_people`. If
  you change one, your version is kept in `people` and is the one used. If you remove one, she stays removed.
- **Works with LarpMoreBetter.** Both can be on together, thanks to **albert79711**.
- Soul Swapper and the Modmee Character Editor cannot be on together.

## Help

`plugins\soulswapper\soulswapper.log` says what the mod does. A line with `NOT RUNNING:` says why it is off.

<details>
<summary><b>Something is wrong</b></summary>

| What you see | What to do |
|---|---|
| `F5` does nothing | Check that `soulswapper.asi` is in `plugins` and VISE is loaded, then look in the log |
| `F5` or `F3` opens Vodka's overlay as well | Change the key in Vodka's settings (`F10`) or in the launcher, or change Soul Swapper's |
| `this is not game build 1.0.2.1` | The mod only works on that build |
| `Modmee is on as well` | Move one of the two out of `plugins` |
| `the old modelswap.asi is still in the plugins folder` | Delete `plugins\modelswap.asi` |
| `the game's routine at ... is changed already, by another mod` | The two mods cannot be on together |
| A woman says "proportions only" | Her head is not a separate piece in the game, so only her proportions can come across |
| People react as if she were nude | Set `log_reactions = 1` in `soulswapper.ini`, play until it happens, then open an issue with the log. It changes nothing in the game |
| A woman has no areolas | Turn up **Areolas** on the Skin tab. The game may not have made hers yet when she was saved |

Still stuck? Open an issue and add the log.

</details>

<details>
<summary><b>Change the keys and other settings</b></summary>

Edit `plugins\soulswapper\soulswapper.ini` with Notepad. Changes work within a second, also while the game runs.

```ini
menu_key = F5
add_key = F3
```

Function keys, letters, digits, `Num0` to `Num9`, `Insert`, `Home`, `End`, `PageUp`, `PageDown`, `Pause`, `ScrollLock` and
most signs work, with `Ctrl+`, `Alt+` or `Shift+` in front if you like. `add_key = none` turns the save key off. The file
explains the other settings.

</details>

<details>
<summary><b>Update from 0.7</b></summary>

The files were called `modelswap` then. Close the game, delete `plugins\modelswap.asi` and copy in `soulswapper.asi`, but
**not** the `soulswapper` folder. Start the game once: the mod renames your old folder itself and keeps everything in it.
After that, copy `default_people` into it for the women that come with the mod.

</details>

<details>
<summary><b>Build it yourself</b></summary>

You need Visual Studio 2022 with CMake.

- `build-install.bat` builds, tests and installs into `..\plugins`. Close the game first.
- `sh build.sh` builds and tests only.
- Pull requests go to the `dev` branch, not to `main`.
- `python tools\make_release.py` makes the release zip.

No game files are in this source or in the zip. The tables in `src` are lists of the game's own identifiers.

</details>

## Credits

- Made from **Modmee Character Editor 0.41.1** (GPL-3.0), see `NOTICE.md`.
- Research, layouts and item tables by **KLVS and Z-ROX** (GPL-3.0-or-later), see `NOTICE-Z-ROX.md`.
- **albert79711**: LarpMoreBetter support, and the **Body skin** choice (classic, toned, heavy).
- Wardrobe catalogue from VISE (letilav0, MIT) and Kerosene (ACDevkit, MIT), see `NOTICE-wardrobe.md`.
- VISE SDK headers by letilav0 (MIT).

Licence: **GPL-3.0-or-later**, see `LICENSE`. If you pass the mod on, pass on this source and these notices too.

<sub>Now with Jason.</sub>
