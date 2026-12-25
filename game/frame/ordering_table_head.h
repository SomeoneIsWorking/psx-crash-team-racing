#pragma once

#include "core.h"
#include "guest_redraw.h"
#include "title/native_ownership.h"

#include <cstdint>

namespace ctr {

// The entry DrawOTag starts the frame's walk at: push buffer 0's table, last entry (ClearOTagR order). The HUD's
// table links in after the views', so this walk draws it too.
[[nodiscard]] inline uint32_t orderingTableHead(Core &core, uint32_t tracker) {
  return core.mem_r32(tracker + native::kTrackerOrderingTableOffset) + native::kOrderingTableHeadOffset;
}

// What a redraw writes most, the free part of the frame's packet memory and the views' tables: one copy puts it back,
// where each store on its own would be logged.
inline void restorePictureWhole(Core &core, psx::present::GuestRedraw &redraw, uint32_t tracker) {
  const uint32_t packets = core.mem_r32(tracker + native::kTrackerBackBufferOffset) + native::kBackBufferPrimMemOffset;
  const uint32_t cursor = core.mem_r32(packets + native::kPrimMemCursorOffset);
  const uint32_t end = core.mem_r32(packets + native::kPrimMemEndOffset);
  if (cursor < end) {
    redraw.restoreWhole({cursor, end - cursor});
  }
  const uint32_t views = core.mem_r8(tracker + native::kTrackerPlayerCountOffset);
  for (uint32_t view = 0; view < views; ++view) {
    redraw.restoreWhole({core.mem_r32(tracker + native::kTrackerPushBufferOffset + view * native::kPushBufferStride +
                                      native::kViewOrderingTableOffset),
                         native::kOrderingTableEntries * 4u});
  }
}

} // namespace ctr
