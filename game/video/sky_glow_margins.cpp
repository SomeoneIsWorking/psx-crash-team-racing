#include "video/sky_glow_margins.h"

#include "core.h"
#include "emit_memory.h"
#include "execution/guest_turns.h"
#include "frame/ordering_table_head.h"
#include "game.h"
#include "r3000.h"
#include "title/native_ownership.h"
#include "video/trig_table.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <span>

namespace ctr {
namespace {

using psx::present::EmitMemory;

constexpr uint32_t kLinkMask = 0x00FFFFFFu;
constexpr uint32_t kRamBase = 0x80000000u;
constexpr uint32_t kColourMask = 0x00FFFFFFu;
constexpr uint32_t kPolyG4 = 0x38000000u;
constexpr uint32_t kPolyF4 = 0x28000000u;
constexpr int32_t kLevelPitch = 0x800;

// The horizon in the view: its row at the middle column, and how far it drops from there to the right edge.
struct Horizon {
  int32_t centre = 0;
  int32_t tilt = 0;
  int32_t width = 0;

  // The row at column `x` of the line `above` rows over the horizon.
  [[nodiscard]] int32_t row(int32_t above, int32_t x) const {
    return centre - above - tilt + 2 * tilt * x / width;
  }
};

Horizon readHorizon(const EmitMemory &mem, uint32_t view) {
  const auto half = [&](uint32_t offset) {
    return static_cast<int32_t>(static_cast<int16_t>(mem.mem_r16(view + offset)));
  };
  const auto roll = static_cast<uint32_t>(half(native::kViewRollOffset));
  const int32_t divisor = cosine(mem, roll);
  const int32_t slope = sine(mem, roll) * 4096 / (divisor == 0 ? 1 : divisor);
  return {.centre =
              (half(native::kViewPitchOffset) - kLevelPitch) * 120 / 1024 + half(native::kViewRectHeightOffset) / 2,
          .tilt = -((slope * 256) >> 12) / 2,
          .width = half(native::kViewRectWidthOffset)};
}

uint32_t packXy(int32_t x, int32_t y) {
  return static_cast<uint32_t>(static_cast<uint16_t>(x)) | (static_cast<uint32_t>(static_cast<uint16_t>(y)) << 16);
}

uint32_t mixColour(uint32_t from, uint32_t to, int32_t part, int32_t whole) {
  uint32_t mixed = 0;
  for (uint32_t shift = 0; shift < 24u; shift += 8u) {
    const auto a = static_cast<int32_t>((from >> shift) & 0xFFu);
    const auto b = static_cast<int32_t>((to >> shift) & 0xFFu);
    mixed |= static_cast<uint32_t>(a + (b - a) * part / whole) << shift;
  }
  return mixed;
}

} // namespace

void SkyGlowMargins::draw(Core &core) const {
  const EmitMemory mem(core);
  const uint32_t bands = core.r[psx::cpu::kA0];
  const uint32_t view = core.r[psx::cpu::kA1];
  const uint32_t bucket = core.r[psx::cpu::kA3];
  const auto &plan = core.game->guestDisplay.plan();
  const int32_t margin = plan.presentationHorizontalMargin;
  const Horizon horizon = readHorizon(mem, view);
  const uint32_t older = (mem.mem_r32(bucket) & kLinkMask) | kRamBase;
  guest::callOriginalToReturn(core, native::kSkyGlowDraw, "CAM_SkyboxGlow");
  if (margin <= 0 || mem.mem_r16(view + native::kViewRectXOffset) != 0u || horizon.width != plan.nativeExtent.width) {
    return;
  }

  const uint32_t tracker = mem.mem_r32(native::kGameTrackerPointer);
  const uint32_t root = orderingTableHead(core, tracker);
  const uint32_t above =
      mem.mem_r32(mem.mem_r32(tracker + native::kTrackerLevelPointerOffset) + native::kLevelGlowClearColourOffset);
  const std::array<std::array<int32_t, 2>, 2> strips{{{-margin, 0}, {horizon.width, horizon.width + margin}}};
  // The call puts each packet at the bucket's head, so the last band is walked first and the fill over band 0 before
  // band 0 itself.
  for (uint32_t index = native::kSkyGlowBandCount; index-- > 0u;) {
    const uint32_t band = bands + index * native::kSkyGlowBandBytes;
    const auto from = static_cast<int32_t>(static_cast<int16_t>(mem.mem_r16(band)));
    const auto to = static_cast<int32_t>(static_cast<int16_t>(mem.mem_r16(band + native::kSkyGlowToOffset)));
    const uint32_t colourFrom = mem.mem_r32(band + native::kSkyGlowFromColourOffset) & kColourMask;
    const uint32_t colourTo = mem.mem_r32(band + native::kSkyGlowToColourOffset) & kColourMask;
    const int32_t height = from - to;
    for (const auto &[x0, x1] : strips) {
      const std::array<int32_t, 2> top{horizon.row(from, x0), horizon.row(from, x1)};
      if (index == 0u && (above & ~kColourMask) != 0u && std::max(top[0], top[1]) > 0) {
        const int32_t start = std::min({0, top[0], top[1]});
        const std::array<uint32_t, 5> fill{kPolyF4 | (above & kColourMask),
                                           packXy(x0, start),
                                           packXy(x1, start),
                                           packXy(x0, top[0]),
                                           packXy(x1, top[1])};
        core.hostPackets.insertBefore(core, root, older, fill);
      }
      // The band from its first line that reaches the picture; the GPU drops a polygon over 511 rows tall.
      const int32_t hidden = std::max(0, -std::max(top[0], top[1]));
      if (hidden >= height) {
        continue;
      }
      const uint32_t first = mixColour(colourFrom, colourTo, hidden, height);
      const std::array<uint32_t, 8> gradient{kPolyG4 | first,
                                             packXy(x0, top[0] + hidden),
                                             first,
                                             packXy(x1, top[1] + hidden),
                                             colourTo,
                                             packXy(x0, top[0] + height),
                                             colourTo,
                                             packXy(x1, top[1] + height)};
      core.hostPackets.insertBefore(core, root, older, gradient);
    }
  }
}

} // namespace ctr
