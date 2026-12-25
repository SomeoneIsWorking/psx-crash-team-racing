#pragma once

#include "title_settings.h"

#include <cstdint>
#include <span>

class Core;

namespace ctr::ui {

// The game's own options, set in the port's menu (docs/plans/0056). The player's settings file owns them and the game's
// values follow it, whatever a loaded save put there.
class GameOptions {
public:
  // PSXPORT_CTR_EFFECTS_VOLUME, _MUSIC_VOLUME, _VOICE_VOLUME (percent) and _SPEAKERS (0 stereo, 1 mono).
  static std::span<const psx::game::TitleIntSetting> settings();

  // Player 1 is the keyboard, and the controllers are players 2 to 4.
  static bool keyboardPlaysAlone();

  // Before each frame of the main loop: gives the game what differs, through its own setters.
  void onFieldStart(Core &core);

private:
  void adoptSave(Core &core);
  void playSample(Core &core);

  // The save file's options were looked at, once a run as the game does.
  bool saveSeen_ = false;
  // The volume whose sample plays, and for how many more frames.
  uint32_t sampleChannel_ = 0;
  uint32_t sampleFrames_ = 0;
};

} // namespace ctr::ui
