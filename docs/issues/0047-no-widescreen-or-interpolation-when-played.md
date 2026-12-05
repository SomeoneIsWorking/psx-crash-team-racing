---
id: 0047
title: No widescreen or interpolation when the user played it
status: open
symptom: the user saw neither widening nor 60 fps interpolation in the player build
state_items: [S006, S007]
tags: [widescreen, interpolation, user-report]
created: 2026-12-05
---

# No widescreen or interpolation when the user played it

User, 2026-12-05, Fedora session (device of the play not stated): "I can also just tell you like CTR. c-12 and Toy2 last time I checked had no widening or interpolation work".

`docs/project-state.md` rows S006 and S007 claim partial widescreen and interpolation. The user's play outranks those
measurements: find why the player's build (the launcher's `build/player`, the installed shortcut, the player's own
settings) shows neither, reproduce it as the player starts the game, and fix it; then correct the state rows.

## Transcripts (2026-12-05)
The transcripts hold only the report itself (main PSX session, 2026-12-05); no agent has worked it yet. Stays open.
