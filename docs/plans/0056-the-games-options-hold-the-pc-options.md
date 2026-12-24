---
id: "0056"
title: OPTIONS opens one menu with the PC options and the game's settings
status: done
state_items: S014
created: 2026-12-24
---

# 0056 — OPTIONS opens one menu with the PC options and the game's settings

psxport plan 0281 for Crash Team Racing. A player looks for the resolution or 60 fps under OPTIONS; the game has that row
only in its pause menus, with volumes, stereo and vibration behind it, and none in its main menu.

## The form

OPTIONS opens the port's menu (`assets/menu/`) over the screen it was chosen on. The other form, more rows on the game's
own options screen, does not suit this game: that screen is one fixed page whose row positions, count and highlight bars
are constants of one procedure (`MainFreeze_MenuPtrOptions`), it is full with six rows, and there are about sixteen
settings. The port's menu has the pages already and needs only its look and the rows.

- Pause: every pause menu runs one procedure, `MainFreeze_MenuPtrDefault`. The port owns its OPTIONS row and leaves the
  rest to the game; the pause menu stays the active menu behind the port's.
- Main menu: OPTIONS is the last row, in the game's own table and font (string `0xE`). `ui::TitleMenu` holds the port's two
  rows, CONTINUE first and OPTIONS last, and gives the procedure the game's table for each call, as CONTINUE did
  (plan 0052). The demo's countdown stands still while the menu is open.
- Closing: psxport keeps the closing press from the game until it is let go.

## The game's settings

| retail row | here |
|---|---|
| FX, MUSIC, VOICE | Sound: Effects, Music, Voices, 0 to 100 % in steps of 5. The defaults 85, 70 and 100 are the game's 215, 175 and 255 of 255 to the nearest step |
| MODE | Sound: Speakers |
| DUAL SHOCK, vibrate on or off | left out: psxport drives no motor. Comes with rumble |
| CONFIGURE ANALOG | left out: the game shows it only for a NeGcon or JogCon, and psxport presents neither, so nobody could reach it before either |

`ui::GameOptions` keeps them in the settings file and gives the game what differs before each frame, through
`howl_VolumeSet` and `howl_ModeSet`, so a loaded save does not bring old volumes back. It holds off while the game itself
has the volumes lowered and will put its own copy back: a level load's fade, a mask hint, a scene script's volumes
(ctr-decomp `docs/options.md`). A player whose settings file does not have them yet keeps what the save file holds, once.
In the pause menu a moved volume plays the sample the game's own sliders play.

## The look

The game's menu boxes: dark glass, a thin mint line, a hard shadow, an orange bar over the chosen row. The lettering is
Caesar Dressing for titles and the first page and Goldman Bold for rows, both under the SIL Open Font License
(`assets/menu/*-OFL.txt`); the arrows are drawn by `tools/art/menu_arrows.py`.

## Seen, 2026-12-24

Pictures for the screens, values read from the running game for the rest.

- Main menu, with and without CONTINUE: OPTIONS is the last row and opens the menu; the demo does not start behind it; closing
  leaves the row and the title as they were.
- Pause in a race and in an adventure hub: the same, the game still paused; Resume then goes on.
- Effects, Music and Speakers reached the game (217 to 191, 179 to 128, stereo to mono), held into a race and after a restart.
- A save made with 75 %, 50 % and mono: an empty settings file took them from it; a settings file with 90 %, 30 %, 80 % and stereo
  kept its own, also after CONTINUE into the hub and the mask's hint there, which lowers the music and puts it back.

Not seen: a podium or boss scene with changed volumes, the backup rows with backups to load, a phone's screen.

The Controls page has an empty `#key_bindings` for psxport plan 0282.
