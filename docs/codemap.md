# Codemap

Where code lives in the CTR port. Capability state is in `docs/project-state.md`, feature hops in
`docs/features.md`, migration order in `docs/migration.md`, the evidence chain in `external/ctr-decomp/docs/re-frontier.md`, atomic
work in `docs/issues/`. The framework side is `external/psxport/docs/codemap.md`.

Product path: `run.sh` → `tools/run.py` (provision, build) → the framework main (`psxport_add_product`, target
`ctr_port`) → `psx::host::ProductHost` over `ctr::createCatalog` → `TitleSession` → `ctr::Runtime`
(`admitExecutable` default, `registerOverrides`) → `ctr::FrameDriver::stepFrame` once per display field on
psxport's Lightrec executor.

Frame loop: not owned. Each step dispatches main-loop state 3 `0x8003C58C` for one field and resumes the continuation at the guest's VSync (issue 0041).

## Placement rules

- Everything is in namespace `ctr`, with `ctr::native` for measured addresses, `ctr::identity` for the generated
  executable facts and `ctr::guest` for guest calls. Includes name the owning directory: `"runtime/runtime.h"`;
  psxport headers are bare.
- `ctr::guest` (`game/execution/guest_turns.*`) is the only module that spells an `ExecutionBudget` or a dispatch
  form. Every owner calls guest code through it.
- Per-Core title state lives on `ctr::Session`, reached through `session(core)`, or on the frame driver; the
  runtime holds only what is the same for every Core (stock library bindings, the guest projection).
- A measured address lives at a name in `game/title/native_ownership.h`; executable identity facts in
  `titles/ctr/executable.json`, read by CMake and `tools/provision.py`.
- psxport owns the executor, override keys, the stock VSync/libgte/libcd classes, input, audio, disc transfer and
  presentation. This repository supplies addresses and title behaviour.

## Owners

| Owner | Path | What it owns |
|---|---|---|
| `createCatalog` | `game/product/catalog.*` | The one-title catalog over the `SCUS_944.26` identity generated from `titles/ctr/executable.json` (`game/product/executable_identity.h.in`), provisioned under `scratch/raw` |
| `ctr::Runtime` | `game/runtime/runtime.*` | The `GameRuntime`: `StockVSync`, `StockLibgte` and `GuestInterruptLibcd` (`CdReadSync` stock, ready slot `0x8008C420`) bound at this executable's addresses, the title's platform leaves, Record with no producers, `sealedFrameIsCut`, the guest projection |
| `ctr::Session`, `session(core)` | `game/runtime/session.*` | Per-Core `SceneCut` and `DiscReadOwner` |
| platform leaves | `game/execution/platform_leaves.*` | libgpu's timeout pair on the host field clock, `CdSync` as CdInit's callers read it, and their binding with the title's `CdRead` |
| `ctr::guest` | `game/execution/guest_turns.*` | Field dispatch, nested hops, guest and original calls, frame-boundary propagation |
| `SpuDmaCallbackRegistration` | `game/execution/spu_dma_callback_registration.*` | Runs the retail DMACallback `0x8008044C` and publishes the guest's SPU channel-4 callback to psxport's `DmaCallbackRegistry` |
| `ctr::FrameDriver` | `game/frame/frame_driver.*` | One state-3 frame per step: the logic to RenderFrame's entry, the draw replay's samples, the draw to its suffix, then the fields the suffix waits on (each field the guest clock reached, with its VBlank and DrawSync callbacks, pad and SPU) and the suffix's DrawOTag; commits the step's fields. Boot waits stay one field per step; a state-3 level load runs inside one (`LoadRemoval`). `FrameDriver::from(core)` resolves the driver for a bare guest override |
| `DrawSection` | `game/frame/draw_section.*` | `MainFrame_RenderFrame` from its entry to the frame-timing call, the memory-card poll skipped; the ordering-table head DrawOTag sends |
| `orderingTableHead` | `game/frame/ordering_table_head.h` | The entry DrawOTag starts the frame's walk at |
| `DrawReplay`, `InstancePool` | `game/frame/draw_replay.*` | The replay frame and its tracks: the push-buffer views' pos/rot, each live instance's matrix keyed by model and thread (liveness from the pool's taken list), each driver's ground-shadow inputs keyed by its instance |
| `FieldBoundary` | `game/frame/field_boundary.*` | When a field ends: the title's request or the framework's typed frame-boundary exit; finishing it commits one fence |
| `FieldOverrideScope` | `game/frame/field_override_scope.*` | Installs the field's guest-address overrides on entry, an overlay's only while its image is resident, and removes exactly those on exit |
| `FrameSuffix`, `frameSuffixStillWaiting` | `game/frame/frame_suffix.*` | The timing bridge with its debug `VSync(0)` omitted, the three words the retail suffix `0x80037880` waits on, and the suffix run from host context once they clear |
| `FrameCallbackOwner` | `game/frame/frame_callback_owner.*` | The DrawSync callback owed at the field seam and a poll of the latched vblank edge, so libetc's ISR runs once per field |
| `runVsyncBridge`, `refuseUnexpectedRetailReturn` | `game/frame/vsync_bridge.*`, `retail_return.*` | One VSync callsite omitted with its register effects kept; the refusal for an unmeasured return address |
| `StartupResourceLoad` | `game/boot/startup_resource_load.*` | The −1 branch of `0x80031FDC`: retail setup and commit, the field its omitted `VSync(2)` owed, the caller it resumes |
| `StartupResourcePump` | `game/boot/startup_resource_pump.*` | The two `0x8002DD24` poll loops, one host field per false poll |
| `StartupAudioWait` | `game/boot/startup_audio_wait.*` | The post-archive XA wait on `0x8008D708`, one audio field per service call |
| `input::keyLayout`, `input::touchLayout`, `input::DriveKeys` | `game/input/controls.*` | The actions on keyboard, controller and touch screen (reasons: `docs/controls.md`); the gas and brake keys, which are Cross and Square with Down while a kart is driven and up and down in menus |
| `LoadRemoval` | `game/load/load_removal.*` | Level loads without their loading-only waits (`PSXPORT_CTR_LOAD_REMOVAL`, off in a comparison run): `MainRaceTrack_RequestLoad` `0x8003CFC0` then the guest's `RaceFlag_SetFullyOnScreen`, so state -4 does not wait for the flag; `LOAD_TenStages` `0x80033610` called until it returns -2, with the main loop's `LOAD_NextQueuedFile` and `CDSYS_XAPauseAtEnd` between calls and the owed CD callback delivered, a wait that needs time spent as `FrameDriver::idleField` (clock, VBlank and DrawSync callbacks, SPU and XA, no pad read, no present, nothing queued to the audio device). `LoadRemoval::onFieldStart` (before each frame in an adventure hub) runs the hub stream a driver's link queued (`LOAD_Hub_ReadFile` `0x80032FFC`: `LOAD_NextQueuedFile` turns as idle fields) to its end unless the XA task is busy, so `LOAD_Hub_SwapNow`'s `VSync(0)` stall (`0x80033108`) finds the level pointer already set. Not bound for the first boot's stage 0 (`boolFirstBoot` `0x8008D0BC`), which waits through `StartupResourceLoad` |
| `LoadTrace` | `game/load/load_trace.*` | `PSXPORT_DEBUG=ctrload`: one line per displayed field in which the main state, level, load stage or flag position moved |
| `CrateLogoSkip` | `game/boot/crate_logo_skip.*` | Overlay 233's `CS_Thread_UseOpcode`: Start or Cross on the Naughty Dog crate takes retail's crate skip branch without its 5.8 s gate |
| `ctr::DebugMenu` | `game/debug/debug_menu.*` | The title debug menu (psxport `TitleDebugMenu`): the warp catalogue (`track 0xNN`, `adventure hub 0xNN`, `hub link n [and swap]`, `hub swap`) over `LevelWarp` |
| `LevelWarp` | `game/debug/level_warp.*` | The arrival: armed during a race, in the main menu or in an adventure hub with no hint up and no load pending, applied at the next field start through the guest's own level-load request `0x8003CFC0` (a hub first sets the adventure up as the main menu's route does: modes, `GAMEPROG_NewProfile_InsideAdv` `0x80026CB8`, the arena bit, the start in front of the hub's boss garage; a track from a hub removes the arena bit as a warp pad does), or as the step flags `LOAD_Hub_Main` reads (hub link, swap); reached from `DebugMenu` through `FrameDriver::armWarp` |
| `RaceSetup` | `game/debug/race_setup.*` | `race <mode> <people> <level>`: what the menus or the warp pads store before a race of any mode (trial, arcade, vs, battle, trophy, token, relic, crystal, boss, cup, gemcup), then the level load, from the main menu too; `checkpoint <n>` puts the karts at a point of the track |
| `save::rewordCardMessages` | `game/save/save_words.*` | The game's own strings about memory cards replaced in the loaded language file, in place, and the busy messages (checking, loading, formatting) switched off |
| `SavedGame`, `allSaves`, `stampPlace` | `game/save/saved_games.*` | The four places of the card file and psxport's autosave copies as one list, newest first; the date a place was written, in three bytes the game never reads |
| `AdventureAutosave` | `game/save/adventure_autosave.*` | On arrival in an adventure hub with something new since the newest copy, the save file with the live adventure in it goes to psxport's `CardAutosave` |
| `SaveLists` | `game/save/save_lists.*` | The game's save lists: every save with its hub and date, scrolled four at a time, a new adventure's place chosen for the player |
| `TitleContinue` | `game/save/title_continue.*` | What the main menu's CONTINUE does: loads the newest save |
| `ui::TitleMenu` | `game/ui/title_menu.*` | The main menu's rows: the game's between CONTINUE (first and selected while a save exists) and OPTIONS (last) |
| `ui::OptionsMenu` | `game/ui/options_menu.*` | OPTIONS, from the main menu and every pause menu, opens the port's menu over that screen (plan 0056) |
| `ui::PromptIcons`, `ui::PromptWords` | `game/ui/prompt_*.*` | The set key or button in the place of the game's button pictures, and in the hub hints that name one |
| `ui::GameOptions` | `game/ui/game_options.*` | The game's volumes and stereo as settings of the port's menu; the game's values follow the settings file |
| the menu's document | `assets/menu/` | `menu.rml`, `menu.rcss`, fonts and arrows (`tools/art/menu_arrows.py`), built in by `psxport_add_menu_skin` |
| guest menu helpers | `game/save/guest_menu.*` | Calls into the game's menu and text drawing |
| `DiscReadOwner`, `readWithCompletionCallback` | `game/disc/async_disc_owner.*` | The title's `CdRead`: the stock synchronous transfer, then the libcd completion callback owed until the loader that called `CdRead` returns |
| `OverlayImageOwner` | `game/disc/overlay_image_owner.*` | An exact BIGFILE entry read as an image candidate, published after the retail callback relocates it |
| `ProjectionOwner` | `game/video/projection_owner.*` | The pre-GTE publication `0x80042910`: capture the view, compare the retail libgte state, resolve the plan; the guest keeps its own `H` |
| `SkyGlowMargins` | `game/video/sky_glow_margins.*` | `CAM_SkyboxGlow` `0x800175CC`, the gradient bands behind the sky model: retail's call, then each band continued along its own lines into both margins as host packets |
| `SplitScreenBars` | `game/video/split_screen_bars.*` | The black between and beside the views of two to four people, carried into the margins |
| `RaceFlagDraw` | `game/video/race_flag_draw.*` | RaceFlag_DrawSelf `0x800444E8`, the checkered loading and menu flag: retail's grid, wave, colours and packets, its quad reject measured from the plan's left margin, and columns past retail's 35th while only a margin shows them; a quad retail would not draw is a host packet, so the pool and table hold retail's |
| `ViewMargins` | `game/video/view_margins.*` | What a race or hub draws in the columns outside retail's 512, for one view or two: `capture` runs `MainFrame_RenderFrame`'s world drawing in a sandbox with wide view rects, `insert` puts what only it drew into retail's chain as margin-only host packets; run by `FrameDriver::drawFrame` and, for the in-between, by `DrawSection` |
| `MaskDrop` | `game/video/mask_drop.*` | A kart the mask lowers from the ice drawn whole (issue 0056) |
| `HudAnchor` | `game/video/hud_anchor.*` | The race HUD's element drawers and the adventure hub's relic and trophy counts (the key count, across the centre, stays), each one's packets moved to the edge they sit on (psxport `anchorHudElement`); `RenderBucket_Execute`, the rank digit, wumpa fruit and hub reward instances moved with their 2D element |
| `ctr::savePauseBackdrop` | `game/video/pause_backdrop.*` | `ElimBG_SaveScreenshot_Full` `0x8002459C`, the pause screen's copy of the picture: retail's call, then the copy declared to psxport as a read-back texture, so the sepia tiles go on into both margins |
| `WidescreenOwner` | `game/video/widescreen_owner.*` | The widening plan, resolved once from the extent the guest's own publication carried |
| `GuestViewProjection` | `game/video/view_projection_plan.h` | The view facts the publication carries (width, height, `H`) |
| `PresentationOwner` | `game/video/presentation_owner.*` | The one `presentation.commit` per field; samples `SceneCut` first |
| `SceneCut` | `game/video/scene_cut.*` | Main-loop state `[gp+0x188]`, level id and loading bit of the tracker `[gp+0x340]`, and whether they changed since the last commit |
| facts | `game/title/native_ownership.h` | Every measured guest address and game-state offset; facts only |
| tools | `tools/` | Launcher, provisioning, overlay extraction |

## The frame turn

| Hop | Owner |
|---|---|
| product spine | `ProductHost` → `TitleSession`: `admitExecutable` → `registerOverrides` → `startProgram` (default) |
| field entry | `FrameDriver::stepFrame`: `FieldOverrideScope`, `FieldBoundary::beginField` |
| host work | `Timing::frameTick`, `FrameCallbackOwner::deliverField`, `Pad::serviceFrame`, `SpuAudio::frame`, `DiscReadOwner::deliverPending` |
| owed continuation | `FrameSuffix` → `StartupAudioWait` → `StartupResourcePump` → `StartupResourceLoad`, one at a time |
| debug warp | `LevelWarp::apply` before the loop resumes, when no continuation is owed |
| guest | `FrameDriver::dispatchField` → `guest::dispatch` → Lightrec; a budget exit resumes at the same PC, one that consumed nothing is refused |
| field end | `FieldBoundary::finishField` → `PresentationOwner::finishField` → `presentation.commit` |
| refusal | `FrameDriver::refuseUnfinishedField` logs and stops; never an exception or `longjmp` |

## Where does it go?

| Responsibility | Owner |
|---|---|
| A measured address | named in the decomp's map (`external/ctr-decomp/config/symbols/`) first, then `game/title/native_ownership.h` until plan 0047 generates it |
| Calling or re-entering guest code | `game/execution/guest_turns.*` only |
| A stock library binding or a platform leaf | `Runtime::registerOverrides`, `game/execution/platform_leaves.*` |
| A field override or a per-field decision | `ctr::FrameDriver` and the smallest owner in its ladder |
| Per-Core state | a member of `ctr::Session` or the frame driver |
| A debug route to a screen or level | `game/debug/`, declared in `DebugMenu`, armed and applied by the frame driver at a field start |
| Projection, widening or the presentation fence | `game/video/`, one owner per decision |
| Executor, input, audio, disc transfer, presentation | psxport |
