---
id: 55
title: The frame rate dips on a Steam Deck in character selection and races
status: open
symptom: the frame rate drops a lot in the character selection and while racing on a Steam Deck
tags: performance
created: 2026-12-24
updated: 2026-12-26
---

# 0055 — The frame rate dips on a Steam Deck

Player report on Quiver, 2026-12-24, v0.2.1 on a Steam Deck.

Most guest code of a race ran on the interpreter: blocks that branch onto a delay slot were refused by the recompiler
(psxport 0276). On the Ally at 1280x800, 60 fps on, unpaced, logic frames a second:

| | v0.3.3 | with psxport 0276 |
|---|---|---|
| character selection | 185 | 201 |
| race, start | 57 | 67 |
| race, later | 76 | 85 |

The game needs 30. Not measured: the Deck itself, or the Ally held to the Deck's power.

2026-12-25: at 16:9 and 60 fps the world is drawn four times per logic frame (the frame and its margins, the in-between and
its margins). Two costs beside it are gone: the packet pool and draw lists are put back by one copy instead of store by
store, and a HUD model that moves to the picture's edge is drawn again alone, not with every queued model. 400 frames of a
race: 61.5 G instructions before, 60.0 G after.

What is left is spread evenly: guest stores (about 20%), block entry (13%), the recompiled code (18%). Translation does not
show. The next large part would be the in-between's 4:3 pass (about 15%), which its margin pass draws again; it needs every
2D drawer to stand right in the widened pass first.

2026-12-26: `PSXPORT_DEBUG=perf` now measures this title (`MeteredFrame`). Instructions per
logic frame near the start, 16:9 at 60 fps, before and after compiling the store and block-entry paths
into their callers (psxport 0219; two runs each, spread under 2%):

| | before | after |
|---|---|---|
| Crash Cove | 164.8 M | 156.3 M |
| level 0xB | 126.8 M | 121.9 M |

Two players on Crash Cove need 231 M (before). Stores are still about 20%, block entry 13%; less needs the recompiler
to write memory and enter linked blocks itself. The packet pool is not near its end: about half was free with one, two
and four players.
