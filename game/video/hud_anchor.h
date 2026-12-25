#pragma once

#include "frame/field_override_scope.h"

#include <cstdint>
#include <span>
#include <vector>

class Core;

namespace ctr {

// The race HUD at the screen's edges: each element's packets, wholly left or right of the centre column, move to that
// edge of the drawn picture (psxport anchorHudElement); one across the centre stays. The elements are
// UI_RenderFrame_Racing's drawers, and the text and GT4 calls it makes itself (the big position number, the turbo
// count), UI_RenderFrame_CrystChall's clock and count, and UI_RenderFrame_AdvHub's relic and trophy counts; its key
// count (UI_DrawNumKey) is left alone, since the key and its number together lie across the centre. The rank suffix,
// the wumpa count and the two hub counts lead a group: the HUD instance beside it (the rank digit, the fruit, the relic
// or trophy), drawn later in the frame by RenderBucket_Execute, takes the same shift. Each player of a split screen has
// a rank and a wumpa count. Three and four views stay at their 4:3 places with nothing drawn beside them, and so does
// their HUD. Guest RAM keeps the authored 4:3 layout.
class HudAnchor final {
public:
  // A 2D element and the HUD instance drawn beside it.
  enum class Group : uint8_t { Rank, Wumpa, Relic, Trophy, Crystal, Count };

  // The element drawers and the instance pass the frame driver owns for each field.
  [[nodiscard]] static std::span<const FieldOverrideBinding> bindings();

  // The columns `group`'s 2D element of `driver` moved this frame.
  void shiftGroup(Group group, uint32_t driver, int dx);
  // RenderBucket_Execute: the guest's call, then each shifted group's instance packets moved with its element.
  void drawInstances(Core &core);

private:
  struct Shift {
    Group group = Group::Count;
    uint32_t driver = 0;
    int dx = 0;
  };
  std::vector<Shift> shifts_;
};

} // namespace ctr
