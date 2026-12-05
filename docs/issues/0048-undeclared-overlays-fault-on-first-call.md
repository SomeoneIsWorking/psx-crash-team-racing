---
id: 0048
title: Seven of the thirteen code overlays are undeclared and fault on their first call
status: resolved
symptom: the player's run stopped at frame 1480 with "host dispatch to 0x800AF7F0 FAILED (ambiguous code-image identity)"
state_items: [S008, S009]
tags: overlays, execution, user-report
created: 2026-12-05
---

# Seven of the thirteen code overlays are undeclared and fault on their first call

## Observed
The player's last run (`~/.local/state/psxport/ctr/last-run.log`, 2026-11-21, desktop shortcut) went through the
menus to a load and stopped:

    [native-dispatch:error] guest address 0x800AF7F0 resolves to zero or multiple active code images; image identity lookup: claimed by none
    [ctr-frame:error] retail execution left frame 1480 at 0x800AF7F0 with fault: ambiguous code-image identity

The run's pad input is `scratch/bin/pad_session.pad`.

## Cause
`titles/ctr/overlays.json` declared BF0225, 0226, 0229, 0230, 0231 and 0233 only. `OverlayImageOwner` publishes an
image only for a declared entry, so BF0221-0224 (end-of-race menus), BF0227-0228 (2P and 3P level draws) and
BF0232 (adventure) load with no code-image identity and the first call into one is refused. `0x800AF7F0` is
`0x800AB9F0 + 0x3E00`, inside BF0232.

## Reproduced
HEAD `4953a00` with the old manifest, `scratch/bin/pad_session.1.pad` (the user's earlier session, recorded against a
blank card) replayed hidden at ires 0, fps60, aspect auto, 4K sink: `BF0232` loads with no `authenticated` line and
frame 1495 faults at `0x800AF7F0`, exit 139 (`scratch/ws47/rebuild2/run.log`).

## Fix
`titles/ctr/overlays.json` declares all thirteen entries, 221-233, each read from the verified archive's index with
the extractor's own index reader and FNV-64 (`scratch/ws47/entries.py`); the six existing entries came out identical
and the new byte sizes equal the decomp's table (`external/ctr-decomp/docs/images.md`).

## Shown
The same input on the fixed build: `authenticated BF0232 read at LBA 53822 -> 0x800AB9F0 (40068 exact bytes)`, the
garage name entry, the loading flag and N. Sanity Beach with Aku Aku, both 16:9 margins filled, to field 2,200 and
2,410 with `faults=0` (`scratch/ws47/fixed/sheet.png`, `scratch/ws47/fixed/edges1700.png`). Entries 221-224, 227 and
228 are declared by the same rule and were not reached in this pass.
