#include "video/level_draw_margins.h"

#include "core.h"
#include "emit_memory.h"
#include "execution/guest_turns.h"
#include "frame/ordering_table_head.h"
#include "game.h"
#include "gp0_primitive_decode.h"
#include "guest_redraw.h"
#include "r3000.h"
#include "record_geometry.h"
#include "title/native_ownership.h"

#include <array>
#include <cstdint>
#include <cstdlib>
#include <lucent/log.h>
#include <span>
#include <vector>

namespace ctr {
namespace {

using psx::present::EmitMemory;

constexpr uint32_t kLinkMask = 0x00FFFFFFu;
constexpr uint32_t kRamBase = 0x80000000u;

// A guest draw whose polygons the view's packed window rejects.
struct WindowedDraw {
  uint32_t entry = 0;
  const char *name = "";
  uint32_t primMemRegister = 0;
  bool centresItself = false; // loads OFX from the view's rect; otherwise it projects with the frame's
  uint32_t views = 1;         // drawn by one call, kPushBufferStride apart from the view argument on
};
constexpr WindowedDraw kLevel{.entry = native::kLevelDraw1P,
                              .name = "DrawLevelOvr1P",
                              .primMemRegister = native::kPrimMemArgumentRegister,
                              .centresItself = true};
constexpr WindowedDraw kSplitLevel{.entry = native::kLevelDraw1P,
                                   .name = "DrawLevelOvr2P",
                                   .primMemRegister = native::kPrimMemArgumentRegister,
                                   .centresItself = true,
                                   .views = 2};
constexpr WindowedDraw kSky{
    .entry = native::kSkyDraw, .name = "DrawSky_Full", .primMemRegister = native::kSkyPrimMemArgumentRegister};

constexpr uint32_t kGteOfx = 24u; // control register, 16.16

// A margin polygon of the wide run: drawn just before `anchor`, the first node older than the call in its bucket.
struct MarginPacket {
  uint32_t anchor = 0;
  std::array<uint32_t, 0xFF> words{};
  std::array<psx::gte::WordPlace, 0xFF> places{};
  uint32_t count = 0;
  uint32_t site = 0;
};

uint32_t linkOf(uint32_t tag) {
  return (tag & kLinkMask) | kRamBase;
}

// A wide-run packet retail's window would reject: wholly left of column 0 or at or right of `width`, once moved
// back by `margin`.
bool marginOnly(std::span<const uint32_t> words, int margin, int width) {
  const auto primitive = psx::gpu::decodePacketPrimitive({.words = words, .places = {}});
  if (!primitive) {
    return false;
  }
  const psx::gpu::RecordRect bounds = psx::gpu::primitiveBounds(*primitive);
  return bounds.x1 - margin <= 0 || bounds.x0 - margin >= width;
}

// Each bucket's chain from its entry runs through the wide run's packets [first, end) to the first older node; the
// margin polygons among them, moved back by `margin`, in walk order.
std::vector<MarginPacket>
collectMargins(const EmitMemory &mem, uint32_t ot, uint32_t first, uint32_t end, int margin, int width) {
  std::vector<MarginPacket> margins;
  for (uint32_t entry = 0; entry < native::kOrderingTableEntries; ++entry) {
    const std::size_t bucketStart = margins.size();
    uint32_t node = linkOf(mem.mem_r32(ot + entry * 4u));
    for (uint32_t guard = 0; node >= first && node < end; ++guard) {
      if (guard > (end - first) / 4u) {
        lucent::error("ctr-level", "a wide chain from entry {} does not leave its packets", entry);
        std::abort();
      }
      const uint32_t tag = mem.mem_r32(node);
      MarginPacket packet;
      packet.count = tag >> 24;
      const auto words = std::span(packet.words.data(), packet.count);
      mem.readWords(node + 4u, words);
      if (marginOnly(words, margin, width)) {
        const std::array<uint32_t, 0xFF> drawn = packet.words;
        if (!psx::gpu::moveVerticesX(words, -margin)) {
          lucent::error("ctr-level", "packet 0x{:08X} holds a command whose vertices cannot move", node);
          std::abort();
        }
        const auto places = std::span(packet.places.data(), packet.count);
        mem.readPlaces(node + 4u, places);
        for (uint32_t word = 0; word < packet.count; ++word) {
          const psx::gte::WordPlace place = places[word];
          if (packet.words[word] != drawn[word] && place.has_value()) {
            places[word] = psx::gte::ProjectedVertex(drawn[word], place.value()).steppedTo(packet.words[word]).place();
          }
        }
        packet.site = mem.placingSite(node + 4u, std::span(drawn.data(), packet.count));
        margins.push_back(packet);
      }
      node = linkOf(tag);
    }
    for (std::size_t i = bucketStart; i < margins.size(); ++i) {
      margins[i].anchor = node;
    }
  }
  return margins;
}

// A view and its ordering table as the call found it.
struct ViewTable {
  uint32_t view = 0;
  uint32_t orderingTable = 0;
  std::array<uint32_t, native::kOrderingTableEntries> heads{};
};

void drawWithMargins(Core &core, const WindowedDraw &draw) {
  const EmitMemory mem(core);
  const std::array<uint32_t, 4> arguments{
      core.r[psx::cpu::kA0], core.r[psx::cpu::kA1], core.r[psx::cpu::kA2], core.r[psx::cpu::kA3]};
  const uint32_t firstView = arguments[native::kViewArgumentRegister - psx::cpu::kA0];
  const uint32_t primMem = arguments[draw.primMemRegister - psx::cpu::kA0];
  const auto &plan = core.game->guestDisplay.plan();
  const int nativeWidth = plan.nativeExtent.width;
  std::vector<ViewTable> views(draw.views);
  bool fullWidth = true;
  for (uint32_t index = 0; index < draw.views; ++index) {
    ViewTable &table = views[index];
    table.view = firstView + index * native::kPushBufferStride;
    table.orderingTable = mem.mem_r32(table.view + native::kViewOrderingTableOffset);
    fullWidth = fullWidth && mem.mem_r16(table.view + native::kViewRectXOffset) == 0u &&
                mem.mem_r16(table.view + native::kViewRectWidthOffset) == nativeWidth;
  }
  const int margin = plan.presentationHorizontalMargin;
  if (!fullWidth || margin <= 0) {
    guest::callOriginalToReturn(core, draw.entry, draw.name);
    return;
  }
  for (ViewTable &table : views) {
    mem.readWords(table.orderingTable, table.heads);
  }
  const uint32_t first = mem.mem_r32(primMem + native::kPrimMemCursorOffset);
  guest::callOriginalToReturn(core, draw.entry, draw.name);

  // The same call again from the same tables and pool with guest time held and each view's rect spanning the drawn
  // columns (OFX, w / 2, moves right by the margin, the packed window reaches the right margin's edge). Every store
  // goes back; the polygons only it drew are read out first.
  std::vector<MarginPacket> margins;
  {
    psx::present::GuestRedraw redraw(core);
    for (const ViewTable &table : views) {
      for (uint32_t entry = 0; entry < table.heads.size(); ++entry) {
        if (mem.mem_r32(table.orderingTable + entry * 4u) != table.heads[entry]) {
          redraw.writeWord(table.orderingTable + entry * 4u, table.heads[entry]);
        }
      }
      redraw.writeHalf(table.view + native::kViewRectWidthOffset, static_cast<uint16_t>(nativeWidth + 2 * margin));
    }
    redraw.writeWord(primMem + native::kPrimMemCursorOffset, first);
    if (!draw.centresItself) {
      core.gte().writeControl(kGteOfx, core.gte().readControl(kGteOfx) + (static_cast<uint32_t>(margin) << 16));
    }
    if (!redraw.run(draw.entry, arguments)) {
      return;
    }
    const uint32_t end = mem.mem_r32(primMem + native::kPrimMemCursorOffset);
    for (const ViewTable &table : views) {
      const auto found = collectMargins(mem, table.orderingTable, first, end, margin, nativeWidth);
      margins.insert(margins.end(), found.begin(), found.end());
    }
  }
  const uint32_t root = orderingTableHead(core, mem.mem_r32(native::kGameTrackerPointer));
  for (const MarginPacket &packet : margins) {
    core.hostPackets.insertBefore(core,
                                  root,
                                  packet.anchor,
                                  {.words = std::span(packet.words.data(), packet.count),
                                   .places = std::span(packet.places.data(), packet.count)},
                                  packet.site);
  }
}

} // namespace

void LevelDrawMargins::draw(Core &core) const {
  drawWithMargins(core, kLevel);
}

void LevelDrawMargins::drawSplit(Core &core) const {
  drawWithMargins(core, kSplitLevel);
}

void LevelDrawMargins::drawSky(Core &core) const {
  drawWithMargins(core, kSky);
}

} // namespace ctr
