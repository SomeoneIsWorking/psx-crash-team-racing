---
id: 0047
title: No widescreen or interpolation when the user played it
status: resolved
symptom: the user saw neither widening nor 60 fps interpolation in the player build
state_items: [S006, S007]
tags: [widescreen, interpolation, user-report]
updated: 2026-12-05
created: 2026-12-05
---

# No widescreen or interpolation when the user played it

User, 2026-12-05, Fedora session (device of the play not stated): "I can also just tell you like CTR. c-12 and Toy2 last time I checked had no widening or interpolation work".

`docs/project-state.md` rows S006 and S007 claim partial widescreen and interpolation. The user's play outranks those
measurements: find why the player's build (the launcher's `build/player`, the installed shortcut, the player's own
settings) shows neither, reproduce it as the player starts the game, and fix it; then correct the state rows.

## Transcripts (2026-12-05)
The transcripts hold only the report itself (main PSX session, 2026-12-05); no agent has worked it yet. Stays open.

## Cause (2026-12-05)
The desktop shortcut runs `build/player` without building (`PSXPORT_RUN_BUILT=1`, psxport
`tools/port/launcher.py:build_product`), and `build/player/bin/ctr_port` was last built on 2026-11-15, before the
16:9 margins (`LevelDrawMargins`, `HudAnchor`, 2026-11-17) landed. The player's last run
(`~/.local/state/psxport/ctr/last-run.log`, 2026-11-21) also ended 45 s in, entering adventure mode, on the fault of
issue 0048.

## Shown
HEAD with issue 0048's fix at the player's settings (aspect auto, fps60, ires 0, 4K sink), replaying the user's own
sessions: the plan widens 512 -> 684, both margins are filled on the adventure hub, and 2,269 of 2,410 presents are
composed in-betweens; consecutive presents 2000-2004 each move the idle kart between its logic poses
(`scratch/ws47/interp/seq.png`). `build/player` was rebuilt from that commit, so the shortcut now launches it.

## Cause found (2026-12-05)

`tools/run.py` launched `build/player/ctr_port` while the player build writes `build/player/bin/ctr_port`, so `./run.sh`
built a fresh binary and then ran a stale one from the old layout (dated 2026-11-13, before this title's widescreen
and interpolation work). psxport's `port.launcher.build_product` now returns the program it built and every title's
launcher passes that to `exec_product`; the launcher resolves `build/player/bin/ctr_port`. Open until the
player's next run shows widening and in-betweens.
