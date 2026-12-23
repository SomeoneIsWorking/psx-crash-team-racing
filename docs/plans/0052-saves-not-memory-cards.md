---
id: "0052"
title: Saves instead of memory card screens, with autosave and Continue
status: done
state_items: S013
created: 2026-12-23
---

# 0052 — Saves instead of memory card screens, with autosave and Continue

psxport plan 0245 for Crash Team Racing: no screen talks about a memory card. The workspace scope also asks for an autosave
in a slot of its own and a selected Continue at the head of the title menu, since the game saves only by hand. The screens
below are read from the game's text ids (`external/ctr-native/include/namespace_Lng.h`) and their use in
`SelectProfile.c`, `RefreshCard.c` and `MM_TrackSelect.c`; confirm each against the disc's text when it is changed.

| screen | how the player reaches it | what it becomes |
|---|---|---|
| CHECKING... | Adventure NEW and LOAD, the save page, the ghost page | not shown; the answer is there at once |
| SAVE GAME, CHOOSE A MEMORY CARD SLOT TO SAVE TO; LOAD GAME, CHOOSE A GAME TO LOAD | Adventure's hub save screen, LOAD | the list of saves with their dates, the autosave marked |
| SAVE GHOST, LOAD GHOST, DELETE GHOST | after a time trial, track select | stay, worded as a list of ghosts |
| INSERT ANY MEMORY CARD WITH GHOST DATA | track select in Time Trial | not shown; the ghosts there are listed |
| overwrite question | a used slot | stays |
| SAVING TO MEMORY CARD... DO NOT REMOVE THE MEMORY CARD! | saving | SAVING |
| SAVE COMPLETED | after saving | goes on by itself |
| no card, unformatted, PRESS TO FORMAT, FORMATTING | a real card's states | cannot occur: the card file is always there and formatted; worded as saved games that cannot be opened or read |
| MEMORY CARD SLOT 1 IS FULL, delete blocks with the memory card manager | many ghosts: a ghost is two blocks, seven at most | NO ROOM FOR ANOTHER GHOST, delete one |
| THERE IS NO CRASH TEAM RACING DATA ON THIS MEMORY CARD | LOAD with no save | NO SAVED GAMES, or LOAD left out |
| data out of date, errors | a damaged save | SAVE IS DAMAGED |

Autosave: at each return to the Adventure hub, the whole save file with the adventure being played goes to psxport's
autosave copies, never to the card. The hub's own save screen stays the way to save by hand.

## Built

`game/save/` (codemap), over the game's own save lists; the facts are in `external/ctr-decomp/docs/saves.md`.

- The words are changed in the loaded language file. The messages of checking, loading and formatting say nothing; the
  answer is there within a few frames.
- LOAD GAME lists the four places of the card file and the autosave copies as one list, newest first, four at a time,
  each with its hub and the time it was written (AUTO for an autosave). The game keeps no time in a save; it goes in three
  bytes of an adventure that no code reads, so the file keeps its format and a save without it still loads, listed last.
- NEW takes the first free place by itself; with all four taken the game's list and its overwrite question come up.
- CONTINUE is the main menu's first, selected row while a save exists and loads the newest.
- An adventure loaded from an autosave has no place, so its first save by hand asks before it replaces another game.
- SAVE COMPLETED leaves after 20 frames.

Kept as the game has it: the delete list (it does not ask), SAVE YOUR CUP PROGRESS? YES / NO.

## Shown in the running port

Seen on 2026-12-23, played hidden through the debug server at 16:9 with the in-betweens on, on a player's card made by an
earlier build and on an empty one. Trophies were written into memory to tell saves apart, and the hub's save screen and
the ghost save list were opened by calling the game's own `RECTMENU_Show`, not by driving there.

| screen | seen |
|---|---|
| Main menu | no CONTINUE without a save; CONTINUE first and selected with one |
| LOAD with no save | NO SAVED GAMES |
| NEW | name, SAVING..., SAVE COMPLETED, hub; no place to choose. With four places taken: the list, then OVERWRITE? |
| Hub arrival | the autosave icon; again when a trophy is won |
| Hub save screen | LOAD (8 saves, scrolled), SAVE to a free place, over its own place, over another game (asks), DELETE |
| Time Trial | LOAD GHOST with none, SAVE GHOST |
| Round trip | an autosave with two trophies, the game closed and started, CONTINUE: the hub with two trophies |
| Earlier player's save | listed without a time, and loads |
| A damaged save | no CONTINUE; LOAD says ERROR: SAVING OR LOADING DID NOT WORK. With autosaves there, CONTINUE is the way in; LOAD still shows the error |
| The messages a card file cannot cause (not opened, not read, no room, deleting) | drawn by the game from the changed words, put on screen through its message table |

Not seen: saving a real ghost or a high score, the cup question, a full card.
