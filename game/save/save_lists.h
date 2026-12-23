#pragma once

#include "frame/field_override_scope.h"
#include "save/saved_games.h"

#include <cstdint>
#include <optional>
#include <span>
#include <vector>

class Core;

namespace ctr::save {

// The game's save lists (SelectProfile) as a list of saves:
// - loading lists the places of the save file and the autosaves together, newest first, four on the screen at a time;
//   the four are put in the save file in memory for the length of the menu's call, so the game's own code draws, takes
//   and loads them;
// - each game carries its hub and its time;
// - a new adventure takes the first free place by itself, and is asked for one only when all four are taken;
// - SAVE COMPLETED stays for a moment instead of two seconds.
class SaveLists {
public:
  [[nodiscard]] static std::span<const FieldOverrideBinding> bindings();

private:
  static void onOpen(Core *core);
  static void onRun(Core *core);
  static void onInput(Core *core);
  static void onDrawGame(Core *core);
  static void onStartCardAction(Core *core);

  struct State {
    bool open = false;
    // The save on the first of the four boxes.
    uint32_t first = 0;
    // What the player took, until the menu leaves for the level.
    std::optional<SavedGame> taken;
  };

  void runList(Core &core, uint32_t menu);
  void writeWindow(Core &core) const;
  void drawPage(Core &core) const;
  [[nodiscard]] uint32_t visible() const;

  std::vector<SavedGame> kept_;
  State state_;
  // The state the frame's own call of the menu started from: the in-betweens run the menu again from there.
  State before_;
  // The list of the running call.
  std::vector<SavedGame> list_;
  bool listing_ = false;
};

} // namespace ctr::save
