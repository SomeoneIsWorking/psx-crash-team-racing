#pragma once

#include "frame/field_override_scope.h"

#include <cstdint>
#include <span>

class Core;

namespace ctr::ui {

// The main menu's rows: the game's own between the port's CONTINUE (while there is a save) and OPTIONS. The menu's
// procedure sees the game's own table, so the port's is taken out for each of its calls.
class TitleMenu {
public:
  [[nodiscard]] static std::span<const FieldOverrideBinding> bindings();

private:
  static void onMainMenu(Core *core);
};

} // namespace ctr::ui
