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
  lucent::info("ctr-load", "stages {} -> {}: {} calls, {} undisplayed fields ({})", first, stage, calls, waited, byStage);
  c.r[psx::cpu::kV0] = static_cast<uint32_t>(stage);
}

} // namespace ctr
