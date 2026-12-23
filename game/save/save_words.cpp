#include "save/save_words.h"

#include "core.h"
#include "title/native_ownership.h"

#include <lucent/log.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

namespace ctr::save {
namespace {

// A run of strings: `retail` its first, `bytes` what the run takes in the language file, ends included.
struct Run {
  uint32_t first = 0;
  std::string_view retail;
  std::size_t bytes = 0;
  std::span<const std::string_view> words;
};

constexpr std::array<std::string_view, 1> kGhostListHint{""};
constexpr std::array<std::string_view, 1> kDamaged{"THE SAVED GAMES ARE DAMAGED"};
// The titles of the save lists, two lines each: save, load, (delete stays), save and load a ghost.
constexpr std::array<std::string_view, 4> kGameTitles{"CHOOSE WHERE TO SAVE", "", "LOAD GAME", ""};
constexpr std::array<std::string_view, 4> kGhostTitles{"SAVE GHOST", "", "LOAD GHOST", ""};
constexpr std::array<std::string_view, 3> kContinue{"CONTINUE", "", ""};
constexpr std::array<std::string_view, 3> kSaving{"SAVING...", "", ""};
constexpr std::array<std::string_view, 3> kDeleting{"DELETING...", "", ""};
constexpr std::array<std::string_view, 3> kNoFileOnSave{"THE SAVED GAMES", "CANNOT BE OPENED.", ""};
constexpr std::array<std::string_view, 4> kUnreadable{"THE SAVED GAMES", "CANNOT BE READ.", "", "PRESS @ TO ERASE"};
constexpr std::array<std::string_view, 7> kFull{
    "THERE IS NO ROOM", "FOR ANOTHER SAVE.", "", "PRESS ^ TO RETURN.", "", "", ""};
constexpr std::array<std::string_view, 2> kError{"SAVING OR LOADING DID NOT WORK.", ""};
constexpr std::array<std::string_view, 5> kNoSaves{"NO SAVED GAMES", "", "PRESS ^ TO RETURN.", "", ""};
// Aku Aku's card warnings, which nothing asks for; their titles name them for the makers.
constexpr std::array<std::string_view, 6> kHints{"NO SAVED GAMES WARNING",
                                                 "THE SAVED GAMES CANNOT BE OPENED.",
                                                 "NO ROOM WARNING",
                                                 "THERE IS NO ROOM FOR ANOTHER SAVE.",
                                                 "NO SAVED GAMES",
                                                 "THERE ARE NO SAVED GAMES."};

constexpr std::array<Run, 14> kRuns{{
    {0xEAu, "SAVING TO MEMORY CARD...", 56, kSaving},
    {0xCFu, "INSERT ANY MEMORY CARD WITH GHOST DATA IN MEMORY CARD SLOT 1", 61, kGhostListHint},
    {0xD0u, "...DATA ON MEMORY CARD IS OUT OF DATE...", 41, kDamaged},
    {0xD4u, "CHOOSE A MEMORY CARD SLOT", 59, kGameTitles},
    {0xDAu, "CHOOSE A MEMORY CARD SLOT", 60, kGhostTitles},
    {native::kStringContinue, "FORMATTING...", 45, kContinue},
    {0xFCu, "DELETING GAME SLOT...", 53, kDeleting},
    {0x107u, "THERE IS NO MEMORY CARD", 76, kNoFileOnSave},
    {0x110u, "THERE IS NO MEMORY CARD", 76, kNoFileOnSave},
    {0x119u, "THE MEMORY CARD IN", 72, kUnreadable},
    {0x122u, "THE MEMORY CARD IN", 200, kFull},
    {0x12Bu, "AN ERROR HAS OCCURED WHILE READING", 52, kError},
    {0x133u, "NO DATA", 86, kNoSaves},
    {0x18Bu, "NO MEMORYU CARD IN MEMORY CARD SLOT WARNING", 389, kHints},
}};

constexpr bool runsFit() {
  for (const Run &run : kRuns) {
    std::size_t bytes = 0;
    for (const std::string_view text : run.words) {
      bytes += text.size() + 1u;
    }
    if (bytes > run.bytes) {
      return false;
    }
  }
  return true;
}
static_assert(runsFit());

// The card messages shown for a few frames: formatting, loading and checking.
constexpr std::array<uint32_t, 3> kSilentMessages{2u, 4u, 5u};
constexpr uint32_t kNoString = 0xFFFFu;

uint32_t entryOf(uint32_t table, uint32_t id) {
  return table + id * 4u;
}

bool holds(Core &core, uint32_t address, std::string_view text) {
  for (std::size_t i = 0; i < text.size(); ++i) {
    if (core.mem_r8(address + static_cast<uint32_t>(i)) != static_cast<uint8_t>(text[i])) {
      return false;
    }
  }
  return core.mem_r8(address + static_cast<uint32_t>(text.size())) == 0u;
}

void write(Core &core, uint32_t table, const Run &run) {
  uint32_t address = core.mem_r32(entryOf(table, run.first));
  uint32_t id = run.first;
  for (const std::string_view text : run.words) {
    core.mem_w32(entryOf(table, id++), address);
    for (const char letter : text) {
      core.mem_w8(address++, static_cast<uint8_t>(letter));
    }
    core.mem_w8(address++, 0u);
  }
}

} // namespace

void rewordCardMessages(Core &core) {
  const uint32_t table = core.mem_r32(native::kLanguageStringsPointer);
  if (table == 0u) {
    return;
  }
  const uint32_t first = core.mem_r32(entryOf(table, kRuns.front().first));
  if (first == 0u || !holds(core, first, kRuns.front().retail)) {
    return;
  }
  for (const Run &run : kRuns) {
    if (holds(core, core.mem_r32(entryOf(table, run.first)), run.retail)) {
      write(core, table, run);
    } else {
      lucent::error("ctr-save", "string 0x{:X} is not \"{}\"; its words stay", run.first, run.retail);
    }
  }
  for (const uint32_t message : kSilentMessages) {
    core.mem_w32(native::kCardMessageScreens + message * 4u, kNoString);
  }
  lucent::info("ctr-save", "the card messages speak of saves");
}

} // namespace ctr::save
