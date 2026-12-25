#include "video/mask_drop.h"

#include "core.h"
#include "execution/guest_turns.h"
#include "r3000.h"
#include "title/native_ownership.h"

#include <array>
#include <cstdint>

namespace ctr {
namespace {

void drawWhole(Core *core) {
  Core &c = *core;
  const uint32_t driver = c.r[psx::cpu::kA1];
  guest::callOriginalToReturn(c, native::kVehRevEngineInit, "VehStuckProc_RevEngine_Init");
  if (c.mem_r8(driver + native::kDriverMaskCarriesOffset) == 0u) {
    return;
  }
  const uint32_t flags = c.mem_r32(driver + native::kDriverInstanceOffset) + native::kInstanceFlagsOffset;
  c.mem_w32(flags, c.mem_r32(flags) & ~native::kInstanceReflective);
}

constexpr std::array<FieldOverrideBinding, 1> kBindings{{
    {.address = native::kVehRevEngineInit, .name = "VehStuckProc_RevEngine_Init", .function = drawWhole},
}};

} // namespace

std::span<const FieldOverrideBinding> MaskDrop::bindings() {
  return kBindings;
}

} // namespace ctr
