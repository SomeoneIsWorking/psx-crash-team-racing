#pragma once

#include "escape_key.h"
#include "host_input.h"
#include "key_layout.h"
#include "pad_delivery.h"
#include "touch_layout.h"

#include <array>
#include <cstdint>

class Core;

namespace ctr::input {

// The brake key as it reaches a recording, a stick press the game never reads; DriveKeys makes it the game's buttons.
inline constexpr std::uint16_t kBrake = psx::input::kButtonR3;

// The controls on keyboard, controller and touch screen. docs/controls.md gives the reasons.
psx::input::KeyLayout keyLayout();
psx::input::TouchLayout touchLayout();
// Its buttons that mean something now: a race or a menu.
std::uint32_t touchButtonsShown(Core &core);
// What Esc does now (psx::game::GameRuntime::escapeStep), and whether Start ends what is on screen (skippable).
psx::input::EscapeStep escapeStep(Core &core);
bool skippable(Core &core);

// Drive and Brake are one key each on a keyboard and mean two things: gas and brake while a kart is driven, up and down
// in a menu. They arrive as the pad's stick presses, which the game never reads, so a recording holds the player's key,
// and become the game's buttons here.
class DriveKeys {
public:
  // Port 1's packet with the two keys as the buttons they are now; the controller port sends the same.
  psx::input::PadPacket answer(Core &core, const psx::input::PadPacket &packet);
  // The same for one player's active-low buttons, asked once a pad frame; port 0 is player 1.
  std::uint16_t buttons(Core &core, std::uint32_t port, std::uint16_t mask);

private:
  struct Player {
    // Active high. Held when a menu came up over the race: they move nothing in it until pressed again.
    std::uint16_t hidden = 0;
    bool driving = false;
  };
  std::array<Player, psx::input::kMaxPadPorts> players_;
};

} // namespace ctr::input
