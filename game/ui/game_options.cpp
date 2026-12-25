#include "ui/game_options.h"

#include "config.h"
#include "config_var.h"
#include "core.h"
#include "execution/guest_turns.h"
#include "save/guest_menu.h"
#include "title/native_ownership.h"
#include "ui/options_menu.h"

#include <lucent/log.h>

#include <array>
#include <cstddef>
#include <optional>

namespace ctr::ui {
namespace {

// The game's own defaults, 215, 175 and 255 of 255, to the nearest step.
psx::config::Var<long> cvEffects("PSXPORT_CTR_EFFECTS_VOLUME", 85, psx::config::kSaved);
psx::config::Var<long> cvMusic("PSXPORT_CTR_MUSIC_VOLUME", 70, psx::config::kSaved);
psx::config::Var<long> cvVoice("PSXPORT_CTR_VOICE_VOLUME", 100, psx::config::kSaved);
psx::config::Var<long> cvSpeakers("PSXPORT_CTR_SPEAKERS", 0, psx::config::kSaved);
psx::config::Var<long> cvKeyboardPlayer("PSXPORT_CTR_KEYBOARD_PLAYER", 0, psx::config::kSaved);
const psx::config::Registration kRegistration{cvEffects, cvMusic, cvVoice, cvSpeakers, cvKeyboardPlayer};

constexpr psx::config::SteppedRange kPercent{.min = 0, .max = 100, .step = 5};
constexpr std::array<const char *, 2> kSpeakers{"Stereo", "Mono"};
constexpr std::array<const char *, 2> kKeyboardPlayers{"The first controller", "Nobody"};
constexpr long kMono = 1;
constexpr long kLoudest = 255;

// The volumes stand in the game's channel order.
constexpr std::size_t kVolumes = 3;
constexpr std::size_t kSpeakersRow = kVolumes;
constexpr std::array<uint32_t, kVolumes> kVolumeAddresses{
    native::kVolumeEffects, native::kVolumeMusic, native::kVolumeVoice};
const std::array<psx::game::TitleIntSetting, kVolumes + 2> kSettings{{
    {.id = "effects_volume", .label = "Effects", .unit = "%", .var = &cvEffects, .range = kPercent},
    {.id = "music_volume", .label = "Music", .unit = "%", .var = &cvMusic, .range = kPercent},
    {.id = "voice_volume", .label = "Voices", .unit = "%", .var = &cvVoice, .range = kPercent},
    {.id = "speakers",
     .label = "Speakers",
     .unit = "",
     .var = &cvSpeakers,
     .range = {.min = 0, .max = kMono, .step = 1},
     .labels = kSpeakers},
    {.id = "keyboard_player",
     .label = "Keyboard plays with",
     .unit = "",
     .var = &cvKeyboardPlayer,
     .range = {.min = 0, .max = 1, .step = 1},
     .labels = kKeyboardPlayers},
}};

constexpr uint32_t kSampleFrames = 45u;

long chosen(const psx::game::TitleIntSetting &setting) {
  return setting.range.clamp(setting.var->get());
}

uint32_t wantedVolume(std::size_t channel) {
  return static_cast<uint32_t>((chosen(kSettings.at(channel)) * kLoudest + 50) / 100);
}

uint32_t wantedStereo() {
  return chosen(kSettings.at(kSpeakersRow)) == kMono ? 0u : 1u;
}

// The game holds the volumes lower and will put its own copy of the old ones back.
bool volumesHeld(Core &core) {
  if (core.mem_r8(native::kStoredVolumeActive) != 0u || core.mem_r16(native::kMaskHintState) != 0u) {
    return true;
  }
  const bool scene =
      (core.mem_r32(native::kGameTracker + native::kTrackerGameModeOffset) & native::kGameModeCutscene) != 0u ||
      (core.mem_r32(native::kGameTracker + native::kTrackerGameMode2Offset) & native::kGameMode2FreezePodium) != 0u;
  if (!scene) {
    return false;
  }
  const auto image = core.imageCatalog().resolve(native::kSceneControlsAudio);
  if (!image) {
    return false;
  }
  const auto description = core.imageCatalog().describe(*image);
  return description && description->name == native::kCutsceneImage && core.mem_r16(native::kSceneControlsAudio) != 0u;
}

} // namespace

std::span<const psx::game::TitleIntSetting> GameOptions::settings() {
  return kSettings;
}

bool GameOptions::keyboardPlaysAlone() {
  return cvKeyboardPlayer.get() != 0;
}

// A player from before the settings file held these keeps what the save file has.
void GameOptions::adoptSave(Core &core) {
  if (saveSeen_ || core.mem_r16(native::kOptionsLoaded) == 0u) {
    return;
  }
  saveSeen_ = true;
  bool adopted = false;
  const auto adopt = [&adopted](const psx::game::TitleIntSetting &setting, long value) {
    if (setting.var->layer() == psx::config::Layer::Default && value != setting.var->get()) {
      setting.var->set(value, psx::config::Layer::Value);
      lucent::info("ctr-options", "{} {} taken from the save file", setting.label, setting.text());
      adopted = true;
    }
  };
  for (std::size_t channel = 0; channel < kVolumes; ++channel) {
    const uint32_t address = native::kGameSave + native::kGameSaveVolumes + static_cast<uint32_t>(channel) * 2u;
    const long percent = (static_cast<long>(core.mem_r16(address) & 0xFFu) * 100 + kLoudest / 2) / kLoudest;
    adopt(kSettings.at(channel), kPercent.clamp(percent));
  }
  const bool stereo = (core.mem_r8(native::kGameSave + native::kGameSaveStereo) & 1u) != 0u;
  adopt(kSettings.at(kSpeakersRow), stereo ? 0 : kMono);
  if (adopted) {
    psx::config::save_settings();
  }
}

// While the game is paused nothing sounds, so a moved volume plays the sample the game's own sliders do.
void GameOptions::playSample(Core &core) {
  if (sampleFrames_ == 0u) {
    return;
  }
  --sampleFrames_;
  const bool sounds = sampleFrames_ != 0u && OptionsMenu::isOpen(core);
  if (!sounds) {
    sampleFrames_ = 0;
  }
  save::call(core, native::kTestSound, "OptionsMenu_TestSound", sounds ? sampleChannel_ : 0u, sounds ? 1u : 0u);
}

void GameOptions::onFieldStart(Core &core) {
  if (core.mem_r8(native::kAudioEnabled) == 0u) {
    return;
  }
  adoptSave(core);
  const R3000 resume = core;
  if (!volumesHeld(core)) {
    const bool paused =
        (core.mem_r32(native::kGameTracker + native::kTrackerGameModeOffset) & native::kGameModePaused) != 0u;
    for (std::size_t channel = 0; channel < kVolumes; ++channel) {
      const uint32_t held = core.mem_r8(kVolumeAddresses.at(channel));
      const uint32_t wanted = wantedVolume(channel);
      if (held == wanted) {
        continue;
      }
      save::call(core, native::kSetVolume, "howl_VolumeSet", static_cast<uint32_t>(channel), wanted);
      lucent::info("ctr-options", "{}: {} -> {}", kSettings.at(channel).label, held, wanted);
      if (paused && OptionsMenu::isOpen(core)) {
        sampleChannel_ = static_cast<uint32_t>(channel);
        sampleFrames_ = kSampleFrames;
      }
    }
  }
  if (core.mem_r8(native::kStereo) != wantedStereo()) {
    save::call(core, native::kSetStereo, "howl_ModeSet", wantedStereo());
    lucent::info("ctr-options", "speakers: {}", kSettings.at(kSpeakersRow).text());
  }
  playSample(core);
  static_cast<R3000 &>(core) = resume;
}

} // namespace ctr::ui
