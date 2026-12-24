#pragma once

#include "frame/field_override_scope.h"

#include <span>

class Core;

namespace ctr::ui {

// The game's OPTIONS, from every pause menu and from the main menu: the port's menu (assets/menu), over the screen it
// was chosen on, which is there again when it closes. Retail's own options screen is no longer opened
// (docs/plans/0056).
class OptionsMenu {
public:
  [[nodiscard]] static std::span<const FieldOverrideBinding> bindings();

  static void open(Core &core);
  [[nodiscard]] static bool isOpen(const Core &core);

private:
  static void onPauseMenu(Core *core);
};

} // namespace ctr::ui
