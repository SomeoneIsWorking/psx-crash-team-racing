#include "video/split_screen_bars.h"

#include "core.h"
#include "frame/ordering_table_head.h"
#include "game.h"
#include "title/native_ownership.h"

#include <array>
#include <cstdint>

namespace ctr {
namespace {

constexpr uint32_t kBlackPolyF4 = 0x28000000u;
// The rows of retail's bar between the upper and the lower views.
constexpr int32_t kBarTop = 0x6A;
constexpr int32_t kBarBottom = 0x6E;
constexpr uint32_t kViewsOverWidth = 2u;

uint32_t corner(int32_t x, int32_t y) {
  return static_cast<uint32_t>(static_cast<uint16_t>(x)) | (static_cast<uint32_t>(static_cast<uint16_t>(y)) << 16);
}

} // namespace

void SplitScreenBars::draw(Core &core) const {
  const auto &plan = core.game->guestDisplay.plan();
  const int32_t margin = plan.presentationHorizontalMargin;
  const uint32_t tracker = core.mem_r32(native::kGameTrackerPointer);
  const uint32_t players = core.mem_r8(tracker + native::kTrackerPlayerCountOffset);
  if (margin <= 0 || players < 2u) {
    return;
  }
  const bool quarters = players > kViewsOverWidth;
  const int32_t top = quarters ? 0 : kBarTop;
  const int32_t bottom = quarters ? plan.nativeExtent.height : kBarBottom;
  const int32_t width = plan.nativeExtent.width;
  const uint32_t bucket = core.mem_r32(tracker + native::kTrackerHudOrderingTableOffset) + native::kSplitBarBucket * 4u;
  const std::array<std::array<int32_t, 2>, 2> strips{{{-margin, 0}, {width, width + margin}}};
  for (const auto &[left, right] : strips) {
    const std::array<uint32_t, 5> bar{
        kBlackPolyF4, corner(left, top), corner(right, top), corner(left, bottom), corner(right, bottom)};
    core.hostPackets.insertBefore(core, orderingTableHead(core, tracker), bucket, bar);
  }
}

} // namespace ctr
