---
id: 55
title: The frame rate dips on a Steam Deck in character selection and races
status: open
symptom: the frame rate drops a lot in the character selection and while racing on a Steam Deck
tags: performance
created: 2026-12-24
updated: 2026-12-24
---

# 0055 — The frame rate dips on a Steam Deck

Player report on Quiver, 2026-12-24, v0.2.1 on a Steam Deck.

Most guest code of a race ran on the interpreter: blocks that branch onto a delay slot were refused by the recompiler
(psxport 0276). On the Ally at 1280x800, 60 fps on, unpaced, logic frames a second:

| | v0.3.3 | with psxport 0276 |
|---|---|---|
| character selection | 185 | 201 |
| race, start | 57 | 67 |
| race, later | 76 | 85 |

The game needs 30. Not measured: the Deck itself, or the Ally held to the Deck's power. What is left is mostly guest
stores (about 20%), and blocks translated again after their code was replaced (137,000 translations over a race).
