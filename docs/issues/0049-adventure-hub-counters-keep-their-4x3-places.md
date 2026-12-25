---
id: 0049
title: At 16:9 the adventure hub's relic, key and trophy counters keep their 4:3 places
status: resolved
symptom: the top counter row sits inside the 4:3 columns while the hub map beside it moves to the screen edge
state_items: [S006]
tags: widescreen, hud, adventure
created: 2026-12-05
updated: 2026-12-25
---

# At 16:9 the adventure hub's relic, key and trophy counters keep their 4:3 places

## Observed
N. Sanity Beach at aspect auto on a 3840x2160 sink (`scratch/bin/pad_session.pad` replayed on `36d8285`, present
1700): the relic, key and trophy counters along the top lie between columns 483 and 3357, the 4:3 picture's edges,
while the hub map at the bottom right reaches the screen's right edge (`scratch/ws47/fixed/hud1700.png`,
`scratch/ws47/fixed/edges1700.png`).

## Cause
`UI_RenderFrame_AdvHub` `0x80054298` draws the counts with `UI_DrawNumRelic` `0x80050F18`, `UI_DrawNumKey`
`0x80050FC4` and `UI_DrawNumTrophy` `0x80051070` (its only callers, confirmed in `SCUS_944.26`), and `HudAnchor` bound
only the race HUD's drawers. The icons beside them are the reward instances `UI_INSTANCE_InitAll` `0x8004CEC4` births
in a hub (mode bit `0x100000`) with models `0x61`, `0x63`, `0x62` and tick `UI_ThTick_Reward` `0x8004C850`, keeping no
pointer to them; the decomp map and `docs/structures.md` now carry these names and fields.

## Fix
`HudAnchor` binds the three drawers as groups `Relic`, `Key` and `Trophy`; each count's packets go to the edge they
sit on, and `RenderBucket_Execute` moves the instance whose model is the tracker's static model (`+0x2160`) and whose
thread (`+0x6C`) ticks with `UI_ThTick_Reward` (`+0x2C`) by the same columns.

## Shown
Race replay, `warp 19` (adventure hub 0x1A) armed at race frame 400, present at hub frame 150, ires 0, fps60, sink
3840x2160, unpaced (`scratch/ctr49/hubshot.py`). At 16:9 the relic count and icon sit at the left edge and the key
and trophy counts with their icons move right by the margin (`scratch/ctr49/top_before_after_169.png`, before above,
after below); two 16:9 runs of the new build are identical, and its 4:3 presents are byte-identical to the build
before across two runs of each (`scratch/ctr49/top_43_after.png`).

## 2026-12-23: the key counter stays in the centre
At 4:3 the key spans the centre column and its number stands right of it (the pair covers about 47-59 % of the width),
so the number alone counted as a right-hand element and took the key with it. psxport plan 0270 keeps an element across
the centre in the centre, so `HudAnchor` no longer moves the key and its number. Seen at 16:9: relic at the left edge,
key in the centre, trophy at the right edge; 4:3 looks the same as before.

## 2026-12-25: crystal challenges, battles and two players
The crystal challenge's clock and crystal count and a battle's life counters stood at their 4:3 places: `HudAnchor` now has
`UI_DrawLimitClock`, `UI_DrawNumCrystal` and `UI_DrawBattleScores`. With two players the wumpa fruit was missing beside its
count: it is drawn once into a texture that `UI_RenderFrame_Wumpa3D_2P3P4P` `0x8005465C` shows as a quad per player, and
moving the model took it out of the texture. Now the quads move and the model stays.
