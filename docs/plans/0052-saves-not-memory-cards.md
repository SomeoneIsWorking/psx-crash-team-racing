---
id: "0052"
title: Saves instead of memory card screens, with autosave and Continue
status: planned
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
| no card, unformatted, PRESS TO FORMAT, FORMATTING | a real card's states | cannot occur: the card file is always there and formatted |
| MEMORY CARD SLOT 1 IS FULL, delete blocks with the memory card manager | many ghosts: a ghost is two blocks, seven at most | NO ROOM FOR ANOTHER GHOST, delete one |
| THERE IS NO CRASH TEAM RACING DATA ON THIS MEMORY CARD | LOAD with no save | NO SAVED GAMES, or LOAD left out |
| data out of date, errors | a damaged save | SAVE IS DAMAGED |

Autosave: at each return to the Adventure hub, through the game's own save (`RefreshCard_GameProgressAndOptions` and the slot save
action), to psxport's autosave copies.
