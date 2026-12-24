---
id: 58
title: The game's prompts show the set buttons
status: done
state_items: S015
created: 2026-12-24
---

# 0058 — The game's prompts show the set buttons

psxport plan 0282, step 7: every button the game draws or names is the one that is set.

- `ctr::ui::PromptIcons` names the font's button pictures to psxport's prompt drawing, which shows the key or the button of the pad in use.
- `ctr::ui::PromptWords` writes the key's name into the hub hints that name a button ("press the R1 button"), and follows a change.

A PlayStation pad keeps the game's pictures. A touch screen shows the keyboard's keys until psxport has pictures of the touch buttons.

## Seen, 2026-12-24

Hidden run on the Ally in the hub, every mask hint unlocked in memory: the hang time and power sliding hints name Space, the turbo boost hint
Left Shift and the brake slide hint S; on the controller the brake slide hint names LT. The Controls page shows a changed Back key at once.

Not seen: the triangle picture that leaves a mask hint during play, and a PlayStation pad.
