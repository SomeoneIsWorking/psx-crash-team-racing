#pragma once

#include "frame/field_override_scope.h"
#include "save/saved_games.h"

#include <cstdint>
#include <span>
#include <vector>

class Core;

namespace ctr::save {

// The main menu's CONTINUE (ui::TitleMenu holds the row): it takes the menu's own route to the load list and loads the
// newest save there instead of opening the list.
class TitleContinue {
public:
  [[nodiscard]] static std::span<const FieldOverrideBinding> bindings();

  [[nodiscard]] bool hasSave(Core &core);
  // CONTINUE was taken, and the menu's procedure has set ADVENTURE up.
  void choose(Core &core);

private:
  static void onTitleUpdate(Core *core);

  [[nodiscard]] static bool load(Core &core);

  std::vector<SavedGame> kept_;
  bool read_ = false;
  // The title is moving out for CONTINUE.
  bool chosen_ = false;
};

} // namespace ctr::save
