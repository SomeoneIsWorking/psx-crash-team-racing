#include "load/load_removal.h"

#include "core.h"
#include "disc/async_disc_owner.h"
#include "execution/guest_turns.h"
#include "frame/frame_driver.h"
#include "game.h"
#include "runtime/session.h"
#include "title/native_ownership.h"

#include <config_var.h>
#include <enhancement_gate.h>
#include <lucent/log.h>

#include <array>
#include <cstdlib>
#include <string>

namespace ctr {
namespace {

psx::config::Var<bool> cvLoadRemoval("PSXPORT_CTR_LOAD_REMOVAL", true, psx::config::kRunOnly);
const psx::config::Registration kRegistration{cvLoadRemoval};

// A wait that outlasts this many undisplayed fields is not a load wait.
constexpr uint32_t kMaxWaitFields = 1200u;

} // namespace

bool LoadRemoval::enabled() {
  return psx::config::enh(cvLoadRemoval);
}

void LoadRemoval::onRequestLevelLoad(Core *core) {
  guest::callOriginalToReturn(*core, native::kRequestLevelLoad, "MainRaceTrack_RequestLoad");
  if (enabled()) {
    guest::callToReturn(*core, native::kRaceFlagSetFullyOnScreen, "RaceFlag_SetFullyOnScreen");
  }
}

// A hub's stream runs one queued file per loop turn, the next after its callback and three VBlanks after a VRAM
// file; the turns run here, between two frames where the guest takes its interrupts, as undisplayed fields. The queue
// itself waits for the XA task to idle (one drive reads either), so a clip that plays holds the stream: that wait is
// the voice's, not the load's, and the stream is left to retail's own pump until the clip ends.
void LoadRemoval::onFieldStart(Core &c) {
  const auto pending = [&c] {
    return c.mem_r8(native::kLoadQueueCount) != 0u || c.mem_r32(native::kLoadInProgress) != 0u;
  };
  if (!enabled() || c.mem_r32(native::kLoadingStageAddress) != native::kNoLoadRequest || !pending()) {
    return;
  }
  const uint32_t tracker = c.mem_r32(c.r[psx::cpu::kGp] + native::kGameStateGpOffset);
  const uint32_t level = c.mem_r32(tracker + native::kTrackerLevelIdOffset);
  if (level < native::kFirstHubLevel || level > native::kLastHubLevel) {
    return;
  }
  // The field resumes the main loop with the registers it stopped with.
  const R3000 resume = c;
  uint32_t waited = 0;
  while (pending() && c.mem_r32(native::kXaState) == 0u) {
    if (++waited > kMaxWaitFields) {
      lucent::error("ctr-load", "the hub stream waited {} undisplayed fields", waited);
      std::abort();
    }
    guest::callToReturn(c, native::kNextQueuedFile, "LOAD_NextQueuedFile");
    session(c).discRead.deliverPending(c);
    c.game->frameDriverAs<FrameDriver>().idleField(c);
  }
  static_cast<R3000 &>(c) = resume;
  if (waited != 0u) {
    lucent::info("ctr-load", "hub stream in {} undisplayed fields", waited);
  }
}

void LoadRemoval::onHubSwapNow(Core *core) {
  Core &c = *core;
  const uint32_t tracker = c.mem_r32(c.r[psx::cpu::kGp] + native::kGameStateGpOffset);
  if (enabled() && c.mem_r32(tracker + native::kTrackerHubLevelPointerOffset) == 0u) {
    // LOAD_Hub_Main cleared the request before calling; asked again, the next frame finds the stream in or still out.
    c.mem_w8(tracker + native::kTrackerHubSwapRequestOffset, 1u);
    return;
  }
  guest::callOriginalToReturn(c, native::kHubSwapNow, "LOAD_Hub_SwapNow");
}

void LoadRemoval::onTenStages(Core *core) {
  Core &c = *core;
  const uint32_t tracker = c.r[psx::cpu::kA0];
  const uint32_t bigfile = c.r[psx::cpu::kA2];
  int32_t stage = static_cast<int32_t>(c.r[psx::cpu::kA1]);
  uint32_t waited = 0;
  std::array<uint32_t, 10> waitedAtStage{};
  std::string byStage;
  uint32_t calls = 0;
  const int32_t first = stage;
  for (;;) {
    c.r[psx::cpu::kA0] = tracker;
    c.r[psx::cpu::kA1] = static_cast<uint32_t>(stage);
    c.r[psx::cpu::kA2] = bigfile;
    guest::callOriginalToReturn(c, native::kTenStages, "LOAD_TenStages");
    ++calls;
    const int32_t next = static_cast<int32_t>(c.r[psx::cpu::kV0]);
    if (!enabled() || next == native::kLoadFinishedStage || next < 0) {
      stage = next;
      break;
    }
    // The loader that called CdRead has returned, so its completion callback is due.
    session(c).discRead.deliverPending(c);
    if (next == stage) {
      if (++waited > kMaxWaitFields) {
        lucent::error("ctr-load", "LOAD_TenStages waited {} undisplayed fields at stage {}", waited, stage);
        std::abort();
      }
      if (stage >= 0 && stage < static_cast<int32_t>(waitedAtStage.size())) {
        ++waitedAtStage[static_cast<std::size_t>(stage)];
      }
      c.game->frameDriverAs<FrameDriver>().idleField(c);
    }
    stage = next;
    // The top of the main loop, which retail runs once per displayed field between two stages.
    guest::callToReturn(c, native::kNextQueuedFile, "LOAD_NextQueuedFile");
    guest::callToReturn(c, native::kXaPauseAtEnd, "CDSYS_XAPauseAtEnd");
    session(c).discRead.deliverPending(c);
  }
  for (std::size_t i = 0; i < waitedAtStage.size(); ++i) {
    if (waitedAtStage[i] != 0u) {
      byStage += lucent::format(" s{}={}", i, waitedAtStage[i]);
    }
  }
  lucent::info(
      "ctr-load", "stages {} -> {}: {} calls, {} undisplayed fields ({})", first, stage, calls, waited, byStage);
  c.r[psx::cpu::kV0] = static_cast<uint32_t>(stage);
}

} // namespace ctr
