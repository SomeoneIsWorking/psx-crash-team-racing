#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "title/native_ownership.h"

class Core;

namespace ctr::save {

using Adventure = std::array<uint8_t, native::kAdventureBytes>;

// One saved adventure: a place of the save file, or an autosave, whose bytes are a whole save file with the adventure
// in its first place.
struct SavedGame {
  std::optional<uint32_t> place; // none for an autosave
  Adventure adventure{};
  std::vector<uint8_t> file; // an autosave's
  uint64_t writtenAt = 0;    // Unix seconds; 0 unknown

  // The hub and the time, as the lists show them: "N.SANITY BEACH", "23 DEC 19:05" ("AUTOSAVE" before it, or alone
  // when the time is not known).
  [[nodiscard]] uint32_t hubLevel() const;
  [[nodiscard]] std::string when() const;
};

// The game in `place` of the save file.
[[nodiscard]] SavedGame placeGame(uint32_t place, const Adventure &adventure);

// Whether the save file is in guest memory: the game read it from the card or made a new one.
[[nodiscard]] bool fileInMemory(Core &core);
[[nodiscard]] uint32_t placeAddress(Core &core, uint32_t place);
[[nodiscard]] Adventure adventureAt(Core &core, uint32_t address);
[[nodiscard]] bool isEmpty(const Adventure &adventure);
[[nodiscard]] std::optional<uint32_t> firstFreePlace(Core &core);

// The autosaves, newest first (host files).
[[nodiscard]] std::vector<SavedGame> autosaves(Core &core);
// `kept` and the places of the save file in memory, newest first; one whose time is not known comes last.
[[nodiscard]] std::vector<SavedGame> allSaves(Core &core, const std::vector<SavedGame> &kept);

// The time of a save in the bytes at the end of an adventure that the game copies and never reads.
void stampPlace(Core &core, uint32_t place);

// What `game` unlocked, added to the game in memory as the game's own load adds the save file's.
void addUnlocks(Core &core, const SavedGame &game);
// The bytes of an autosave: the adventure being played, as saved in hub `level`, and the game's progress and options.
[[nodiscard]] std::vector<uint8_t> autosaveFile(Core &core, uint32_t level);

} // namespace ctr::save
