#include "ui/options_menu.h"

#include "core.h"
#include "execution/guest_turns.h"
#include "game.h"
#include "save/guest_menu.h"
#include "title/native_ownership.h"

#include <lucent/log.h>

#include <array>
#include <cstdint>

namespace ctr::ui {
namespace {

bool optionsTaken(Core &core, uint32_t menu) {
  if (core.mem_r8(native::kGameTracker + native::kTrackerPauseCooldownOffset) != 0u ||
      core.mem_r16(menu + native::kMenuCallReasonOffset) != native::kMenuCallTaken) {
    return false;
  }
  const int32_t row = save::signedHalf(core, menu + native::kMenuRowSelectedOffset);
  const uint32_t rows = core.mem_r32(menu + native::kMenuRowsOffset);
  return row >= 0 && core.mem_r16(rows + static_cast<uint32_t>(row) * native::kMenuRowBytes) == native::kStringOptions;
}

} // namespace

std::span<const FieldOverrideBinding> OptionsMenu::bindings() {
  static constexpr std::array<FieldOverrideBinding, 1> kBindings{{
      {native::kPauseMenuProc, "pause menu OPTIONS", onPauseMenu},
  }};
  return kBindings;
}

void OptionsMenu::open(Core &core) {
  if (core.writeRollback.armed()) {
    return;
  }
  core.game->rml_overlay.setVisible(true);
  lucent::info("ctr-options", "OPTIONS opens the port's menu");
}

bool OptionsMenu::isOpen(const Core &core) {
  return core.game->rml_overlay.visible();
}

void OptionsMenu::onPauseMenu(Core *core) {
  if (optionsTaken(*core, core->r[psx::cpu::kA0])) {
    open(*core);
    return;
  }
  guest::callOriginalToReturn(*core, native::kPauseMenuProc, "MainFreeze_MenuPtrDefault");
}

} // namespace ctr::ui
