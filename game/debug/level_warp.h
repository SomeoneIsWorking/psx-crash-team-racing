#pragma once

#include "debug/race_setup.h"

#include <cstdint>
#include <optional>
#include <string>

class Core;

namespace ctr {

// A debug arrival armed between fields and applied at the next field start through the guest's own owners: a track or
// an adventure hub through the level-load request that main-loop state 3 consumes, or a hub link or swap through the
// step flags LOAD_Hub_Main reads each frame.
class LevelWarp {
public:
  // Arms a level the debug menu checked against legal(); the returned text answers the client.
  std::string arm(uint32_t level);
  // A race the menus or the adventure would set up, from any place the warp is legal.
  std::string armRace(const RaceSetup &race);
  // A driver standing in hub link `link` (0..2): LOAD_Hub_Main queues the connected hub's files.
  std::string armHubLink(uint32_t link, bool thenSwap);
  // The swap trigger: LOAD_Hub_Main swaps to the hub the last link queued.
  std::string armHubSwap();
  // Raises the armed request once the scene still allows one; returns the level requested (0 for a hub step).
  std::optional<uint32_t> apply(Core &core);

  // A race, an adventure hub or the main menu is running and the guest has no load of its own pending.
  static bool legal(Core &core);

private:
  enum class Step : uint8_t { Level, Race, HubLink, HubSwap };
  struct Request {
    Step step;
    uint32_t value;
  };
  std::optional<Request> armed_;
  RaceSetup race_;
  // The swap trigger the field after a link, as a driver crossing a seam in one frame would raise it.
  bool swapAfterLink_ = false;
};

} // namespace ctr
