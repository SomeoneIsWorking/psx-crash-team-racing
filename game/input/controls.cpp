#include "input/controls.h"

#include "core.h"
#include "game.h"
#include "host_input.h"
#include "title/native_ownership.h"

#include <SDL3/SDL_scancode.h>

#include <array>

namespace ctr::input {
namespace {

using namespace psx::input;

constexpr std::uint16_t kDrive = kButtonL3;
constexpr std::uint16_t kBrake = kButtonR3;

// A prompt shows the first action of its button that has a key, so Confirm and Back carry the menu keys.
constexpr std::array kLayout{
    KeyBinding{"up", "Up, Throw Ahead (hold)", kButtonUp, {}, {kPadUp}},
    KeyBinding{"down", "Down, Throw Behind (hold)", kButtonDown, {}, {kPadDown}},
    KeyBinding{"left", "Steer Left", kButtonLeft, {SDL_SCANCODE_A, SDL_SCANCODE_LEFT}, {kPadLeft}},
    KeyBinding{"right", "Steer Right", kButtonRight, {SDL_SCANCODE_D, SDL_SCANCODE_RIGHT}, {kPadRight}},
    KeyBinding{"drive", "Drive, Menu Up", kDrive, {SDL_SCANCODE_W, SDL_SCANCODE_UP}, {}},
    KeyBinding{"brake", "Brake and Reverse, Menu Down", kBrake, {SDL_SCANCODE_S, SDL_SCANCODE_DOWN}, {kPadLeftTrigger}},
    KeyBinding{"accelerate",
               "Confirm, Accelerate",
               kButtonCross,
               {SDL_SCANCODE_RETURN, SDL_SCANCODE_KP_ENTER},
               {kPadSouth, kPadRightTrigger}},
    KeyBinding{"back", "Back, Brake", kButtonSquare, {SDL_SCANCODE_BACKSPACE}, {kPadWest}},
    KeyBinding{"hop", "Hop, Slide", kButtonR1, {SDL_SCANCODE_SPACE}, {kPadRightShoulder}},
    KeyBinding{
        "slide_boost", "Hop, Slide Boost", kButtonL1, {SDL_SCANCODE_LSHIFT, SDL_SCANCODE_RSHIFT}, {kPadLeftShoulder}},
    KeyBinding{"use_item", "Use Item", kButtonCircle, {SDL_SCANCODE_E, SDL_SCANCODE_LCTRL}, {kPadEast}},
    KeyBinding{"throw_ahead", "Throw Item Ahead", kButtonCircle | kButtonUp, {SDL_SCANCODE_R}, {}},
    KeyBinding{"throw_behind", "Throw Item Behind", kButtonCircle | kButtonDown, {SDL_SCANCODE_Q}, {}},
    KeyBinding{"look_behind", "Look Behind", kButtonR2, {SDL_SCANCODE_C}, {kPadRightStick}},
    KeyBinding{"camera", "Change Camera", kButtonL2, {SDL_SCANCODE_V}, {kPadBack}},
    KeyBinding{"map", "Map or Speed, Skip Talk", kButtonTriangle, {SDL_SCANCODE_M, SDL_SCANCODE_TAB}, {kPadNorth}},
    KeyBinding{"pause", "Pause", kButtonStart, {SDL_SCANCODE_P}, {kPadStart}},
};

// The gas stays on after a tap: the thumb that would hold it hops, slides and throws. The boost lies
// above the hop: a finger stays with the button it landed on, so the thumb holds a slide and the forefinger taps.
constexpr std::array kTouch{
    TouchButton{"drive", "direction_up", kDrive, TouchCorner::BottomRight, 0.9F, 2.75F, 1.3F, false, true},
    TouchButton{"brake", "direction_down", kBrake, TouchCorner::BottomRight, 3.95F, 0.6F, 1.0F},
    TouchButton{"hop", "jump", kButtonR1, TouchCorner::BottomRight, 1.0F, 1.1F, 1.5F},
    TouchButton{"slide_boost", "turbo", kButtonL1, TouchCorner::BottomRight, 2.45F, 2.4F, 1.3F},
    TouchButton{"use_item", "power2", kButtonCircle, TouchCorner::BottomRight, 2.5F, 0.85F, 1.2F},
    TouchButton{"look_behind", "view", kButtonR2, TouchCorner::BottomRight, 3.65F, 1.9F, 0.9F},
    TouchButton{"pause", "pause", kButtonStart, TouchCorner::TopRight, 0.4F, 0.4F, 0.8F},
    TouchButton{"map", "map", kButtonTriangle, TouchCorner::TopRight, 1.6F, 0.4F, 0.8F},
    TouchButton{"accelerate", "confirm", kButtonCross, TouchCorner::TopRight, 0.4F, 1.5F, 0.9F},
    TouchButton{"back", "back", kButtonSquare, TouchCorner::TopRight, 1.6F, 1.5F, 0.9F},
};

bool drivesKart(Core &core) {
  constexpr std::uint32_t kNotDriving = native::kGameModeAnyPause | native::kGameModeMainMenu |
                                        native::kGameModeEndOfRace | native::kGameModeCutscene |
                                        native::kGameModeLoading;
  return (core.mem_r32(native::kGameTracker + native::kTrackerGameModeOffset) & kNotDriving) == 0u &&
         core.mem_r32(native::kMenuActive) == 0u;
}

} // namespace

KeyLayout keyLayout() {
  return kLayout;
}

TouchLayout touchLayout() {
  return {.buttons = kTouch};
}

PadPacket DriveKeys::answer(Core &core, const PadPacket &packet) {
  Pad &pad = core.game->pad;
  const auto held = static_cast<std::uint16_t>(~pad.buttons);
  const auto keys = static_cast<std::uint16_t>(held & (kDrive | kBrake));
  const bool driving = drivesKart(core);
  if (driving) {
    hidden_ = 0;
  } else if (driving_) {
    hidden_ = keys;
  }
  driving_ = driving;
  hidden_ &= keys;
  const auto shown = static_cast<std::uint16_t>(keys & ~hidden_);
  auto pressed = static_cast<std::uint16_t>(held & ~keys);
  if ((shown & kDrive) != 0) {
    pressed |= driving ? kButtonCross : kButtonUp;
  }
  if ((shown & kBrake) != 0) {
    pressed |= driving ? kButtonSquare | kButtonDown : kButtonDown;
  }
  if (pressed == held) {
    return packet;
  }
  pad.buttons = static_cast<std::uint16_t>(~pressed);
  return pad.packet(pad.buttons, pad.sticks);
}

} // namespace ctr::input
