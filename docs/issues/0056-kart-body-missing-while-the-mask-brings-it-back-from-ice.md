---
id: 56
title: The kart's body is missing while the mask brings it back from Blizzard Bluff's ice
status: resolved
symptom: after a fall on the ice only the wheels and the exhaust hang in the air until the kart is nearly down
state_items: [S005]
tags: rendering
created: 2026-12-25
updated: 2026-12-25
---

# 0056 — The kart's body is missing while the mask brings it back from the ice

The ice mirrors a kart at a plane, by a flag on its model that the kart's collision sets and clears. While the mask lowers
the kart its collision rests (`VehStuckProc_RevEngine_Init` `0x80067F4C`), so the flag stays and everything above the ice's
plane is cut away at the start line. The original does the same (seen at 4:3 with in-betweens off).

`MaskDrop` (`game/video/mask_drop.*`) clears the flag there; the collision sets it again once the kart is down.
