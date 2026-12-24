#pragma once

#include "key_layout.h"
#include "pad_delivery.h"
#include "touch_layout.h"

#include <cstdint>

class Core;

namespace ctr::input {

// The controls on keyboard, controller and touch screen. docs/controls.md gives the reasons.
psx::input::KeyLayout keyLayout();
psx::input::TouchLayout touchLayout();

// Drive and Brake are one key each on a keyboard and mean two things: gas and brake while a kart is driven, up and down
// in a menu. They arrive as the pad's stick presses, which the game never reads, so a recording holds the player's key,
// and become the game's buttons here.
class DriveKeys {
public:
  // Port 1's packet with the two keys as the buttons they are now; the controller port sends the same.
  psx::input::PadPacket answer(Core &core, const psx::input::PadPacket &packet);

private:
  // Active high. Held when a menu came up over the race: they move nothing in it until pressed again.
  std::uint16_t hidden_ = 0;
  bool driving_ = false;
};

} // namespace ctr::input
