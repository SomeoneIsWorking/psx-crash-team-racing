#include "debug/level_warp.h"

#include "core.h"
#include "execution/guest_turns.h"
#include "title/native_ownership.h"
#include "video/scene_cut.h"

#include <lucent/log.h>

namespace ctr {
namespace {

bool isHub(uint32_t level) {
  return level >= native::kFirstHubLevel && level <= native::kLastHubLevel;
}

// Aku Aku or Uka Uka is up with a hint. The main loop calls the hint in the hub's overlay 232 until it is over, and a
// race load puts overlay 231 there.
bool hintActive(Core &core) {
  return core.mem_r16(core.r[psx::cpu::kGp] + native::kMaskHintActiveGpOffset) != 0u;
}

uint32_t trackerOf(Core &core) {
  return core.mem_r32(core.r[28] + native::kGameStateGpOffset);
}

// The main menu's adventure route: the other modes off, adventure on, a fresh profile (MM_Title, MM_MenuFlow), and
// QueueLoadTrack's arena bit.
void enterAdventure(Core &core, uint32_t tracker) {
  const uint32_t mode1 = tracker + native::kTrackerGameModeOffset;
  const uint32_t mode2 = tracker + native::kTrackerGameMode2Offset;
  if ((core.mem_r32(mode1) & native::kGameModeAdventure) == 0u) {
    core.mem_w32(mode1,
                 (core.mem_r32(mode1) & ~(native::kGameModeBattle | native::kGameModeTimeTrial |
                                          native::kGameModeArcade | native::kGameModeAdventureCup)) |
                     native::kGameModeAdventure);
    core.mem_w32(mode2, core.mem_r32(mode2) & ~native::kGameMode2CupAnyKind);
    core.r[psx::cpu::kA0] = native::kAdventureProgress;
    guest::callToReturn(core, native::kNewAdventureProfile, "GAMEPROG_NewProfile_InsideAdv");
  }
  core.mem_w32(mode1, core.mem_r32(mode1) | native::kGameModeAdventureArena);
  core.mem_w32(mode2, core.mem_r32(mode2) | native::kGameMode2SpawnAtBoss);
}

} // namespace

bool LevelWarp::legal(Core &core) {
  const SceneIdentity scene = SceneCut::read(core);
  return scene.mainState == native::kMainStateRunning && !scene.loading && !hintActive(core) &&
         (scene.levelId <= native::kLastHubLevel || scene.levelId == native::kMainMenuLevel) &&
         core.mem_r32(core.r[28] + native::kLoadRequestGpOffset) == native::kNoLoadRequest;
}

std::string LevelWarp::arm(uint32_t level) {
  armed_ = Request{Step::Level, level};
  return lucent::format("ok: warp armed for level 0x{:X}", level);
}

std::string LevelWarp::armRace(const RaceSetup &race) {
  race_ = race;
  armed_ = Request{Step::Race, race.level};
  return lucent::format("ok: race armed on level 0x{:X}", race.level);
}

std::string LevelWarp::armHubLink(uint32_t link, bool thenSwap) {
  armed_ = Request{Step::HubLink, link};
  swapAfterLink_ = thenSwap;
  return lucent::format("ok: hub link {} armed{}", link, thenSwap ? " with its swap" : "");
}

std::string LevelWarp::armHubSwap() {
  armed_ = Request{Step::HubSwap, 0u};
  return "ok: hub swap armed";
}

std::optional<uint32_t> LevelWarp::apply(Core &core) {
  if (!armed_ || !legal(core)) {
    return std::nullopt;
  }
  const Request request = *armed_;
  armed_.reset();
  const uint32_t tracker = trackerOf(core);
  if (request.step == Step::HubLink || request.step == Step::HubSwap) {
    const uint32_t driver = core.mem_r32(tracker + native::kTrackerDriversOffset);
    const uint32_t flags = driver + native::kDriverStepFlagsOffset;
    uint32_t value = core.mem_r32(flags) & ~native::kStepFlagsHubLinkMask;
    if (request.step == Step::HubLink) {
      value |= (request.value + 1u) << native::kStepFlagsHubLinkShift;
    } else {
      core.mem_w8(tracker + native::kTrackerHubSwapRequestOffset, 1u);
    }
    core.mem_w32(flags, value);
    if (request.step == Step::HubLink && swapAfterLink_) {
      armed_ = Request{Step::HubSwap, 0u};
    }
    swapAfterLink_ = false;
    lucent::info("ctr-warp", "hub {} {}", request.step == Step::HubLink ? "link" : "swap", request.value);
    return 0u;
  }
  const uint32_t level = request.value;
  // The field resumes the main loop with the registers it stopped with.
  const R3000 resume = core;
  const bool fromMenu = SceneCut::read(core).levelId == native::kMainMenuLevel;
  if (request.step == Step::Race) {
    race_.store(core, tracker);
  } else if (fromMenu && !isHub(level)) {
    RaceSetup{.level = level}.store(core, tracker);
  } else if (isHub(level)) {
    enterAdventure(core, tracker);
  } else if ((core.mem_r32(tracker + native::kTrackerGameModeOffset) & native::kGameModeAdventureArena) != 0u) {
    // The hub's warp pad: the arena bit leaves with the load it starts.
    core.mem_w32(native::kLoadingRemoveModeBits,
                 core.mem_r32(native::kLoadingRemoveModeBits) | native::kGameModeAdventureArena);
  }
  if (fromMenu) {
    // The front end's own way out: its last menu loads the chosen level and closes, so no menu of an overlay the load
    // replaces stays up.
    core.mem_w32(tracker + native::kTrackerCurrentLevelOffset, level);
    guest::callToReturn(core, native::kGetQueueLoadMenu, "QueueLoadTrack_GetMenuPtr");
    core.mem_w32(native::kMenuDesired, core.r[psx::cpu::kV0]);
  } else {
    core.r[psx::cpu::kA0] = level;
    core.r[psx::cpu::kRa] = native::kFrameLoopResume;
    guest::callToReturn(core, native::kRequestLevelLoad, "CTR level warp");
  }
  static_cast<R3000 &>(core) = resume;
  lucent::info("ctr-warp", "level 0x{:X} requested", level);
  return level;
}

} // namespace ctr
