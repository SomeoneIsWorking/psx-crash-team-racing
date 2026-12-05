# Project state

Epic intent lives in `docs/project-goals.md`, migration order in `docs/migration.md`, ownership in
`docs/codemap.md`, per-step reverse-engineering status, the symbol map and RE notes in the decomp `external/ctr-decomp` (ours, MIT; split verified against the retail files), and atomic work in
`docs/issues/`. The comparison baseline is the North American retail game under an accurate vanilla
PlayStation emulator; every row below is a user-visible delta from it.

| ID | Capability | State | Evidence or gap |
|---|---|---|---|
| S001 | USA disc and `SCUS_944.26` reproducibly identified and provisioned | verified | `SYSTEM.CNF` selects `SCUS_944.26`, LBA 24, 516,096 bytes, SHA-256 `7b4aac0b…efb838`, load `0x80010000`, text `[0x80010000,0x8008D800)`; `tools/provision.py` extracts transactionally and refuses a mutated image |
| S002 | Independent CPU execution establishes deterministic retail boot boundaries | verified | Beetle/Mednafen CPU reached InitHeap after 92,378 instructions, agreeing 7/7 with an independent crt0 decoder |
| S003 | Preserved evidence reaches the current resident and live execution frontiers | partial | comparison reached pre-instruction `0x800772E0` 34/34 fields (forced 33/34 negative), tracked as steps CTR-01..CTR-04 and CTR-JIT-* in `external/ctr-decomp/docs/re-frontier.md`; issue 0023 is the live boundary and must be reproduced through Lightrec |
| S004 | Projection and primitive-producer source boundaries grounded in the executable | partial | libgte leaves `SetGeomScreen [0x8007781C,0x80077828)`, `SetGeomOffset [0x8007782C,0x80077844)`, publication `[0x80042910,0x80042974)`, lens-flare producer `[0x80024C4C,0x80025138)` (frontier step CTR-05); the ten submitters' packet-build step and the bounding 2D layers are still retail code |
| S005 | Frames produced by a game-state native renderer | missing | no native camera/object producer set, render queue, ordering/depth owner, or renderer; the run faults at `0x8006C0FC` in field 29,033 (issue 0024), so the only 3D content reached is the attract sequence |
| S006 | Native camera and projection support true widescreen | partial | MEASURED 2026-10-29, `warp 3` at 16:9: the canvas widens 512 -> 684 with the guest's own `H` (Hor+: the centre 512 columns match 4:3) and the cull stays retail's, so the `arcade-crash-cove-drive.pad` race state at 16:9 matches 4:3 (race clock and all eight driver positions equal at fields 5,400-6,940). MEASURED 2026-11-17, the same replay at 16:9: overlay 226's 1P level draw (`LevelDrawMargins`) fills both margins with wall and road where they were sky, black or sawtooth, over consecutive presents, and the race HUD (`HudAnchor`) sits at the screen's edges; the race clock and all eight driver positions at field 6,000 equal 4:3's, and 4:3 presents are byte-identical to the build before, and the whole of RAM at field 6,000 is identical at 16:9 and 4:3: the margin polygons are host packets from a sandboxed second run of the draw (`scratch/ws-pass/race-new4-169/margins.png`). `warp` to tracks 0x00 and 0x0A at 16:9 shows both margins filled over eight consecutive presents (`scratch/ws-pass/tour2/0x00_margins.png`, `scratch/ws-pass/tour3/0x0A_margins.png`). Gaps also: on track 0x05 the sky gradient stops at retail's columns and the margins above the horizon are a flat fill (issue 0032). Gaps: geometry the retail frustum leaves out of the draw's lists (issue 0045) and the 2P-4P level draws (overlays 227-229). MEASURED 2026-11-17: the loading and main-menu flag (`RaceFlagDraw`, issue 0043) has no sawtooth edge and reaches both margins wherever its end lies wholly outside retail's 512 columns; while the menu flag's waving end crosses column 512 the margin past it stays black |
| S007 | Native camera and object transforms interpolated for presentation | partial | MEASURED 2026-11-14, Crash Cove replay, 8x, 4K sink: replay interpolation (`game/frame/draw_replay.*`) shows 2865 composed in-betweens over 2898 replayed intervals, halfway by crop, RAM identical with fps60 on and off; the loading screen and upload-baking records are still held (issue 0044) |
| S008 | Default product reaches sustained playable gameplay with input and audio | partial | MEASURED 2026-10-09: title Start, Arcade, Single, 1P, Easy, Crash, Crash Cove loads a race (issues 0035, 0036) and the kart accelerates and steers under pad input; `replays/gameplay/arcade-crash-cove-drive.pad` replays to the same kart position (x=-8261.29 y=32.07 z=-5587.13) across runs. Gaps: audio unverified (all runs `PSXPORT_NOAUDIO=1`), one track and character, no lap completed. The game steps at retail cadence (two fields per game frame, dt 33-34) since issue 0037. MEASURED 2026-10-16, RESTRUCTURE §6 real-window play check (visible vsynced window, player environment, `scratch/play-check/play.py`): the replay's first 5,660 fields reach the Crash Cove race, `warp 6` loads Roo's Tubes, 75 s held; whole run 10,175 present intervals, 7 missed (0.07%), longest miss run 1, audio reprimes 0 drops 0; after the warp 0 missed in about 4,500 intervals; the race clock advances in real time |
| S009 | Native/Lightrec product reaches the preserved frontier without an interpreter mode or generated code | verified | MEASURED 2026-10-08: with BF0229/BF0230/BF0231 measured and the issue 0033 fixes, boot loads every overlay, presents frames (`frame` > 0) and reaches the intro, demo races and main menu. MEASURED 2026-12-05: all thirteen code overlays (BF0221-BF0233) are declared; adventure mode's BF0232 loads and N. Sanity Beach runs (issue 0048). |
| S010 | Frame/service suspension uses explicit typed executor exits | partial | `frame_driver.cpp` requests `FrameBoundary` and returns normally; asset-free focused coverage preserves reason, PC, cycles, detail, and refuses a zero-cycle host loop; real-game nested and repeated exits beyond the `0x8006AA80` fault are unproven ; the retail vblank callback now runs once per field from the guest's own ISR, delivered at the field seam by `FrameCallbackOwner::deliverField` (issue 0037) |
| S011 | Load operations complete without loading-only waits or presentation | partial | censused one load: character select to race reads overlays BF0226 and BF0231 over the menu's BF0229/BF0230 in one burst of instant CD reads; its loading screen presentation and the other load kinds are not censused. Start skips, MEASURED 2026-11-17 (cold boot, Start pulsed): the "SCEA presents" voice clip ends on Start or Cross through `CDSYS_XAPauseRequest` (`StartupAudioWait`), about 60 fields after the press instead of about 360, and the main menu comes at field 615 instead of 930 (`scratch/ws-pass/skip1/sheet.png`); the Oxide intro takes retail's own Start skip; Start or Cross on the Naughty Dog crate takes retail's crate skip without its 5.8 s gate, and the main menu comes at field 200 (`CrateLogoSkip`, `scratch/ws-pass/crate2/sheet.png`); the copyright card shows for under 30 fields while the boot loads |
| S012 | CTR picture is the guest's GP0 work replayed on the Record path, oracle-exact at 4:3 | partial | MEASURED 2026-10-08, 1x 4:3 through intro, demo races and menu: 21,202 present lines at fps60 off and 27,549 at fps60 on, 0 mismatched in both. The 170 earlier mismatches were textured draws sampling VRAM written since gpu.c's texture cache was invalidated (screen-feedback effects); the tap now records such a primitive as the device's pixels (issue 0034). Shots in `scratch/record/`. MEASURED 2026-10-09 over the player race replay (cold boot to 6,916 fields, race at the end): 13,496 present lines at fps60 off and 13,487 at fps60 on, 0 mismatched in both (`composed=0`: CTR declares no interpolation); one 3x shot (`ires=3`) of the race is clean. |

Current focus: S009 — MEASURED 2026-10-04: `0x200` is I_STAT bit 9, the SPU line (`IRQ_BIT_SPU`), not
the DMA line (bit 3), and "no SysEnq element claimed it" was a diagnostic, not the stall: the guest's
one element declines it and its custom exception exit services it (the guest acks I_STAT 0x5FF at
`0x80077358`). The stall was state zero's CD-XA wait at `0x8003C94C` on the guest's playback-state word
`[0x8008D708]`, which only the guest's own libcd callbacks move: the CD data-ready reached libcd's SYNC
slot `0x8008C41C` (`0x8001C7A4`, code 2) instead of its DATA-READY slot `0x8008C420` (`0x8001C7FC`,
code 1), and the controller skipped the XA audio sectors. The slot declaration is fixed. The wait on `[0x8008D708]` is fixed (issue 0033: a filter-rejected XA sector is dropped as on Beetle, the
CD callback runs in the BIOS handler context, the SPU DMA callback is registered). The overlays are measured and CTR now presents.
Current focus: S008 — audio in the race and a full lap.

Hosted CI is asset-free: the Linux x86_64 job builds the native/Lightrec product, runs its focused
tests, and inspects the linked executable for forbidden static or standalone-interpreter ownership.
It proves compilation and composition only. Real gameplay and oracle comparison require user media.
Windows x86_64, macOS arm64, and Android arm64-v8a have no truthful title job: the shared
PSXPort/Lightrec Windows and Apple Silicon product builds and the shared Android packaging plus
CTR touch/setup ownership are not complete.

Known gaps tracked as issues: 0023 (corrupt GTE descriptor pair), 0024 (Lightrec + typed exits),
0027 (projection census reported from one of thirteen refusal sites), 0028 (frame-timing bridge
dereferences an unchecked game-state pointer), 0032 (2D primitives bound the widened margin), 0042 (margin quads rejected),
0044 (no interpolation), 0045 (margin geometry under the retail cull).
Issue 0029 (overrides selecting their instance through a process global) is resolved title-side: each
override now resolves its owner from the `Core` it was handed.

Not covered: `game/video/projection_owner.cpp` refuses a publication disagreement with
`std::abort()`, and no portable death-test facility exists, so that branch has no automated
coverage. The offsets the owner reads are pinned against its own source, not against the retail
image.
Frame boot and control channel: `verified` 2026-10-14 — the product is a one-title catalog
(`game/product/catalog.cpp`) run by the framework main: `ProductHost` provisions and authenticates
`SCUS_944.26`, `TitleSession` boots it (admits the executable at its header entry, binds, overrides, control
channel, clear display) and runs the fields, and `PSXPORT_NATIVE_FRAMES` caps a run. 2026-10-15, on `ctr::Runtime`
with the stock VSync/libgte/libcd classes: the hidden-window replay of `arcade-crash-cove-drive.pad` loads the race
(BF0226 + BF0231) and all 7,001 presents of 7,000 fields match the device at 4:3 1x (`recordcheck` `mismatched=0`). Override install and
removal both go through `psx::cpu::{tryInstallNativeOverride,removeNativeOverride}`, and the title
owns no `(image identity, address)` keying.
