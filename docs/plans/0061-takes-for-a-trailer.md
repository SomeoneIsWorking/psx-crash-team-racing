---
id: "0061"
title: Takes for a trailer
status: done
created: 2026-12-25
---

# 0061 — Takes for a trailer

The CTR part of psxport plan 0294: the takes only. Music, cut, captions, end card and upload are psxport's.

`tools/trailer.py` films every take again with one command (its docstring has the use), through psxport's `tools/port/film.py`:

    python3 coord/ally.py run psx-crash-team-racing --minutes 60 -- python3 tools/trailer.py

- **A moment** is a race started from the main menu and warped to its track, saved as a state. A take loads its moment.
- **The karts are driven** through each person's own controller: an autopilot follows the level's own path, or the nearest kart in a battle, and
  backs off when it stands against a wall. The second take of a pair gets the first one's presses again.
- 4:3 and 60 fps off are read when a game starts, so they get a run of their own over the states the plain run saved. The 30 fps take is
  filmed at 30 and the three times faster one at 90, then put at 60.
- People playing together is the main take: four in a race and in a battle, two in the arcade race among the computer's karts.

## What was filmed (2026-12-25)

Twenty takes at 1920x1080 in `scratch/film/takes/`, all looked at as contact sheets. The game is interpolated: in the takes with a moving camera
the picture moves on every one of the 60 (`film_motion.py`), and on every second one in `fps-30`.

| take | useful pictures | |
|---|---|---|
| `four-park` | 0-105, 140-600 | the main take: four people on Coco Park |
| `four-battle` | 120-600 | the battle in Nitro Court |
| `four-cove`, `four-temple` | 0-530; 240-600 | in the temple a dark ramp fills player 1's view before that |
| `two-park` | 0-170, 250-530 | two people among the computer's karts, each view 16:9 |
| `two-cove` | 420-600 | player 1 stands at a rock before that |
| `wide-park`, `wide-park-4x3` | 30-240 | in step to a game frame |
| `wide-temple`, `wide-temple-4x3` | 0-130 | the two drive apart after that |
| `fps-60`, `fps-30` | 60-230 | |
| `sharp`, `sharp-native` | 0-420 | Hot Air Skyway |
| `speed-3x`, `quick`, `menu`, `touch` | 0-200; 0-200 and 330-540; all; 20-420 | the load in `quick` is at 330 |
| `end-park`, `end-skyway` | 30-230; all | |

What is left out of these ranges is mostly issue 0045: for a moment a plain sky-coloured or black corner at the edge of a 16:9 picture.
Three and four people see 4:3 quarters between black bars.

`tools/trailer.py` steered the player by scripted button presses and was removed on 2026-12-30: nothing simulates a press (psxport issue
0326). The next takes come from the title's own demos and from commands. What follows is how the first ones were made.
