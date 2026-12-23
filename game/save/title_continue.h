#pragma once

#include "frame/field_override_scope.h"
#include "save/saved_games.h"

#include <cstdint>
#include <span>
#include <vector>

class Core;

namespace ctr::save {

// CONTINUE at the head of the main menu while there is a save: it takes the menu's own route to the load list and
// loads the newest save there instead of opening the list. The menu's procedure sees the game's own rows, so the
// port's table is taken out for each of its calls.
class TitleContinue {
public:
  [[nodiscard]] static std::span<const FieldOverrideBinding> bindings();

private:
  static void onMainMenu(Core *core);
  static void onTitleUpdate(Core *core);

  void runMainMenu(Core &core);
  [[nodiscard]] bool hasSave(Core &core);
  [[nodiscard]] static bool load(Core &core);

  std::vector<SavedGame> kept_;
  bool read_ = false;
  // The title is moving out for CONTINUE.
  bool chosen_ = false;
};

} // namespace ctr::save
