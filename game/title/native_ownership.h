#pragma once

#include "dma_irq.h"
#include "guest_address_range.h"
#include "identity/executable_identity.h"

#include <cstdint>
#include <string_view>

namespace ctr::native {

// SCUS_944.26 guest addresses, image offsets and game-state offsets the native owners key on.
inline constexpr uint32_t kGuestMain = 0x8003C58Cu;
inline constexpr uint32_t kLoopTop = 0x8003C5D0u;
inline constexpr uint32_t kInitializerEvidenceFrontier = 0x800772E0u;

// The resident text in physical addresses; a field callback outside it is refused.
inline constexpr GuestAddressRange kResidentText{identity::kTextAddress & 0x1FFFFFFFu,
                                                 (identity::kTextAddress & 0x1FFFFFFFu) + identity::kTextBytes};

// Retail calls that precede a guest VSync, and the continuations after it.
inline constexpr uint32_t kStartupGpuInit = 0x8003D7D8u;
inline constexpr uint32_t kStartupGpuInitReturn = 0x8003C7D8u;
inline constexpr uint32_t kAfterFirstStartupVSync = 0x8003C7E0u;
inline constexpr uint32_t kStartupDisplayInit = 0x800251ACu;
inline constexpr uint32_t kStartupDisplayInitReturn = 0x8003C7ECu;
inline constexpr uint32_t kAfterSecondStartupVSync = 0x8003C7F4u;

// State-zero loads two startup resources through 0x80031FDC (arg5 = -1), which ends in VSync(2).
inline constexpr uint32_t kBootResourceWait = 0x80031FDCu;
inline constexpr uint32_t kBootResourceWaitReturn = 0x80032074u;
// Retail bodies the -1 branch runs before its omitted VSync(2); they stay guest code.
inline constexpr uint32_t kBootResourcePreWaitHelper = 0x8003E978u;
inline constexpr uint32_t kBootResourceSetup = 0x800321B4u;
inline constexpr uint32_t kBootResourceCommit = 0x80031EE4u;
inline constexpr uint32_t kBootResourceWaitFirstCaller = 0x8003C8D4u;
inline constexpr uint32_t kBootResourceWaitSecondCaller = 0x8003C984u;
inline constexpr uint32_t kBootResourceWaitRaceCaller = 0x800336F8u;
// Interior suffix of 0x80033610: restores that function's frame and returns to its sole direct caller.
inline constexpr uint32_t kBootResourceWaitRaceResume = 0x8003CC98u;
// 0x8002DD24 polls CD/GPU stages in two do/while loops; the owner yields a field per false poll.
inline constexpr uint32_t kBootResourcePump = 0x8002DD24u;
inline constexpr uint32_t kBootResourcePumpReturn = 0x8003C8FCu;
inline constexpr uint32_t kBootResourcePumpBegin = 0x800297A0u;
inline constexpr uint32_t kBootResourcePumpPoll = 0x800293B8u;
inline constexpr uint32_t kBootResourcePumpCommit = 0x80029C40u;
inline constexpr uint32_t kBootResourcePumpCommitPoll = 0x80029CA4u;
// State-zero waits for the XA task at 0x8008D708; the owner advances one audio field per service call.
inline constexpr uint32_t kStartupAudioService = 0x8001D06Cu;
inline constexpr uint32_t kStartupAudioLoop = 0x8003C94Cu;
inline constexpr uint32_t kStartupAudioServiceReturn = kStartupAudioLoop;
inline constexpr uint32_t kStartupAudioWaitState = 0x8008D708u;
inline constexpr uint32_t kXaState = kStartupAudioWaitState;
// CDSYS_XAPauseRequest: a playing or starting XA clip fades out; the SPU IRQ callback finishes it and the service
// call idles the task.
inline constexpr uint32_t kXaPauseRequest = 0x8001CF98u;
// libapi's DMA callback table; slot 4 (SPU) holds libspu's completion wrapper (0x8007AB34).
inline constexpr uint32_t kDmaCallback = 0x8008044Cu;
inline constexpr uint32_t kDmaCallbackTable = 0x8008CB08u;
inline constexpr uint32_t kSpuDmaCallbackSlot =
    kDmaCallbackTable + 4u * psx::dma::channelIndex(psx::dma::DmaChannel::Spu);
inline constexpr uint32_t kShutdownDisplay = 0x80025208u;
inline constexpr uint32_t kShutdownDisplayReturn = 0x8003CF30u;
inline constexpr uint32_t kAfterShutdownVSync = 0x8003CF38u;

// The native bridge skips only the conditional debug VSync(0) and enters the retail timing suffix.
inline constexpr uint32_t kFrameOwner = 0x80035E70u;
inline constexpr uint32_t kFrameTiming = 0x8004B3A4u;
inline constexpr uint32_t kFrameTimingReturn = 0x8003785Cu;
// The leaf's other direct caller is an elapsed-time query with no VSync to omit.
inline constexpr uint32_t kFrameTimingQueryReturn = 0x8004B438u;
inline constexpr uint32_t kFrameSuffix = 0x80037880u;
inline constexpr uint32_t kFrameLoopResume = 0x8003CEB4u;
// MainFrame_RenderFrame's picture half ends at the frame-timing call; its arguments are [gp+0x340], [gp+0x344].
inline constexpr uint32_t kFrameDrawEnd = 0x80037854u;
// RenderFrame's memory-card poll: the test of gameMode1 & (ADVENTURE_ARENA | END_OF_RACE | MAIN_MENU) and its jal
// RefreshCard_Entry 0x80047D64, which polls card events and draws nothing.
inline constexpr uint32_t kFrameCardPoll = 0x800377A4u;
inline constexpr uint32_t kFrameCardPollEnd = 0x800377C8u;
// Its stretches that draw the world: from the build of each view's frustum (RainLogic) to the HUD, and from the HUD's
// end to the card poll. Block starts.
inline constexpr uint32_t kFrameViewsStart = 0x800362CCu;
inline constexpr uint32_t kFrameHudStart = 0x80036570u;
inline constexpr uint32_t kFrameHudEnd = 0x8003683Cu;
inline constexpr uint32_t kGameTrackerPointer = 0x8008D2ACu;
inline constexpr uint32_t kGamepadsPointer = 0x8008D2B0u;
// The game tracker is static; sdata->gGT names it.
inline constexpr uint32_t kGameTracker = 0x80096B20u;
// pushBuffer[0].ptrOT; DrawOTag gets its last entry (ClearOTagR order).
inline constexpr uint32_t kTrackerOrderingTableOffset = 0x25Cu;
inline constexpr uint32_t kOrderingTableHeadOffset = 0xFFCu;
// pushBuffer[4] (stride 0x110): pos and rot, from which RainLogic's PushBuffer_UpdateFrustum builds the view.
inline constexpr uint32_t kTrackerPushBufferOffset = 0x168u;
inline constexpr uint32_t kPushBufferStride = 0x110u;
inline constexpr uint32_t kPushBufferCount = 4u;
// renderFlags: DRAW_LEVEL and RENDER_BUCKET, the level and the objects in it.
inline constexpr uint32_t kTrackerRenderFlagsOffset = 0x256Cu;
inline constexpr uint32_t kRenderWorldFlags = 0x21u;
// JitPools.instance: taken list first +0xC, maxItems +0x18, itemSize +0x1C, ptrPoolData +0x24.
inline constexpr uint32_t kTrackerInstancePoolOffset = 0x18F8u;
// pushBuffer_UI.ptrOT, the HUD's ordering table over the whole screen; WindowDivsionLines puts the bars between the
// views in its bucket 3, after the bucket that sets the drawing area.
inline constexpr uint32_t kTrackerHudOrderingTableOffset = 0x147Cu;
inline constexpr uint32_t kSplitBarBucket = 3u;
// numPlyrCurrGame: the people in this race, one view each.
inline constexpr uint32_t kTrackerPlayerCountOffset = 0x1CA8u;
// drivers[8], the players first.
inline constexpr uint32_t kTrackerDriversOffset = 0x24ECu;
inline constexpr uint32_t kDriverCount = 8u;
// ElimBG_SaveScreenshot_Full: the frame a race pauses, the 512x216 picture of back buffer gGT->swapchainIndex (+0xC, a
// buffer every 0x128 rows) read back, each pixel's green >> 1 packed as a 4-bit index and loaded at (512, 0).
// ElimBG_HandleState draws that page as 128x16 tiles under a sepia CLUT until the race goes on.
inline constexpr uint32_t kPauseScreenshot = 0x8002459Cu;
inline constexpr uint32_t kTrackerSwapchainIndexOffset = 0xCu;
// The suffix waits on the DrawSync callback byte and the VSync callback's two-field countdown.
inline constexpr uint32_t kDrawSyncCallbackSlot = 0x8008AD8Cu;
inline constexpr uint32_t kGameStateGpOffset = 832u;
inline constexpr uint32_t kDrawSyncPendingOffset = 7472u;
inline constexpr uint32_t kFrameCallbackCountOffset = 7392u;
inline constexpr uint32_t kFrameWaitFieldsGpOffset = 840u;
// Scene identity: the main-loop state (FUN_8003C58C switch), the level id and the loading bit of the game tracker.
inline constexpr uint32_t kMainStateGpOffset = 0x188u;
inline constexpr uint32_t kTrackerLevelIdOffset = 0x1A10u;
inline constexpr uint32_t kTrackerGameModeOffset = 0u;
// A pointer to each icon group: its icon count, then a pointer an icon. An icon ends in the texture words of a quad:
// first corner and CLUT, second corner and texture page, third and fourth corner.
inline constexpr uint32_t kTrackerIconGroups = 0x2114u;
inline constexpr uint32_t kIconGroupCount = 0x12u;
inline constexpr uint32_t kIconGroupIcons = 0x14u;
inline constexpr uint32_t kIconFirstTexel = 0x14u;
inline constexpr uint32_t kIconRight = 0x18u;
inline constexpr uint32_t kIconTexturePage = 0x1Au;
inline constexpr uint32_t kIconBottom = 0x1Du;
inline constexpr uint32_t kGameModeLoading = 0x40000000u;
inline constexpr uint32_t kMainStateRunning = 3u;
// 0x8003CFC0(level) sets the load request [gp+0x18C] = -4 and the level [gp+0x190]; state 3 loads it.
inline constexpr uint32_t kRequestLevelLoad = 0x8003CFC0u;
inline constexpr uint32_t kLoadRequestGpOffset = 0x18Cu;
inline constexpr uint32_t kNoLoadRequest = 0xFFFFFFFFu;
// Set by AH_MaskHint_Start, cleared when the hint is over. While it is set the main loop calls AH_MaskHint_Update
// 0x800B4470, which is in the hub's overlay 232.
inline constexpr uint32_t kMaskHintActiveGpOffset = 0x91Cu;
// RaceFlag_DrawSelf 0x800444E8: the checkered loading flag, a 35-column grid of 10 RTPT rows per column, with its own
// projection (OFX 256, OFY 120, H 256). Called once, from 0x80037830 in 0x80035E70.
inline constexpr uint32_t kRaceFlagDraw = 0x800444E8u;
inline constexpr uint32_t kRaceFlagDrawLoadingString = 0x800442A0u;
inline constexpr uint32_t kRaceFlagOrderingTable = 0x800440A0u;
inline constexpr uint32_t kRaceFlagMatrix = 0x80085AC0u;
// Five words: angle 1, amplitude, angle 2, speed, phase.
inline constexpr uint32_t kRaceFlagWave = 0x80085AE0u;
inline constexpr uint32_t kTrigTable = 0x800845A0u;
inline constexpr uint32_t kRaceFlagPositionGpOffset = 0x4D8u;
inline constexpr uint32_t kRaceFlagCanDrawGpOffset = 0x4DCu;
inline constexpr uint32_t kRaceFlagTextFrameGpOffset = 0x4E4u;
inline constexpr uint32_t kRaceFlagElapsedGpOffset = 0x4ECu;
inline constexpr uint32_t kRaceFlagLoadStageCopyGpOffset = 0x4F0u;
// Two banks of 30 SXY words; the write cursor starts one word before its bank.
inline constexpr uint32_t kRaceFlagScreenBank = 0x1F800000u;
// gGT: elapsed milliseconds this frame, the back buffer; DB: primitive cursor and its guard end.
inline constexpr uint32_t kTrackerElapsedMsOffset = 0x1D04u;
inline constexpr uint32_t kTrackerBackBufferOffset = 0x10u;
inline constexpr uint32_t kBufferPrimCursorOffset = 0x80u;
inline constexpr uint32_t kBufferPrimGuardOffset = 0x84u;
// Level ids 0..0x11 are the race tracks; the mode the menu set up for one track holds for another.
inline constexpr uint32_t kLastRaceTrackLevel = 0x11u;

// The three return addresses are the only admitted entries to the projection owner.
inline constexpr uint32_t kProjectionProducer = 0x80042910u;
inline constexpr uint32_t kProjectionReturnLensflare = 0x80024CD4u;
inline constexpr uint32_t kProjectionReturnState = 0x8003BD34u;
inline constexpr uint32_t kProjectionReturnOverlay = 0x8003F5C8u;
// The view (push buffer, stride 0x110 from game-state +0x168): screen distance H and the viewport rect extent.
inline constexpr uint32_t kViewScreenDistanceOffset = 0x18u;
inline constexpr uint32_t kViewRectWidthOffset = 0x20u;
inline constexpr uint32_t kViewRectHeightOffset = 0x22u;
inline constexpr uint32_t kViewRectXOffset = 0x1Cu;
// Its rotation: pitch, 0x800 level, and roll.
inline constexpr uint32_t kViewPitchOffset = 0x6u;
inline constexpr uint32_t kViewRollOffset = 0xAu;

// CAM_SkyboxGlow(bands, view, primitive memory, bucket): the level's three gradient bands (level +0x48) from column 0
// to the view's width. A band holds the rows over the horizon it runs from and to (s16) and the colour of each (RGB).
inline constexpr uint32_t kSkyGlowDraw = 0x800175CCu;
inline constexpr uint32_t kSkyGlowBandCount = 3u;
inline constexpr uint32_t kSkyGlowBandBytes = 0xCu;
inline constexpr uint32_t kSkyGlowToOffset = 2u;
inline constexpr uint32_t kSkyGlowFromColourOffset = 4u;
inline constexpr uint32_t kSkyGlowToColourOffset = 8u;
// The level being drawn; its colour above the first band, RGB with the enable in the top byte.
inline constexpr uint32_t kTrackerLevelPointerOffset = 0x160u;
inline constexpr uint32_t kLevelGlowClearColourOffset = 0x168u;
// PrimMem: the allocation cursor; packets lie end to end below it.
inline constexpr uint32_t kPrimMemCursorOffset = 0xCu;
inline constexpr uint32_t kPrimMemEndOffset = 0x8u;
// The packet memory in the buffer this frame is drawn into.
inline constexpr uint32_t kBackBufferPrimMemOffset = 0x74u;
// The view's ordering table (pushBuffer.ptrOT), 0x400 entries.
inline constexpr uint32_t kViewOrderingTableOffset = 0xF4u;
inline constexpr uint32_t kOrderingTableEntries = 0x400u;
// The HUD's table lies right below the last view's, six entries.
inline constexpr uint32_t kHudTableBytes = 0x18u;

inline constexpr uint32_t kVSync = 0x80075350u;
inline constexpr uint32_t kVSyncEnd = 0x80075560u;
// libetc's vblank count, returned by VSync(-1) and advanced by the handler at 0x8007C8D8.
inline constexpr uint32_t kVSyncQueryCounter = 0x8008C754u;
// libgpu's DMA-queue timeout pair uses VSync(-1) as a field clock; the title binding keeps the two timeout globals.
inline constexpr uint32_t kGpuTimeoutArm = 0x800750A8u;
inline constexpr uint32_t kGpuTimeoutCheck = 0x800750DCu;
inline constexpr uint32_t kGpuTimeoutDeadline = 0x8008AEBCu;
inline constexpr uint32_t kGpuTimeoutPollCount = 0x8008AEC0u;
inline constexpr uint32_t kCdRead = 0x80076F10u;
inline constexpr uint32_t kCdReadSync = 0x800770ACu;
// libcd data-ready slot: 0x8001C4F4 installs the sync pair at 0x8008C41C (0x8001C7A4, CdlComplete) and
// this one (0x8001C7FC, CdlDataReady), which walks the XA state [0x8008D708] 2 -> 3 -> 4.
inline constexpr uint32_t kCdReadyCallbackSlot = 0x8008C420u;
// libcd's CdlDataReady, from the callback's own bytes.
inline constexpr uint8_t kCdReadyCompletionStatus = 1u;
// CD-audio task word [0x8008D708] (gp+0x79C, gp = 0x8008CF6C) is cleared at 0x8001C3A8, 0x8001C4C4, 0x8001C544,
// 0x8001C7D0, 0x8001CF78 and 0x8001D020; the last needs the arm [0x8008D6B8].
// Written by CdReadCallback 0x800771B0; the native CdRead completes first, so the owner dispatches it with CdlComplete.
inline constexpr uint32_t kCdReadCompletionCallback = 0x8008AD10u;
inline constexpr uint32_t kBigfileCompletionCallback = 0x80032110u;
inline constexpr uint32_t kCdlComplete = 2u;
inline constexpr uint32_t kSetGeomScreen = 0x8007781Cu;
inline constexpr uint32_t kSetGeomOffset = 0x8007782Cu;

// State zero publishes a literal projection (OFX=256, OFY=120, H=320) by fall-through, so it is not an override key.
inline constexpr uint32_t kStartupLiteralPublication = 0x8003C84Cu;
inline constexpr int32_t kStartupProjectionOfx = 256;
inline constexpr int32_t kStartupProjectionOfy = 120;
inline constexpr int32_t kStartupProjectionH = 320;
// Delay slots carrying the second and third literals.
inline constexpr uint32_t kStartupProjectionOfyDelay = 0x8003C854u;
inline constexpr uint32_t kStartupProjectionHDelay = 0x8003C85Cu;

// libcd's CdSync, which CdInit polls; the PC CD model completes synchronously.
inline constexpr uint32_t kCdSync = 0x8007B6F0u;
// libcd's CD_cw(com, param, result, async): 0 once the command is acknowledged.
inline constexpr uint32_t kCdCommand = 0x8007BC38u;

// The race HUD's element drawers (UI_RenderFrame_Racing's callees) and the shared drawers it also calls itself.
inline constexpr uint32_t kDecalFontDrawLine = 0x80022878u;
inline constexpr uint32_t kDecalHudDrawPolyGt4 = 0x80023054u;
inline constexpr uint32_t kUiMapDrawMap = 0x8004D614u;
inline constexpr uint32_t kUiMapDrawDrivers = 0x8004DD5Cu;
inline constexpr uint32_t kUiMapDrawGhosts = 0x8004DEE8u;
inline constexpr uint32_t kUiMapDrawTracking = 0x8004DFFCu;
inline constexpr uint32_t kUiDrawRaceClock = 0x8004EDACu;
inline constexpr uint32_t kUiDrawPosSuffix = 0x8005045Cu;
inline constexpr uint32_t kUiDrawLapCount = 0x80050528u;
inline constexpr uint32_t kUiWeaponDrawSelf = 0x800507E0u;
inline constexpr uint32_t kUiWeaponDrawBg = 0x80050AF8u;
inline constexpr uint32_t kUiDrawNumWumpa = 0x80050C20u;
inline constexpr uint32_t kUiDrawNumTimebox = 0x80050E6Cu;
// UI_RenderFrame_AdvHub's counters, each beside its HUD instance.
inline constexpr uint32_t kUiDrawNumRelic = 0x80050F18u;
inline constexpr uint32_t kUiDrawNumTrophy = 0x80051070u;
// UI_RenderFrame_CrystChall's, and a battle's lives or points.
inline constexpr uint32_t kUiDrawLimitClock = 0x8004F894u;
inline constexpr uint32_t kUiDrawNumCrystal = 0x8005111Cu;
inline constexpr uint32_t kUiDrawBattleScores = 0x80050654u;
inline constexpr uint32_t kUiDrawSpeedNeedle = 0x800511C0u;
inline constexpr uint32_t kUiDrawSpeedBg = 0x800516ACu;
inline constexpr uint32_t kUiJumpMeterDraw = 0x80051E24u;
inline constexpr uint32_t kUiDrawSlideMeter = 0x80052250u;
inline constexpr uint32_t kUiDrawRankedDrivers = 0x800524C4u;
inline constexpr uint32_t kUiRenderFrameRacing = 0x80052F98u;
// UI_RenderFrame_AdvHub, the next function.
inline constexpr uint32_t kUiRenderFrameRacingEnd = 0x80054298u;
// UI_RenderFrame_CrystChall and the function after it.
inline constexpr uint32_t kUiRenderFrameCrystal = 0x8005435Cu;
inline constexpr uint32_t kUiRenderFrameCrystalEnd = 0x8005465Cu;
// UI_RenderFrame_Wumpa3D_2P3P4P(tracker): with two or more views the wumpa fruit is drawn once into a texture, and this
// puts one textured quad of it beside each player's count.
inline constexpr uint32_t kUiRenderFrameWumpa = 0x8005465Cu;

// RenderBucket_Execute(list, primMem): every queued instance drawn in list order, each one's packets contiguous.
inline constexpr uint32_t kRenderBucketExecute = 0x8006AAA8u;
// A list entry: model header (0 ends the list), instance.
inline constexpr uint32_t kRenderListEntryBytes = 8u;
inline constexpr uint32_t kRenderListInstanceOffset = 4u;
// The HUD instances a driver's rank suffix and wumpa count sit beside (instBigNum, instFruitDisp).
inline constexpr uint32_t kDriverRankDigitOffset = 0x498u;
inline constexpr uint32_t kDriverWumpaFruitOffset = 0x49Cu;
// The adventure hub's HUD instances keep no pointer: each is the one whose model is its static model and whose thread
// ticks with UI_ThTick_Reward.
inline constexpr uint32_t kUiThTickReward = 0x8004C850u;
inline constexpr uint32_t kTrackerModelsOffset = 0x2160u;
inline constexpr uint32_t kModelCrystal = 0x60u;
inline constexpr uint32_t kModelRelic = 0x61u;
inline constexpr uint32_t kModelTrophy = 0x62u;
inline constexpr uint32_t kInstanceModelOffset = 0x18u;
inline constexpr uint32_t kInstanceThreadOffset = 0x6Cu;
inline constexpr uint32_t kThreadTickOffset = 0x2Cu;

// Overlay 233's CS_Thread_UseOpcode; its call with no instance tests the scene's Start skip.
inline constexpr uint32_t kCutsceneUseOpcode = 0x800AC840u;
inline constexpr std::string_view kCutsceneImage = "BF0233";
// The cutscene's decoded opcode, which a taken skip restores to its entry value.
inline constexpr uint32_t kCutsceneOpcodeOffset = 0x4Cu;
inline constexpr uint32_t kCutsceneOpcodeWords = 5u;
// CS_FINISHED, overlay 233 data.
inline constexpr uint32_t kCutsceneFinished = 0x800B7760u;
inline constexpr uint32_t kNaughtyDogCrateLevel = 0x29u;
inline constexpr uint32_t kMainMenuLevel = 0x27u;
inline constexpr uint32_t kGamepadTappedOffset = 0x14u;
inline constexpr uint32_t kButtonStart = 0x1000u;
inline constexpr uint32_t kButtonCross = 0x10u;
inline constexpr uint32_t kTrackerGameMode2Offset = 0x8u;
inline constexpr uint32_t kGameMode2FreezePodium = 0x4u;
inline constexpr uint32_t kTrackerClockEffectOffset = 0x2570u;
inline constexpr uint16_t kClockEffectCameraPath = 0x1u;
inline constexpr uint32_t kCseqMusicStopAll = 0x80029258u;
inline constexpr uint32_t kRaceFlagIsFullyOnScreen = 0x80043F1Cu;
inline constexpr uint32_t kRaceFlagIsTransitioning = 0x80043F44u;
inline constexpr uint32_t kRaceFlagSetDrawOrder = 0x80043F8Cu;
inline constexpr uint32_t kRaceFlagSetFullyOffScreen = 0x80044058u;
inline constexpr uint32_t kRaceFlagSetCanDraw = 0x80044088u;
inline constexpr uint32_t kRaceFlagSetFullyOnScreen = 0x8004402Cu;
// The adventure's own setup: GAMEPROG_NewProfile_InsideAdv(&advProgress) clears the profile (character -1, hub 0x1A).
inline constexpr uint32_t kNewAdventureProfile = 0x80026CB8u;
inline constexpr uint32_t kAdventureProgress = 0x8008FBA4u;
// gameMode1 and gameMode2 bits the main menu's adventure route and the hub's warp pads set and clear.
inline constexpr uint32_t kGameModeBattle = 0x20u;
inline constexpr uint32_t kGameModeTimeTrial = 0x20000u;
inline constexpr uint32_t kGameModeAdventure = 0x80000u;
inline constexpr uint32_t kGameModeAdventureArena = 0x100000u;
inline constexpr uint32_t kGameModeArcade = 0x400000u;
inline constexpr uint32_t kGameModeAdventureCup = 0x10000000u;
inline constexpr uint32_t kGameMode2CupAnyKind = 0x10u;
inline constexpr uint32_t kGameModeRelicRace = 0x4000000u;
inline constexpr uint32_t kGameModeCrystalChallenge = 0x8000000u;
inline constexpr uint32_t kGameModeBossRace = 0x80000000u;
// A battle ends at a number of points, lives or minutes.
inline constexpr uint32_t kGameModeLifeLimit = 0x8000u;
inline constexpr uint32_t kGameModeBattleLimits = 0x1C000u;
inline constexpr uint32_t kGameMode2TokenRace = 0x8u;
// What the menus leave in the tracker for the next load: how many play, laps, a timed mode's fields, the battle's
// setup (its life limit first), the cup (its number, the race in it, eight scores), the track and the boss.
inline constexpr uint32_t kTrackerNextPlayerCountOffset = 0x1CA9u;
inline constexpr uint32_t kTrackerLapCountOffset = 0x1D33u;
inline constexpr uint32_t kTrackerEventTimeOffset = 0x1D84u;
inline constexpr uint32_t kEventTimeThreeMinutes = 0x2A300u;
inline constexpr uint32_t kTrackerBattleSetupOffset = 0x1D88u;
inline constexpr uint32_t kBattleWeaponsOffset = 0x18u;
inline constexpr uint32_t kBattleDefaultWeapons = 0x34DEu;
inline constexpr uint32_t kBattleTeamsOffset = 0x1Cu;
inline constexpr uint32_t kBattleTeamFlagsOffset = 0x50u;
inline constexpr uint32_t kBattleTeamCountOffset = 0x54u;
inline constexpr uint32_t kBattleWeaponCountOffset = 0x68u;
inline constexpr uint32_t kBattleWeaponListOffset = 0x6Cu;
inline constexpr uint32_t kTrackerCupOffset = 0x1E58u;
inline constexpr uint32_t kCupWords = 10u;
inline constexpr uint32_t kTrackerCurrentLevelOffset = 0x1EB0u;
inline constexpr uint32_t kTrackerBossIdOffset = 0x1EB8u;
inline constexpr uint32_t kLastArenaLevel = 0x18u;
// The level's checkpoints along the middle of the track: a position (three s16), the distance to the finish and the
// next one's index.
inline constexpr uint32_t kLevelCheckpointCountOffset = 0x148u;
inline constexpr uint32_t kLevelCheckpointsOffset = 0x14Cu;
inline constexpr uint32_t kCheckpointBytes = 0xCu;
inline constexpr uint32_t kCheckpointNextOffset = 0x8u;
// Driver: its place and the one a frame before (three words, 1/256 units), the heading it is drawn with and moves by.
inline constexpr uint32_t kDriverPositionOffset = 0x2D4u;
inline constexpr uint32_t kDriverPreviousPositionOffset = 0x2E0u;
inline constexpr uint32_t kDriverHeadingOffset = 0x2EEu;
inline constexpr uint32_t kDriverMoveHeadingOffset = 0x39Au;
// The driver's model's instance, whose flags say it is mirrored at a plane.
inline constexpr uint32_t kDriverInstanceOffset = 0x1Cu;
inline constexpr uint32_t kInstanceFlagsOffset = 0x28u;
inline constexpr uint32_t kInstanceReflective = 0x4000u;
// VehStuckProc_RevEngine_Init(thread, driver): the kart waits to drive, at a start or, with this byte set, while the
// mask lowers it to the track.
inline constexpr uint32_t kVehRevEngineInit = 0x80067F4Cu;
inline constexpr uint32_t kDriverMaskCarriesOffset = 0x594u;
// VehBirth_TeleportSelf starts the kart in front of the hub's boss garage and clears the bit; without it a kart that
// comes from a track starts at that track's warp pad, and one the hub does not have leaves it off the map.
inline constexpr uint32_t kGameMode2SpawnAtBoss = 0x1u;
// Loading.OnBegin: bits LOAD_LevelFile's start adds to and removes from gameMode1 (a warp pad removes the arena bit).
inline constexpr uint32_t kLoadingAddModeBits = 0x8008D100u;
inline constexpr uint32_t kLoadingRemoveModeBits = 0x8008D104u;
// The adventure hubs, N. Sanity Beach's neighbours included: GEM_STONE_VALLEY .. CITADEL_CITY.
inline constexpr uint32_t kFirstHubLevel = 0x19u;
inline constexpr uint32_t kLastHubLevel = 0x1Du;
// LOAD_Hub_Main 0x80033318 (once per frame from MainFrame_ResetDB), LOAD_Hub_ReadFile 0x80032FFC queues the next hub's
// three files and LOAD_Hub_SwapNow 0x80033108 stalls on them with VSync(0) until the level pointer appears.
inline constexpr uint32_t kHubSwapNow = 0x80033108u;
inline constexpr uint32_t kLoadingStageAddress = 0x8008D0F8u;
inline constexpr uint32_t kLoadInProgress = 0x8008D0A4u;
inline constexpr uint32_t kLoadQueueCount = 0x8008D0A2u;
inline constexpr uint32_t kTrackerHubLevelPointerOffset = 0x164u;
inline constexpr uint32_t kTrackerActiveMempackOffset = 0x254Au;
inline constexpr uint32_t kTrackerHubSwapRequestOffset = 0x2574u;
// Driver.stepFlagSet: bits 4-5 the hub link the driver stands in (1..3), bits 6-7 a swap now.
inline constexpr uint32_t kDriverStepFlagsOffset = 0xBCu;
inline constexpr uint32_t kStepFlagsHubLinkMask = 0x30u;
inline constexpr uint32_t kStepFlagsHubLinkShift = 4u;
// LOAD_TenStages(gGT, stage, bigfile) returns the next stage; -2 is its end.
inline constexpr uint32_t kTenStages = 0x80033610u;
// sdata Loading.stage (-4 requested, 0..9 the stages, -1 idle) and the loading flag's position word.
inline constexpr uint32_t kLoadStage = 0x8008D45Cu;
inline constexpr uint32_t kRaceFlagPosition = 0x8008D444u;
// The main loop's per-iteration pumps: the load queue (one file per iteration) and the XA pause at its end.
inline constexpr uint32_t kNextQueuedFile = 0x80032DC0u;
inline constexpr uint32_t kXaPauseAtEnd = 0x8001D06Cu;
// sdata boolFirstBoot: set until stage 0 of the first load clears it.
inline constexpr uint32_t kFirstBootFlag = 0x8008D0BCu;
inline constexpr int32_t kLoadFinishedStage = -2;

// The language file's string table: a pointer per id, the strings end to end in id order within a run.
inline constexpr uint32_t kLanguageStringsPointer = 0x8008D878u;
// Retail's FORMATTING..., which a card file never shows; it holds the main menu's CONTINUE.
inline constexpr uint32_t kStringContinue = 0xE1u;
inline constexpr uint32_t kStringAdventure = 0x4Cu;
inline constexpr uint32_t kStringFirstHubName = 0x80u;
// messageScreens[screen]: the first string of a card message (0xFFFF none), and in the high half whether it is a block.
inline constexpr uint32_t kCardMessageScreens = 0x80085B04u;

// The save file in memory (MemcardProfile, 0x1600 bytes): the version word, four adventures of 0x50 bytes at +4, then
// the game's own progress and options (GameSave) at +0x144.
inline constexpr uint32_t kSaveFilePointer = 0x8008D474u;
inline constexpr uint32_t kSaveFileVersion = 0x1600FFEEu;
inline constexpr uint32_t kSaveFileBytes = 0x1600u;
inline constexpr uint32_t kSaveFileAdventures = 4u;
inline constexpr uint32_t kSaveFileGame = 0x144u;
inline constexpr uint32_t kSaveFilePlaces = 4u;
// GameSave: the unlock words at +4 and, in each of the 18 tracks from +0xC, the ghosts beaten at +0x120.
inline constexpr uint32_t kGameSave = 0x8008E6E8u;
inline constexpr uint32_t kGameSaveBytes = 0x14BCu;
inline constexpr uint32_t kGameSaveUnlocks = 4u;
inline constexpr uint32_t kGameSaveUnlockWords = 2u;
inline constexpr uint32_t kGameSaveTracks = 0xCu;
inline constexpr uint32_t kGameSaveTrackBytes = 0x124u;
inline constexpr uint32_t kGameSaveTrackCount = 18u;
inline constexpr uint32_t kGameSaveTrackGhosts = 0x120u;
// An adventure (AdvProgress): six reward words, the player's name, the character (-1 none), the hub it was saved in,
// and three bytes at the end that no retail code reads.
inline constexpr uint32_t kAdventureBytes = 0x50u;
inline constexpr uint32_t kAdventureNameOffset = 0x18u;
inline constexpr uint32_t kAdventureCharacterOffset = 0x2Au;
inline constexpr uint32_t kAdventureHubOffset = 0x2Eu;
inline constexpr uint32_t kAdventureUnusedOffset = 0x4Du;
inline constexpr uint32_t kAdventureUnusedBytes = 3u;
inline constexpr uint32_t kFirstAdventureHub = 0x1Au;
inline constexpr uint32_t kNameBytes = 0x11u;
// Reward words 0..2 and word 3 below this bit are prizes; the bits from here on are the hints already heard.
inline constexpr uint32_t kAdventurePrizeWords = 4u;
inline constexpr uint32_t kAdventureFirstHintBit = 0x400000u;

// SelectProfile, the save and ghost lists. ToggleMode(mode) opens one: the low nibble is the action, the high one the
// screen; AllProfiles_MenuProc(menu) runs and draws it; InputLogic(menu, rows, flags) returns 1 when a row was taken.
inline constexpr uint32_t kSaveListOpen = 0x80048E2Cu;
inline constexpr uint32_t kSaveListRun = 0x800490C4u;
inline constexpr uint32_t kSaveListInput = 0x80048F0Cu;
inline constexpr uint32_t kSaveListClose = 0x80048EDCu;
// DrawAdvProfile(adventure, x, y, highlighted, row, style).
inline constexpr uint32_t kSaveListDrawGame = 0x80047FF8u;
inline constexpr uint32_t kSaveListAction = 0x8008D978u;
inline constexpr uint32_t kSaveActionLoad = 0u;
inline constexpr uint32_t kSaveActionSave = 1u;
inline constexpr uint32_t kSaveListScreen = 0x8008D8F8u;
inline constexpr uint32_t kSaveScreenNewAdventure = 0u;
inline constexpr uint32_t kSaveScreenLoadAdventure = 0x10u;
inline constexpr uint32_t kSaveScreenHub = 0x20u;
inline constexpr uint32_t kSaveListBusy = 0x8008D8FAu;
inline constexpr uint32_t kSaveListLeaving = 0x8008D8FCu;
inline constexpr uint32_t kSaveListLoaded = 0x8008D8FEu;
inline constexpr uint32_t kSaveListOverwriteQuestion = 0x8008D900u;
inline constexpr uint32_t kSaveListCompletedFrames = 0x8008D904u;
// The row the list opens on, and the place of the adventure being played (-1 none).
inline constexpr uint32_t kSaveListLastRow = 0x8008D73Cu;
inline constexpr uint32_t kAdventurePlace = 0x8008D96Cu;
inline constexpr uint32_t kButtonsTapped = 0x8009A990u;
inline constexpr uint32_t kTappedUp = 1u;
inline constexpr uint32_t kTappedDown = 2u;
// RefreshCard: the message the card's state asks for, and its two starters.
inline constexpr uint32_t kCardMessage = 0x8008D47Au;
inline constexpr uint32_t kCardMessageUnreadable = 1u; // and 0, no card
inline constexpr uint32_t kCardMessageError = 7u;
inline constexpr uint32_t kCardMessageNone = 8u;
inline constexpr uint32_t kCardMessageNoFile = 9u;
inline constexpr uint32_t kCardStartAction = 0x80047198u;
inline constexpr uint32_t kCardStopAction = 0x800471ACu;
inline constexpr uint32_t kCardActionSave = 3u;

// RECTMENU: a menu of rows (6 bytes each: string id, then the rows up, down, left and right lead to; -1 ends them).
inline constexpr uint32_t kMenuStateOffset = 0x8u;
inline constexpr uint32_t kMenuRowsOffset = 0xCu;
inline constexpr uint32_t kMenuRowSelectedOffset = 0x1Au;
inline constexpr uint32_t kMenuCallReasonOffset = 0x1Eu;
inline constexpr uint32_t kMenuCallTaken = 0u;
inline constexpr uint32_t kMenuDrawsNext = 0x10u;
inline constexpr uint32_t kMenuDesired = 0x8008D924u;
inline constexpr uint32_t kMenuActive = 0x8008D908u; // the menu that is up, or 0
inline constexpr uint32_t kMenuClearInput = 0x80046404u;
inline constexpr uint32_t kMenuSaveList = 0x80085B88u;
// The menu that loads the tracker's level, from its getter.
inline constexpr uint32_t kGetQueueLoadMenu = 0x80043C04u;
inline constexpr uint32_t kPlaySound = 0x80028468u;
inline constexpr uint32_t kCharacterIds = 0x80086E84u;
inline constexpr uint32_t kTrackerNextLevelOffset = 0x1EB0u;
inline constexpr uint32_t kTrackerPreviousNameOffset = 0x1D54u;
inline constexpr uint32_t kTrackerCurrentNameOffset = 0x1D65u;

// A menu's rows by their string id. OPTIONS is retail's row in the pause menus; the port adds it to the main menu.
inline constexpr uint32_t kMenuRowBytes = 6u;
inline constexpr uint32_t kMenuRowsEnd = 0xFFFFu;
inline constexpr uint32_t kStringOptions = 0xEu;
// Every pause menu's procedure; a row taken while the tracker's byte still counts down after pausing does nothing.
inline constexpr uint32_t kPauseMenuProc = 0x80039A44u;
inline constexpr uint32_t kTrackerPauseCooldownOffset = 0x1D38u;
inline constexpr uint32_t kGameModePaused = 0x1u;
inline constexpr uint32_t kGameModeAnyPause = 0xFu;

// The game's options (ctr-decomp docs/options.md): three volumes 0..255 and stereo 1 / mono 0, set by howl_VolumeSet
// (channel, volume) and howl_ModeSet(stereo). OptionsMenu_TestSound(channel, 1) plays a channel's sample, (0, 0) ends
// it.
inline constexpr uint32_t kAudioEnabled = 0x8008D05Cu;
inline constexpr uint32_t kVolumeEffects = 0x8008D7ACu;
inline constexpr uint32_t kVolumeMusic = 0x8008D7B8u;
inline constexpr uint32_t kVolumeVoice = 0x8008D7BCu;
inline constexpr uint32_t kStereo = 0x8008D7CCu;
inline constexpr uint32_t kSetVolume = 0x8002B130u;
inline constexpr uint32_t kSetStereo = 0x8002B1FCu;
inline constexpr uint32_t kTestSound = 0x8002B208u;
// Set once the save file's options have been applied; they stand in GameSave as three halfwords and a stereo word.
inline constexpr uint32_t kOptionsLoaded = 0x8008D8F0u;
inline constexpr uint32_t kGameSaveVolumes = 0x1494u;
inline constexpr uint32_t kGameSaveStereo = 0x14B8u;
// While one of these holds, the game has lowered the volumes and puts its own copy back: a load's fade, the mask's
// hint, and a scene script's (overlay 233).
inline constexpr uint32_t kStoredVolumeActive = 0x8008D79Fu;
inline constexpr uint32_t kMaskHintState = 0x8008D874u;
inline constexpr uint32_t kSceneControlsAudio = 0x800B0B8Cu;
inline constexpr uint32_t kGameModeCutscene = 0x20000000u;
inline constexpr uint32_t kGameModeMainMenu = 0x2000u;
inline constexpr uint32_t kGameModeEndOfRace = 0x200000u;

// Overlay 230, the front end: the main menu's two row tables (the second with the scrapbook), its menu, its procedure
// and the title's state machine, which opens what the menu asked for once the title has moved out.
inline constexpr std::string_view kFrontEndImage = "BF0230";
inline constexpr uint32_t kMainMenuRows = 0x800B44E4u;
inline constexpr uint32_t kMainMenuRowsWithScrapbook = 0x800B4510u;
inline constexpr uint32_t kMainMenu = 0x800B4540u;
inline constexpr uint32_t kMainMenuProc = 0x800ACFF4u;
// The main menu's frames to the demo, counted down while no button is held.
inline constexpr uint32_t kTrackerDemoCountdownOffset = 0x1EDCu;
inline constexpr uint32_t kDemoCountdownFrames = 900u;
inline constexpr uint32_t kTitleUpdate = 0x800ABCACu;
inline constexpr uint32_t kTitleRoute = 0x800B59E0u;
inline constexpr uint32_t kTitleRouteLoadAdventure = 1u;
inline constexpr uint32_t kTitleState = 0x800B5A1Cu;
inline constexpr uint32_t kTitleStateInMenu = 1u;
inline constexpr uint32_t kTitleStateLeaving = 2u;

} // namespace ctr::native
