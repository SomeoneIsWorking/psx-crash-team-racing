---
id: 45
title: At 16:9 the margins lose geometry the retail cull leaves out
status: resolved
state_items: S006
tags: widescreen,race,culling
created: 2026-10-29
---

## Observed
With the guest's own cull, geometry outside the 4:3 view frustum is never submitted, so the 16:9 margins show sky or
the clear colour where the scene continues (the banner's right end on the Crash Cove grid, `warp 3`).

## Withdrawn fix
`ViewFrustumOwner` ran the retail frustum builder `0x800430F0` with a full-width view's rect width raised to 684. It
filled the banner, but the race no longer matched 4:3: replaying `replays/gameplay/arcade-crash-cove-drive.pad`
(fps60=0, unpaced, paused and stepped to each field), the 16:9 race clock read 448 against 416 at field 5,400 and
10,048 against 10,016 at 6,000, and every driver position differed by 6,940. With the builder at retail width the
clocks and all eight driver positions are equal at 5,400, 6,000, 6,500 and 6,940
(`scratch/review-fixes/race_state.py`). The owner is removed.

## Proper fix
Draw margin-only geometry from a list beside retail's: run the cull at retail width for the guest, and submit what a
684-wide frustum adds as host-side primitives that write no guest memory and spend no guest time.

## 2026-11-17
The per-quad reject is owned (issue 0042); what still bounds the margins is the retail frustum's block lists, which
the wide redraw reuses. On the Crash Cove replay the margins fill at fields 5,700-5,998.

## Transcripts (2026-12-05)
The transcripts show the filing with the withdrawn `ViewFrustumOwner` (`a44fd44` on main, reported as `e831fc0` before a history rewrite, 2026-10-29) and no later agent claim
that the host-side margin list was built. The user reported on 2026-12-05 that CTR showed no widening when played
(CTR, C-12 and Toy Story 2 had no widening or interpolation when last played; issue 0047).
Stays open.

## 2026-12-23
Cortex Castle (`warp 10`), the first corner about three seconds into the race: a piece of the castle wall is missing
in the right margin and the sky shows through it as a plain pink patch.

## 2026-12-25
Two people, one view above the other: `LevelDrawMargins` now owns overlay 227's `DrawLevelOvr2P` too, and the margins of both views fill in Crash Cove and
Coco Park. What the block lists leave out is the same as with one view: near a wall a black or sky-coloured corner shows for a moment
(Crash Cove, the bend after the start). Three and four views keep their 4:3 quarters, with black beside them.

## Fixed 2026-12-25
Cause: only the level's and the sky's draw had a wide run, and it took retail's block lists; objects, tyres, shadows, particles and
weather had none. `ViewMargins` (`game/video/view_margins.*`) replaces `LevelDrawMargins`: the whole stretch of
`MainFrame_RenderFrame` that draws the world, from the frustum's build on, runs once in a sandbox with the views as wide as the
picture, and what only that run drew goes into retail's place in the order as packets seen in the margins alone. Retail's own run,
its lists, time and memory are as before. One view or two; three and four keep their 4:3 quarters.
