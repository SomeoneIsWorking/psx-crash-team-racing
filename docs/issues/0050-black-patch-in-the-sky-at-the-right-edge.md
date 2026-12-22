---
id: 0050
title: Black patch in the sky and sea at the right edge in widescreen
status: open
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

A straight edge fits a sky segment or a sky colour fill that the widened view needs and the game does not draw; not
looked into yet. Compare issue 0042, where edge quads of the track were turned away.
