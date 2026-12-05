---
id: 0049
title: At 16:9 the adventure hub's relic, key and trophy counters keep their 4:3 places
status: open
symptom: the top counter row sits inside the 4:3 columns while the hub map beside it moves to the screen edge
state_items: [S006]
tags: widescreen, hud, adventure
created: 2026-12-05
---

# At 16:9 the adventure hub's relic, key and trophy counters keep their 4:3 places

## Observed
N. Sanity Beach at aspect auto on a 3840x2160 sink (`scratch/bin/pad_session.pad` replayed on `36d8285`, present
1700): the relic, key and trophy counters along the top lie between columns 483 and 3357, the 4:3 picture's edges,
while the hub map at the bottom right reaches the screen's right edge (`scratch/ws47/fixed/hud1700.png`,
`scratch/ws47/fixed/edges1700.png`).

## Leads
- The row is `UI_RenderFrame_AdvHub` `0x80054298` (our decomp map), which calls three resident text drawers;
  ctr-native's symbol list (GPL, evidence only) names them `UI_DrawNumRelic` `0x80050F18`, `UI_DrawNumKey`
  `0x80050FC4` and `UI_DrawNumTrophy` `0x80051070`. Confirm each in `SCUS_944.26` with the decomp pipeline and add
  them to `external/ctr-decomp/config/symbols/scus_944.26.txt` first.
- The relic, key and trophy icons are 3D instances, so like the wumpa fruit they need a `HudAnchor` group whose
  instance moves with its counter; which instances they are (the driver slots `0x498`/`0x49C` hold the race's rank
  digit and fruit) is not recovered yet.

## Next
Recover the three icon instances' owner, then give the drawers and their instances to `HudAnchor`.
