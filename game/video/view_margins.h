#pragma once

#include "projected_vertex.h"

#include <cstdint>
#include <span>
#include <vector>

class Core;

namespace ctr {

// Everything a race or hub draws of its world in the columns a wide picture shows past retail's 512. Retail leaves out
// what lies outside them in many places: the view's frustum against the level's blocks, an object's box against the
// view, each polygon's window reject, and what a kart that was not drawn goes without (its tyres, its shadow).
//
// So the picture half of MainFrame_RenderFrame runs twice. `capture` runs it from the frustum's build on with the
// views' rects as wide as the picture, guest time held and every store put back, and keeps the packets it linked into
// the views' tables. Retail's own run follows, unchanged. `insert` walks retail's chain beside the kept one, and what
// only the wide run drew goes into retail's place in the order as host packets drawn in the margins alone. One view, or
// two one above the other; three and four are quarters and keep their columns. At 4:3 nothing runs.
class ViewMargins {
public:
  // Whether this frame's views are widened: asked at MainFrame_RenderFrame's entry.
  [[nodiscard]] static bool widens(Core &core);
  // With the guest stopped at native::kFrameViewsStart, which it is again afterwards.
  void capture(Core &core);
  // Once retail's run has linked its picture and before DrawOTag sends it.
  void insert(Core &core);

private:
  // A packet or a table entry of the wide run's chain, in the order DrawOTag walks it.
  struct Node {
    std::uint32_t entry = 0; // the table entry's address, 0 for a packet
    std::uint32_t first = 0; // its words in words_, moved back by the left margin
    std::uint32_t count = 0;
    std::uint32_t site = 0;
    bool margin = false; // reaches a margin
  };

  void keepChain(Core &core, std::uint32_t root);
  void add(Core &core, std::uint32_t root, std::uint32_t before, const Node &node) const;
  [[nodiscard]] bool samePacket(const Node &wide, std::span<const std::uint32_t> retail) const;

  std::vector<Node> chain_;
  std::vector<std::uint32_t> words_;
  std::vector<psx::gte::WordPlace> places_;
  int margin_ = 0;
  int width_ = 0;
  bool captured_ = false;
};

} // namespace ctr
