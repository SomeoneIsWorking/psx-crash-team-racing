#include "input/controls.h"

#include "core.h"
#include "game.h"
#include "host_input.h"
#include "r3000.h"
#include "title/native_ownership.h"

#include <SDL3/SDL_scancode.h>

#include <array>
#include <cstdint>

namespace ctr::input {
namespace {

using namespace psx::input;

constexpr std::uint16_t kDrive = kButtonL3;

// A prompt shows the first action of its button that has a key, so Confirm and Back carry the menu keys. The
// d-pad's up and down have no row: they have no key, and Throw Item Ahead and Behind and the menus' keys are rows of
// their own.
constexpr std::array kLayout{
    KeyBinding{"up", nullptr, kButtonUp, {}, {kPadUp}},
    KeyBinding{"down", nullptr, kButtonDown, {}, {kPadDown}},
    KeyBinding{"left", "Steer Left", kButtonLeft, {SDL_SCANCODE_A, SDL_SCANCODE_LEFT}, {kPadLeft}},
    KeyBinding{"right", "Steer Right", kButtonRight, {SDL_SCANCODE_D, SDL_SCANCODE_RIGHT}, {kPadRight}},
    KeyBinding{"drive", "Drive, Menu Up", kDrive, {SDL_SCANCODE_W, SDL_SCANCODE_UP}, {}},
    KeyBinding{"brake", "Brake and Reverse, Menu Down", kBrake, {SDL_SCANCODE_S, SDL_SCANCODE_DOWN}, {kPadLeftTrigger}},
    KeyBinding{"accelerate",
               "Confirm, Accelerate",
               kButtonCross,
               {SDL_SCANCODE_RETURN, SDL_SCANCODE_KP_ENTER},
               {kPadSouth, kPadRightTrigger}},
    KeyBinding{"back", "Back", kButtonTriangle, {SDL_SCANCODE_BACKSPACE}, {}},
    KeyBinding{"brake_button", "Brake, Back", kButtonSquare, {}, {kPadWest}},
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
// Confirm and Back take the places of gas and brake while no kart is driven. All stand in the margin beside the 4:3
// picture of a 20:9 phone, 2.5 units wide, where no gauge is.
enum Touch : std::uint8_t { Gas, Brake, Hop, Boost, Item, PauseRace, Skip, Confirm, Back, Map, LookBehind, Count };

constexpr std::array<TouchButton, Touch::Count> kTouch{{
    {"drive", "turbo", kDrive, TouchCorner::BottomRight, 0.65F, 2.2F, 1.3F, false, true},
    {"brake", "rewind", kBrake, TouchCorner::BottomRight, 1.9F, 2.95F, 1.0F},
    {"hop", "jump", kButtonR1, TouchCorner::BottomRight, 0.72F, 0.85F, 1.4F},
    {"slide_boost", "flame", kButtonL1, TouchCorner::BottomRight, 1.9F, 1.8F, 1.15F},
    {"use_item", "power2", kButtonCircle, TouchCorner::BottomRight, 1.95F, 0.65F, 1.1F},
    {"pause", "pause", kButtonStart, TouchCorner::TopRight, 0.4F, 0.4F, 0.8F},
    {"skip", "skip", kButtonTriangle, TouchCorner::TopRight, 1.6F, 0.4F, 0.8F},
    {"accelerate", "confirm", kButtonCross, TouchCorner::BottomRight, 0.65F, 2.2F, 1.3F},
    {"back", "back", kButtonTriangle, TouchCorner::BottomRight, 1.9F, 2.95F, 1.0F},
    {"map", "map", kButtonTriangle, TouchCorner::TopRight, 0.4F, 1.5F, 0.8F, false, false, true},
    {"look_behind", "view", kButtonR2, TouchCorner::BottomLeft, 0.55F, 3.5F, 0.9F, false, false, true},
}};

constexpr std::uint32_t bit(Touch button) {
  return 1u << button;
}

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

std::uint32_t touchButtonsShown(Core &core) {
  if (!drivesKart(core)) {
    return bit(Confirm) | bit(Back) | bit(PauseRace);
  }
  const std::uint32_t race = ~(bit(Confirm) | bit(Back) | bit(Skip));
  return core.mem_r16(core.r[psx::cpu::kGp] + native::kMaskHintActiveGpOffset) != 0u ? race | bit(Skip) : race;
}

EscapeStep escapeStep(Core &core) {
  if ((core.mem_r32(native::kGameTracker + native::kTrackerGameModeOffset) & native::kGameModeAnyPause) != 0u) {
    return EscapeStep::back(kButtonStart);
  }
  return drivesKart(core) ? EscapeStep::pause(kButtonStart) : EscapeStep{};
}

bool skippable(Core &core) {
  return core.mem_r32(native::kGameTracker + native::kTrackerLevelIdOffset) == native::kNaughtyDogCrateLevel;
}

std::uint16_t DriveKeys::buttons(Core &core, std::uint32_t port, std::uint16_t mask) {
  Player &player = players_.at(port);
  const auto held = static_cast<std::uint16_t>(~mask);
  const auto keys = static_cast<std::uint16_t>(held & (kDrive | kBrake));
  const bool driving = drivesKart(core);
  if (driving) {
    player.hidden = 0;
  } else if (player.driving) {
    player.hidden = keys;
  }
  player.driving = driving;
  player.hidden &= keys;
  const auto shown = static_cast<std::uint16_t>(keys & ~player.hidden);
  auto pressed = static_cast<std::uint16_t>(held & ~keys);
  if ((shown & kDrive) != 0) {
    pressed |= driving ? kButtonCross : kButtonUp;
  }
  if ((shown & kBrake) != 0) {
    pressed |= driving ? kButtonSquare | kButtonDown : kButtonDown;
  }
  return static_cast<std::uint16_t>(~pressed);
}

PadPacket DriveKeys::answer(Core &core, const PadPacket &packet) {
  Pad &pad = core.game->pad;
  const std::uint16_t mask = buttons(core, 0, pad.buttons);
  if (mask == pad.buttons) {
    return packet;
  }
  pad.buttons = mask;
  return pad.packet(mask, pad.sticks);
}

} // namespace ctr::input
