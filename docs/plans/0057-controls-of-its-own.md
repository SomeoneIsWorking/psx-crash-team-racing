---
id: 57
title: Controls of its own for keyboard, controller and touch
status: done
state_items: S015
created: 2026-12-24
---

# 0057 — Controls of its own for keyboard, controller and touch

Crash Team Racing's part of psxport `docs/plans/0282-keyboard-and-mouse-play.md`, where the user's decisions are. The page with the
reasons: `docs/controls.md`.

- `game/input/controls.*`: the actions, their keys and buttons, and the touch layout.
- `ctr::input::DriveKeys`, in the same files: the gas and brake keys, which are up and down in menus.

## Seen, 2026-12-24

Hidden runs on the Ally at 2400x1080: the menus, an arcade race on Crash Cove and an adventure hub.

- W and S move through the main menu and the pause menu; Enter chooses. In the race W drives, Space with D slides and fills the boost bar,
  Left Shift then boosts, P pauses.
- W still held when the race was paused moved nothing in the pause menu.
- The right trigger drives and the left one reverses.
- Touch: Drive stays lit after a tap and the kart drives on, the stick steers, Hop is held at the same time.

Not seen: a phone, throwing an item ahead or behind by its own key, a whole race.

## Fewer touch buttons, 2026-12-24

The user found the touch layout too full, and arrows read as camera buttons. Around the thumb now: Drive, Brake, Hop, Slide Boost and Use
Item. Confirm and Back come up in the places of Drive and Brake while no kart is driven, Skip while the mask talks (`touchButtonsShown`); Map
and Look Behind are off until the player adds them. The buttons stand in the margin of a wide phone, the map and the other gauges stay at
their 4:3 place while they show, and the clock keeps the top left corner (`HudRow::Top`). Seen at 2400x1080 in menus, a time trial and its
pause menu.

The Controls page has no row for the d-pad's up and down, which read "None" under the keyboard; the longest values now fit beside their arrows.
