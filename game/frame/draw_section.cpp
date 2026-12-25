#include "frame/draw_section.h"

#include "core.h"
#include "frame/ordering_table_head.h"
#include "guest_redraw.h"
#include "runtime/session.h"
#include "title/native_ownership.h"

#include <algorithm>
#include <array>
#include <span>

namespace ctr {

std::optional<std::uint32_t> DrawSection::draw(Core &core, psx::present::GuestRedraw &redraw) const {
  const std::uint32_t tracker = core.mem_r32(native::kGameTrackerPointer);
  const std::array<std::uint32_t, 2> arguments{tracker, core.mem_r32(native::kGamepadsPointer)};
  restorePictureWhole(core, redraw, tracker);
  ViewMargins &margins = session(core).viewMargins;
  const bool wide = ViewMargins::widens(core);
  // The card poll's events belong to the real frame.
  const std::array<psx::present::GuestRedraw::Skip, 2> skips{
      {{.at = native::kFrameViewsStart,
        .resume = native::kFrameViewsStart,
        .host =
            [&] {
              margins.capture(core);
            }},
       {.at = native::kFrameCardPoll, .resume = native::kFrameCardPollEnd}}};
  if (!redraw.dispatchTo(
          native::kFrameOwner, native::kFrameDrawEnd, arguments, std::span(skips).subspan(wide ? 0u : 1u))) {
    return std::nullopt;
  }
  margins.insert(core);
  const std::uint32_t head = orderingTableHead(core, tracker);
  if (std::ranges::find(heads_, head) == heads_.end()) {
    heads_ = {heads_[1], head};
  }
  return head;
}

bool DrawSection::linked(std::uint32_t head) const {
  return head != 0u && std::ranges::find(heads_, head) != heads_.end();
}

} // namespace ctr
