#include "load/load_trace.h"

#include "core.h"
#include "title/native_ownership.h"

#include <lucent/log.h>

namespace ctr {
namespace {

constexpr lucent::Channel kChannel{"ctrload"};

} // namespace

void LoadTrace::observe(Core &core, uint32_t field) {
  if (!kChannel) {
    return;
  }
  const uint32_t stage = core.mem_r32(native::kLoadStage);
  const uint32_t flag = core.mem_r32(native::kRaceFlagPosition) & 0xFFFFu;
  const uint32_t tracker = core.mem_r32(core.r[28] + native::kGameStateGpOffset);
  const uint32_t level = tracker != 0u ? core.mem_r32(tracker + native::kTrackerLevelIdOffset) : 0xFFu;
  const uint32_t mainState = core.mem_r32(core.r[28] + native::kMainStateGpOffset);
  // LOAD_Hub_ReadFile clears the next hub's level pointer; its callback sets it when the three files are in.
  const uint32_t hubArrived = tracker != 0u && core.mem_r32(tracker + native::kTrackerHubLevelPointerOffset) != 0u;
  const uint32_t hubPack = tracker != 0u ? core.mem_r16(tracker + native::kTrackerActiveMempackOffset) : 0xFFFFu;
  if (stage == stage_ && level == level_ && mainState == mainState_ && flag == flag_ && hubArrived == hubArrived_ &&
      hubPack == hubPack_) {
    return;
  }
  stage_ = stage;
  level_ = level;
  mainState_ = mainState;
  flag_ = flag;
  hubArrived_ = hubArrived;
  hubPack_ = hubPack;
  lucent::debug(kChannel,
                "field {} level 0x{:X} main {} stage {} flag {} hub {} pack {}",
                field,
                level,
                mainState,
                static_cast<int32_t>(stage),
                static_cast<int16_t>(flag),
                hubArrived,
                hubPack);
}

} // namespace ctr
