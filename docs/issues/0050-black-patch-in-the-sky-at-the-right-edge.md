---
id: 0050
title: Black patch in the sky and sea at the right edge in widescreen
status: resolved
symptom: at 16:9 on Crash Cove a black rectangle with a paler band above it stands in the sky and sea behind the minimap
state_items: S006
tags: widescreen, sky
created: 2026-12-23
updated: 2026-12-23
---

# 0050 — Black patch in the sky and sea at the right edge

Seen while playing the v0.3.0 Windows package (2026-12-23), and in the pictures of v0.2.1, so it is not new. An Arcade
race on Crash Cove (`warp 3`), from the start line on: the sky and sea stop about 100 columns (of 1280) short of the
right edge, in a straight, slightly tilted line. Past it the upper sky is one pale colour and the sea is black. The
picture is whole left of the line.

## Cause

`DrawSky_Full` (0x80069BB0) turns away each triangle that lies wholly outside the view's packed window, 0 to 511, as the
track's draw did in issue 0042. The sky's triangles are large, so one that starts just past column 511 leaves a wide hole.

## Fix (2026-12-23)

`LevelDrawMargins::drawSky` draws the sky as the track is drawn: retail's own call, then the same call again in a
`GuestRedraw` over the drawn columns, whose extra triangles become host packets. The sky takes the frame's OFX rather
than its own, so the redraw moves it by the margin. On the Crash Cove grid the sky and sea now reach the edge, where the
v0.3.0 build shows the patch at the same place. The 2P-4P views are not covered, as in issue 0042.
