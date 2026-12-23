---
id: 0054
title: A debug warp out of the hub while Aku Aku is talking ends in a fault
status: closed
symptom: "UNMAPPED RAM read16 @ 0x3C100144, guest pc 0x800B4470, right after a race loads from the hub"
state_items: S008
tags: debug, warp, adventure
created: 2026-12-23
updated: 2026-12-23
---

# 0054 — A debug warp during a hub hint faults

The main loop calls `AH_MaskHint_Update` `0x800B4470` in overlay 232 while the hint flag `[gp+0x91C]` is set. A race
load puts overlay 231 there, so a load that starts during a hint runs other code at that address.

## The loads that seemed to start by themselves

`warp 19` from a track of another hub left the kart off the map: `VehBirth_TeleportSelf` looks for the warp pad of the
level the kart comes from, and that hub has none. The kart fell from y 31000 to y -35000 in about 28 seconds, frozen by the
welcome hint. There a warp pad's squared distance passes 2^31, reads as negative and is below the trigger distance, so the
pad took the kart and loaded its track while the hint was still up.

## Can a player meet it?

No. A first visit, a gem cup, Slide Coliseum and Turbo Track load without waiting for a hint (`AH_WarpPad_ThTick`; the
other pads wait), so a kart that slid onto an open pad during a hint would fault, in retail too: the main loop, the pad and
the load are the game's own code. But the kart cannot get there:

- A hint stops the kart where it is. Measured in the cup room by driving at full speed past a locked cup towards an open
  one: 13,367 speed units before the hint, 0 at the next sample, no more than 20 units past the hint's radius. In the air it
  stops too and only falls.
- So the hint would have to start within 192 units of an open pad. Over the pads, garages and doors of the five hubs, the
  nearest pair is Slide Coliseum and Turbo Track, 1,318 units apart; the hint of the one starts at 768. The next are the
  gem cups, 1,402 or more apart, also at 768.

## Fix

At the debug warp (`LevelWarp`), the only way in. It is refused while a hint is up, and a hub warp starts the kart in front of
the hub's boss garage (the game's own `SPAWN_AT_BOSS` bit of game mode 2) instead of at a pad the hub may not have.

Shown 2026-12-23, warps from Hot Air Skyway (0x07) to the hubs 0x19, 0x1A, 0x1C and 0x1D: the kart stands on
the ground and drives, the warp during the welcome hint is refused, and after it a race loads. Hub 0x1B was not tried.
