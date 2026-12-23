---
id: 0053
title: Plain blocks of colour in the sky at both edges on Papu's Pyramid
status: resolved
symptom: at 16:9 the sky's gradient covers the middle 512 columns; the margins above the horizon are one flat colour with straight edges
state_items: S006
tags: widescreen, sky
created: 2026-12-23
updated: 2026-12-23
---

# 0053 — Plain blocks of colour in the sky

Seen on 2026-12-23 in Arcade races, 16:9, first seconds of the race: `warp 5` (Papu's Pyramid) has a straight upright
edge at the 4:3 columns, with one flat colour beyond it.

## Cause
`CAM_SkyboxGlow` `0x800175CC` draws the level's three gradient bands (level `+0x48`, drawn when config flag 1 is set)
behind the sky model, from column 0 to the view's width. The margins showed the clear colour alone.

## Fix
`SkyGlowMargins`: retail's call, then each band continued along its own two lines into both margins, with band 0's fill
above it, as host packets in the call's bucket. Guest memory is unchanged, and at 4:3 the call is retail's alone.

## Seen
Same spot before and after at 16:9 on Papu's Pyramid: the blocks are gone and no seam shows at the 4:3 columns. 4:3
pictures of tracks 5 and 10 and the hub look the same before and after; the bytes were not compared, and the views for
two to four players were not looked at.

Cortex Castle (`warp 10`) was filed here too. Its sky looks the same in both builds; the plain pink patch beside its
first corner is a wall missing from the margin, which is issue 0045.
