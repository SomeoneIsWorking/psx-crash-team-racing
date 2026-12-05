---
id: 41
title: The frame loop is not owned
status: resolved
tags: frame,cadence
created: 2026-10-28
updated: 2026-12-05
---

# 0041 — The frame loop is not owned

Status: fixed (2026-11-14). Owner: `game/frame/frame_driver.cpp:FrameDriver::stepFrame`.

## What the code does
Each step dispatches main-loop state 3 `0x8003C58C` (`kGuestMain`) for one field and resumes the owed continuation at the guest's next VSync or budget exit (`dispatchField`).

## Why it matters
The workspace rule (psxport `docs/workspace/WORKSPACE.md`, "Each title owns its frame loop") wants the frame driver to run the guest's per-frame update and draw and decide the cadence, replacing the guest's VSync waits. Until then the loop is on the fallback; it is not yet on `Timing::vsyncFields` either, since every guest VSync is answered with one field whatever its argument.

## What blocks it
The state-3 body is run as guest code up to its waits; the per-frame update and draw it calls are not split out of `0x8003C58C`. Next: decompile `0x8003C58C`'s state-3 arm and drive its update/draw pair natively.
The converted driver counts `Timing::vsyncFields` of the loop's own n at the replaced wait (psxport `docs/presentation.md`, Frame fence and pacing), so an overrunning frame keeps its VBlanks, audio and fields on the guest clock's grid; it is done in that conversion, not as a separate step on the current one-field answer.

## Fix
`FrameDriver::stepFrame` runs one state-3 frame per step: `kFrameLoopResume` to RenderFrame's entry, then the draw to
the frame-timing call, whose override only requests the boundary. `finishStep` delivers fields from host context
while the suffix waits (the VSync ISR cannot run inside an override), each field the guest clock reached
(`Timing::vsyncFields`) with its VBlank callback, then runs the suffix and its DrawOTag, and commits the step's fields.
The Crash Cove replay: 3306 steps, 5799 of 5827 vblanks at 0.5 tick, one stall.

## Resolution
Root cause: each step dispatched `0x8003C58C` for one field and answered every guest VSync with one field. Fixed in
`60dc78b feat(frame): own one state-3 frame per step and replay RenderFrame for 60 fps`: `FrameDriver::stepFrame`
(`game/frame/frame_driver.cpp`) runs one state-3 game frame per step with its draw section split out
(`game/frame/draw_section.*`, `draw_replay.*`). The sections above describe the code before that commit.
