---
id: 59
title: Quick save and quick load
status: done
state_items: S016
created: 2026-12-24
---

# 0059 — Quick save and quick load

psxport `docs/plans/0288-speed-up-and-save-states.md`, this game's part.

- `Runtime::quickSaves()` turns it on: F5 and F9, and a Saves page in the port's menu that also holds the older quick save, the undo and the
  three autosave backups. `Runtime::quickSaveReady` answers with `FrameDriver::atRest`: past the
  boot, with no load, music change or finished disc read waiting.
- `OverlayImageOwner` kept the identities of the overlays it had published; a loaded state replaces every generation, so it now asks the
  Core's image catalogue by place and name.
- Esc in play now stops the game behind the menu (psxport `MenuPause`).

## Seen, 2026-12-24

Hidden runs on the Ally, a time trial on Crash Cove and the logo:

- saved in the race, drove on, loaded: the same clock and place, and the race goes on; the same from the pause menu, from the Saves page and
  from a fresh start of the program while the logo's crate stood on the screen;
- saved and loaded on the main menu;
- saved in the hub, went to a track, loaded: back in the hub, and the kart drives on.
