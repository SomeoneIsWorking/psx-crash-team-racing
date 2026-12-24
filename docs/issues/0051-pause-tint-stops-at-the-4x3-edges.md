---
id: 0051
title: The pause screen's sepia stops at the 4:3 edges in widescreen
status: fixed
symptom: at 16:9 a paused race turns sepia in the middle only; the left and right margins keep their colours
state_items: S006
tags: widescreen, pause
created: 2026-12-23
updated: 2026-12-24
---

# 0051 — The pause screen's sepia stops at the 4:3 edges

Seen on 2026-12-23 in an Arcade race on Crash Cove, in v0.3.0 and in main. Pausing recolours the held picture, which the
game reads back at its own 512 columns; the widened margins are left as they were drawn.

## Fixed on 2026-12-24

`ElimBG_SaveScreenshot_Full` (`0x8002459C`) copies the shown picture into a sixteen-colour texture and
`ElimBG_HandleState` draws it back in sepia tiles (`external/ctr-decomp/docs/notes/pause-screen.md`).
`ctr::savePauseBackdrop` tells psxport that this texture is a copy of the picture, so the tiles go on into the margins.
psxport took such a copy up only from the next frame, and refused a tile whose right edge is written as 255 for 256;
it now takes both.

Seen in the Crash Cove race at 16:9: the whole picture is sepia, HUD, map and rank included, from the first paused
picture to the last. 4:3 looks as before. Not looked at: the pause in the adventure hub and in split screen. The sides
stay empty if the picture shape is changed while paused, until the race goes on.
