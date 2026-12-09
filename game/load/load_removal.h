#pragma once

#include <cstdint>

class Core;

namespace ctr {

// Loading removal for the state-3 level loads: the flag cover is taken as arrived when the load is requested, and
// LOAD_TenStages runs its stages back to back inside one field instead of one stage per displayed field.
class LoadRemoval {
public:
  [[nodiscard]] static bool enabled();
  // 0x8003CFC0: retail's request, then the flag's own arrived transition for the wait state -4 would hold.
  static void onRequestLevelLoad(Core *core);
  // 0x80033610: the stages to their end, a wait that needs a field spent as an undisplayed field.
  static void onTenStages(Core *core);
};

} // namespace ctr
