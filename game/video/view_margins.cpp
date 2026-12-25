#include "video/view_margins.h"

#include "core.h"
#include "emit_memory.h"
#include "frame/ordering_table_head.h"
#include "game.h"
#include "gp0_primitive_decode.h"
#include "guest_redraw.h"
#include "title/native_ownership.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <lucent/log.h>

namespace ctr {
namespace {

using psx::present::EmitMemory;

constexpr uint32_t kLinkMask = 0x00FFFFFFu;
constexpr uint32_t kLinkEnd = 0x00FFFFFFu;
constexpr uint32_t kRamBase = 0x80000000u;
constexpr uint32_t kPacketWords = 0xFFu;
// Longer than any frame's chain; a longer walk goes round in a circle.
constexpr uint32_t kChainLimit = 0x40000u;
constexpr uint32_t kGteOfx = 24u; // control register, 16.16
constexpr uint32_t kFullWidthViews = 2u;
// The GTE's bounds of a projected column.
constexpr int kLeastColumn = -1024;
constexpr int kMostColumn = 1023;

uint32_t viewAt(uint32_t tracker, uint32_t index) {
  return tracker + native::kTrackerPushBufferOffset + index * native::kPushBufferStride;
}

// The tables of the frame's views, in which its world is drawn, and the HUD's, which ends them.
struct Tables {
  explicit Tables(const EmitMemory &mem) {
    const uint32_t tracker = mem.mem_r32(native::kGameTrackerPointer);
    views = mem.mem_r8(tracker + native::kTrackerPlayerCountOffset);
    for (uint32_t index = 0; index < views && index < kFullWidthViews; ++index) {
      first[index] = mem.mem_r32(viewAt(tracker, index) + native::kViewOrderingTableOffset);
    }
    hud = views == 1u ? first[0] : std::min(first[0], first[1]);
    hud -= native::kHudTableBytes;
  }
  [[nodiscard]] bool isEntry(uint32_t node) const {
    for (uint32_t index = 0; index < views; ++index) {
      if (node - first[index] < native::kOrderingTableEntries * 4u) {
        return true;
      }
    }
    return false;
  }
  [[nodiscard]] bool isHud(uint32_t node) const {
    return node - hud < native::kHudTableBytes;
  }

  std::array<uint32_t, kFullWidthViews> first{};
  uint32_t views = 0;
  uint32_t hud = 0; // right below the last view's
};

// Each node of the chain from `root` through the views' tables: `visit(node, tag, isEntry)`.
template <class Visit> void walkViews(const EmitMemory &mem, uint32_t root, Visit &&visit) {
  const Tables tables(mem);
  uint32_t node = root;
  for (uint32_t walked = 0; !tables.isHud(node); ++walked) {
    if (walked == kChainLimit) {
      lucent::error("ctr-margins", "the chain from 0x{:08X} has no end", root);
      std::abort();
    }
    const uint32_t tag = mem.mem_r32(node);
    visit(node, tag, tables.isEntry(node));
    if ((tag & kLinkMask) == kLinkEnd) {
      return;
    }
    node = (tag & kLinkMask) | kRamBase;
  }
}

int column(uint32_t word) {
  return static_cast<int16_t>(word & 0xFFFFu);
}

bool atBound(int x) {
  return x <= kLeastColumn || x >= kMostColumn;
}

} // namespace

bool ViewMargins::widens(Core &core) {
  const auto &plan = core.game->guestDisplay.plan();
  const uint32_t tracker = core.mem_r32(native::kGameTrackerPointer);
  const uint32_t players = core.mem_r8(tracker + native::kTrackerPlayerCountOffset);
  if (plan.presentationHorizontalMargin <= 0 || players == 0u || players > kFullWidthViews ||
      (core.mem_r32(tracker + native::kTrackerRenderFlagsOffset) & native::kRenderWorldFlags) == 0u) {
    return false;
  }
  for (uint32_t index = 0; index < players; ++index) {
    const uint32_t view = viewAt(tracker, index);
    if (core.mem_r16(view + native::kViewRectXOffset) != 0u ||
        core.mem_r16(view + native::kViewRectWidthOffset) != plan.nativeExtent.width) {
      return false;
    }
  }
  return true;
}

void ViewMargins::capture(Core &core) {
  const auto &plan = core.game->guestDisplay.plan();
  margin_ = plan.presentationHorizontalMargin;
  width_ = plan.nativeExtent.width;
  const uint32_t tracker = core.mem_r32(native::kGameTrackerPointer);
  const uint32_t players = core.mem_r8(tracker + native::kTrackerPlayerCountOffset);

  psx::present::GuestRedraw redraw(core);
  restorePictureWhole(core, redraw, tracker);
  // Its owner carries the gradient's bands into both margins by itself, and the bars between two views with them.
  constexpr std::array<uint32_t, 1> kOwnMargins{native::kSkyGlowDraw};
  redraw.applied(kOwnMargins);
  for (uint32_t index = 0; index < players; ++index) {
    redraw.writeHalf(viewAt(tracker, index) + native::kViewRectWidthOffset,
                     static_cast<uint16_t>(width_ + 2 * margin_));
  }
  // A drawer that takes the centre of projection as the frame left it, not from the view.
  core.gte().writeControl(kGteOfx, core.gte().readControl(kGteOfx) + (static_cast<uint32_t>(margin_) << 16));
  // The HUD is drawn between the two stretches and has its own place in a wide picture.
  captured_ = redraw.resumeTo(native::kFrameOwner, native::kFrameViewsStart, native::kFrameHudStart) &&
              redraw.resumeTo(native::kFrameOwner, native::kFrameHudEnd, native::kFrameCardPoll);
  if (captured_) {
    keepChain(core, orderingTableHead(core, tracker));
  }
}

void ViewMargins::keepChain(Core &core, uint32_t root) {
  const EmitMemory mem(core);
  chain_.clear();
  words_.clear();
  places_.clear();
  walkViews(mem, root, [&](uint32_t node, uint32_t tag, bool isEntry) {
    const uint32_t count = tag >> 24;
    if (isEntry) {
      chain_.push_back({.entry = node});
      return;
    }
    if (count == 0u) {
      return; // an entry of an object's own range
    }
    std::array<uint32_t, kPacketWords> drawn{};
    const auto stored = std::span(drawn).first(count);
    mem.readWords(node + 4u, stored);
    Node packet{.first = static_cast<uint32_t>(words_.size()), .count = count};
    words_.insert(words_.end(), stored.begin(), stored.end());
    places_.resize(words_.size());
    const auto words = std::span(words_).subspan(packet.first, count);
    const psx::gpu::PacketColumns columns =
        psx::gpu::moveVerticesX(words, -margin_) ? psx::gpu::packetColumns(words) : psx::gpu::PacketColumns{};
    // What covers the whole width is retail's fade or backdrop, whose margins psxport fills.
    packet.margin = !columns.empty() && (columns.left < 0 || columns.right > width_) &&
                    (columns.left > 0 || columns.right < width_);
    if (packet.margin) {
      const auto places = std::span(places_).subspan(packet.first, count);
      mem.readPlaces(node + 4u, places);
      for (uint32_t word = 0; word < count; ++word) {
        const psx::gte::WordPlace place = places[word];
        if (words[word] != drawn[word] && place.has_value()) {
          places[word] = psx::gte::ProjectedVertex(drawn[word], place.value()).steppedTo(words[word]).place();
        }
      }
      packet.site = mem.placingSite(node + 4u, stored);
    }
    chain_.push_back(packet);
  });
}

bool ViewMargins::samePacket(const Node &wide, std::span<const uint32_t> retail) const {
  if (wide.count != retail.size()) {
    return false;
  }
  const auto words = std::span(words_).subspan(wide.first, wide.count);
  // A drawer that does not centre its picture in the view drew the same columns in both runs.
  const auto same = [&](int shift) {
    for (std::size_t word = 0; word < words.size(); ++word) {
      if (words[word] == retail[word]) {
        continue;
      }
      if ((words[word] ^ retail[word]) >> 16 != 0u) {
        return false;
      }
      const int x = column(retail[word]);
      const int moved = column(words[word]);
      if (x != moved + shift && !atBound(x) && !atBound(moved + margin_)) {
        return false;
      }
    }
    return true;
  };
  return same(0) || same(margin_);
}

void ViewMargins::add(Core &core, uint32_t root, uint32_t before, const Node &node) const {
  core.hostPackets.insertBefore(core,
                                root,
                                before,
                                {.words = std::span(words_).subspan(node.first, node.count),
                                 .places = std::span(places_).subspan(node.first, node.count),
                                 .marginsOnly = true},
                                node.site);
}

void ViewMargins::insert(Core &core) {
  if (!captured_) {
    return;
  }
  captured_ = false;
  const EmitMemory mem(core);
  const uint32_t root = orderingTableHead(core, mem.mem_r32(native::kGameTrackerPointer));
  auto next = chain_.begin();
  // What the wide run drew from `next` up to `end`, which retail did not.
  const auto addUpTo = [&](std::vector<Node>::iterator end, uint32_t before) {
    for (; next != end; ++next) {
      if (next->margin) {
        add(core, root, before, *next);
      }
    }
  };
  walkViews(mem, root, [&](uint32_t node, uint32_t tag, bool isEntry) {
    const uint32_t count = tag >> 24;
    if (isEntry) {
      const auto entry = std::find_if(next, chain_.end(), [node](const Node &wide) {
        return wide.entry == node;
      });
      if (entry != chain_.end()) {
        addUpTo(entry, node);
        ++next;
      }
      return;
    }
    if (count == 0u) {
      return;
    }
    std::array<uint32_t, kPacketWords> drawn{};
    const auto retail = std::span(drawn).first(count);
    mem.readWords(node + 4u, retail);
    // Retail's packets are the wide run's less the ones it left out, in the same order; one the wide run lacks (drawn
    // after the world) has no place among them.
    for (auto wide = next; wide != chain_.end() && wide->entry == 0u; ++wide) {
      if (samePacket(*wide, retail)) {
        addUpTo(wide, node);
        ++next;
        return;
      }
    }
  });
}

} // namespace ctr
