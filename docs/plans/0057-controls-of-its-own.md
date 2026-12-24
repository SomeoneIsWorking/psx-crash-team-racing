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
