#include "save/saved_games.h"

#include "core.h"
#include "game.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <ctime>
#include <functional>
#include <utility>

namespace ctr::save {
namespace {

// Minutes since 2026-01-01 00:00 UTC, plus one, in three bytes; 0 is a save made before saves carried their time.
constexpr uint64_t kStampEpoch = 1767225600u;
constexpr uint64_t kStampUnit = 60u;
constexpr uint32_t kStampLimit = (1u << (8u * native::kAdventureUnusedBytes)) - 1u;

uint64_t now() {
  return static_cast<uint64_t>(
      std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count());
}

uint64_t stampOf(const Adventure &adventure) {
  uint32_t stamp = 0;
  for (uint32_t i = 0; i < native::kAdventureUnusedBytes; ++i) {
    stamp |= static_cast<uint32_t>(adventure[native::kAdventureUnusedOffset + i]) << (8u * i);
  }
  return stamp == 0u ? 0u : kStampEpoch + (stamp - 1u) * kStampUnit;
}

uint32_t half(const Adventure &adventure, uint32_t offset) {
  return adventure[offset] | (static_cast<uint32_t>(adventure[offset + 1u]) << 8);
}

uint32_t word(const std::vector<uint8_t> &bytes, uint32_t offset) {
  return bytes[offset] | (static_cast<uint32_t>(bytes[offset + 1u]) << 8) |
         (static_cast<uint32_t>(bytes[offset + 2u]) << 16) | (static_cast<uint32_t>(bytes[offset + 3u]) << 24);
}

void putWord(std::vector<uint8_t> &bytes, uint32_t offset, uint32_t value) {
  for (uint32_t i = 0; i < 4u; ++i) {
    bytes[offset + i] = static_cast<uint8_t>(value >> (8u * i));
  }
}

} // namespace

uint32_t SavedGame::hubLevel() const {
  return half(adventure, native::kAdventureHubOffset);
}

std::string SavedGame::when() const {
  std::string text = place ? "" : "AUTOSAVE";
  const auto seconds = static_cast<std::time_t>(writtenAt);
  const std::tm *const local = writtenAt == 0u ? nullptr : std::localtime(&seconds);
  std::array<char, 32> time{};
  if (local != nullptr && std::strftime(time.data(), time.size(), "%d %b %H:%M", local) != 0u) {
    // Two boxes stand side by side, 20 letters of the small font apart.
    text = place ? "" : "AUTO ";
    text += time.data();
  }
  std::ranges::transform(text, text.begin(), [](unsigned char letter) {
    return static_cast<char>(std::toupper(letter));
  });
  return text;
}

SavedGame placeGame(uint32_t place, const Adventure &adventure) {
  return {.place = place, .adventure = adventure, .writtenAt = stampOf(adventure)};
}

bool fileInMemory(Core &core) {
  const uint32_t file = core.mem_r32(native::kSaveFilePointer);
  return file != 0u && core.mem_r32(file) == native::kSaveFileVersion;
}

uint32_t placeAddress(Core &core, uint32_t place) {
  return core.mem_r32(native::kSaveFilePointer) + native::kSaveFileAdventures + place * native::kAdventureBytes;
}

Adventure adventureAt(Core &core, uint32_t address) {
  Adventure adventure{};
  for (uint32_t i = 0; i < native::kAdventureBytes; ++i) {
    adventure[i] = core.mem_r8(address + i);
  }
  return adventure;
}

bool isEmpty(const Adventure &adventure) {
  return (half(adventure, native::kAdventureCharacterOffset) & 0x8000u) != 0u;
}

std::optional<uint32_t> firstFreePlace(Core &core) {
  for (uint32_t place = 0; fileInMemory(core) && place < native::kSaveFilePlaces; ++place) {
    if (isEmpty(adventureAt(core, placeAddress(core, place)))) {
      return place;
    }
  }
  return std::nullopt;
}

std::vector<SavedGame> autosaves(Core &core) {
  std::vector<SavedGame> saves;
  for (auto &copy : core.game->cardAutosave.keptSaves()) {
    if (copy.bytes.size() != native::kSaveFileBytes || word(copy.bytes, 0) != native::kSaveFileVersion) {
      continue;
    }
    SavedGame save{.file = std::move(copy.bytes), .writtenAt = copy.writtenAt};
    std::copy_n(save.file.begin() + native::kSaveFileAdventures, native::kAdventureBytes, save.adventure.begin());
    if (!isEmpty(save.adventure)) {
      saves.push_back(std::move(save));
    }
  }
  return saves;
}

std::vector<SavedGame> allSaves(Core &core, const std::vector<SavedGame> &kept) {
  std::vector<SavedGame> saves = kept;
  for (uint32_t place = 0; fileInMemory(core) && place < native::kSaveFilePlaces; ++place) {
    const Adventure adventure = adventureAt(core, placeAddress(core, place));
    if (!isEmpty(adventure)) {
      saves.push_back(placeGame(place, adventure));
    }
  }
  // A place's time is a whole minute; within that minute it counts as later than an autosave.
  std::ranges::stable_sort(saves, std::ranges::greater{}, [](const SavedGame &save) {
    return save.writtenAt + (save.place && save.writtenAt != 0u ? kStampUnit - 1u : 0u);
  });
  return saves;
}

void stampPlace(Core &core, uint32_t place) {
  const uint64_t time = now();
  const uint64_t minutes = time > kStampEpoch ? (time - kStampEpoch) / kStampUnit : 0u;
  const auto stamp = static_cast<uint32_t>(std::min<uint64_t>(minutes + 1u, kStampLimit));
  for (uint32_t i = 0; i < native::kAdventureUnusedBytes; ++i) {
    core.mem_w8(placeAddress(core, place) + native::kAdventureUnusedOffset + i,
                static_cast<uint8_t>(stamp >> (8u * i)));
  }
}

// GAMEPROG_SyncGameAndCard's sum: the unlock words and each track's beaten ghosts.
void addUnlocks(Core &core, const SavedGame &game) {
  if (game.file.size() != native::kSaveFileBytes) {
    return;
  }
  const auto add = [&](uint32_t offset) {
    const uint32_t address = native::kGameSave + offset;
    core.mem_w32(address, core.mem_r32(address) | word(game.file, native::kSaveFileGame + offset));
  };
  for (uint32_t i = 0; i < native::kGameSaveUnlockWords; ++i) {
    add(native::kGameSaveUnlocks + i * 4u);
  }
  for (uint32_t track = 0; track < native::kGameSaveTrackCount; ++track) {
    add(native::kGameSaveTracks + track * native::kGameSaveTrackBytes + native::kGameSaveTrackGhosts);
  }
}

std::vector<uint8_t> autosaveFile(Core &core, uint32_t level) {
  std::vector<uint8_t> file(native::kSaveFileBytes);
  putWord(file, 0, native::kSaveFileVersion);
  Adventure adventure = adventureAt(core, native::kAdventureProgress);
  adventure[native::kAdventureHubOffset] = static_cast<uint8_t>(level);
  adventure[native::kAdventureHubOffset + 1u] = 0;
  std::fill_n(adventure.begin() + native::kAdventureUnusedOffset, native::kAdventureUnusedBytes, uint8_t{0});
  std::ranges::copy(adventure, file.begin() + native::kSaveFileAdventures);
  for (uint32_t place = 1; place < native::kSaveFilePlaces; ++place) {
    const uint32_t offset = native::kSaveFileAdventures + place * native::kAdventureBytes;
    file[offset + native::kAdventureCharacterOffset] = 0xFFu;
    file[offset + native::kAdventureCharacterOffset + 1u] = 0xFFu;
  }
  for (uint32_t i = 0; i < native::kGameSaveBytes; ++i) {
    file[native::kSaveFileGame + i] = core.mem_r8(native::kGameSave + i);
  }
  return file;
}

} // namespace ctr::save
