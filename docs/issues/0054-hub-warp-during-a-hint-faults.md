---
id: 0054
title: A debug warp out of the hub while Aku Aku is talking ends in a fault
status: open
symptom: "UNMAPPED RAM read16 @ 0x3C100144, guest pc 0x800B4470, right after a race loads from the hub"
state_items: S008
tags: debug, warp, adventure
created: 2026-12-23
updated: 2026-12-23
---

# 0054 — A debug warp during a hub hint faults

The main loop calls `AH_MaskHint_Update` `0x800B4470` in overlay 232 while the hint flag `[gp+0x91C]` is set. A race
load replaces overlay 232 with 231, so a load that starts during a hint runs other code at that address.

Seen four times, always in a hub reached with `warp 19` from an Arcade race on a track of another hub (the kart then
stands off the map, over black ground): twice when `warp 5` was sent during the
welcome hint, and twice about 30 seconds after arriving, when the game itself loaded a race with the hint still up (what
asked for that load was not traced). A new adventure started from the menu does not show it: the hint ends by itself,
and `warp 5`, `warp 19` and `warp 3` after it all work.

Next: refuse a warp while the flag is set, and trace the load the game asked for by itself.
