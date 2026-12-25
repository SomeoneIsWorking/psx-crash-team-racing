#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <string_view>

class Core;

namespace ctr {

// What the menus and the adventure's warp pads choose before a race: its mode and how many people play it.
struct RaceSetup {
  enum class Mode : uint8_t { TimeTrial, Arcade, Versus, Battle, Trophy, Token, Relic, Crystal, Boss, Cup, GemCup };
  static constexpr std::array<std::string_view, 11> kModeNames{
      "trial", "arcade", "vs", "battle", "trophy", "token", "relic", "crystal", "boss", "cup", "gemcup"};

  Mode mode = Mode::Arcade;
  uint32_t players = 1;
  uint32_t level = 0;

  // Why the game has no such race; empty when it does.
  [[nodiscard]] std::string refusal() const;
  // Stores the choice as the game's own menus do; the level load that follows takes the mode bits up.
  void store(Core &core, uint32_t tracker) const;

private:
  [[nodiscard]] bool adventure() const;
};

// Puts each person's kart on the track's middle line, at checkpoint `index` of the level (it wraps), headed on.
std::string placeAtCheckpoint(Core &core, uint32_t index);

} // namespace ctr
