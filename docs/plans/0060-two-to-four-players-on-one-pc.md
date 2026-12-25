---
id: "0060"
title: Two to four players on one PC
status: in-progress
state_items: S017
created: 2026-12-25
---

# 0060 — Two to four players on one PC

psxport issue 0255, this game's part.

- `Runtime::padPorts()` is 4. Player 2 sits on port 2; with a third or fourth controller all of them sit on a multitap in
  port 1. `0x80025410` reads two ports of one pad, or one port of four when the first buffer's ID is 0x80, and the main
  menu offers the matches there are controllers for.
- A controller joins with its first press of a button: the first one with the keyboard as player 1, each further one as
  the next player.
- `DriveKeys::buttons` makes the Drive and Brake actions the game's buttons for every player: a controller's left trigger
  is Brake, which reaches the pad as a stick press the game never reads.
- `Keyboard plays with` in Controls (`PSXPORT_CTR_KEYBOARD_PLAYER`): with "Nobody" the keyboard is player 1 alone and the
  controllers are players 2 to 4.
