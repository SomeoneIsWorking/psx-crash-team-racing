#include "save/title_continue.h"

#include "core.h"
#include "execution/guest_turns.h"
#include "runtime/session.h"
#include "save/guest_menu.h"
#include "title/native_ownership.h"

#include <lucent/log.h>

#include <array>
#include <optional>
#include <utility>

namespace ctr::save {
namespace {

constexpr uint32_t kRowBytes = 6u;
constexpr uint32_t kEnd = 0xFFFFu;
constexpr uint32_t kScrapbookString = 0x234u;
// ADVENTURE to HIGH SCORE, string ids 0x4C to 0x51, then the scrapbook once it is open.
constexpr uint32_t kRetailRows = 6u;
constexpr uint32_t kRowsWithScrapbook = kRetailRows + 1u;

void writeRow(Core &core, uint32_t table, uint32_t row, uint32_t count, uint32_t string) {
  const uint32_t address = table + row * kRowBytes;
  core.mem_w16(address, static_cast<uint16_t>(string));
  core.mem_w8(address + 2u, static_cast<uint8_t>(row == 0u ? 0u : row - 1u));
  core.mem_w8(address + 3u, static_cast<uint8_t>(row + 1u < count ? row + 1u : row));
  core.mem_w8(address + 4u, static_cast<uint8_t>(row));
  core.mem_w8(address + 5u, static_cast<uint8_t>(row));
}

uint32_t retailString(uint32_t row) {
  return row < kRetailRows ? native::kStringAdventure + row : kScrapbookString;
}

void writeRetailTable(Core &core, uint32_t table, uint32_t count) {
  for (uint32_t row = 0; row < count; ++row) {
    writeRow(core, table, row, count, retailString(row));
  }
  core.mem_w16(table + count * kRowBytes, static_cast<uint16_t>(kEnd));
}

// Over both retail tables, which lie together.
void writeContinueTable(Core &core, uint32_t retailCount) {
  const uint32_t count = retailCount + 1u;
  writeRow(core, native::kMainMenuRows, 0u, count, native::kStringContinue);
  for (uint32_t row = 1; row < count; ++row) {
    writeRow(core, native::kMainMenuRows, row, count, retailString(row - 1u));
  }
  core.mem_w16(native::kMainMenuRows + count * kRowBytes, static_cast<uint16_t>(kEnd));
}

void copyName(Core &core, const Adventure &adventure, uint32_t address) {
  for (uint32_t i = 0; i < native::kNameBytes; ++i) {
    core.mem_w8(address + i, adventure[native::kAdventureNameOffset + i]);
  }
}

} // namespace

std::span<const FieldOverrideBinding> TitleContinue::bindings() {
  static constexpr std::array<FieldOverrideBinding, 2> kBindings{{
      {native::kMainMenuProc, "main menu CONTINUE", onMainMenu, native::kFrontEndImage},
      {native::kTitleUpdate, "title CONTINUE route", onTitleUpdate, native::kFrontEndImage},
  }};
  return kBindings;
}

// The copies are read again each time the title moves in, when a race, a load or the settings may have changed them.
bool TitleContinue::hasSave(Core &core) {
  const bool inMenu = core.mem_r32(native::kTitleState) == native::kTitleStateInMenu;
  if (!core.writeRollback.armed() && (!inMenu || !read_)) {
    kept_ = autosaves(core);
    read_ = inMenu;
  }
  return !allSaves(core, kept_).empty();
}

void TitleContinue::onMainMenu(Core *core) {
  session(*core).titleContinue.runMainMenu(*core);
}

void TitleContinue::runMainMenu(Core &core) {
  const auto original = [&core] {
    guest::callOriginalToReturn(core, native::kMainMenuProc, "MM_MenuProc_Main");
  };
  if (core.r[psx::cpu::kA0] != native::kMainMenu) {
    original();
    return;
  }
  constexpr uint32_t kRows = native::kMainMenu + native::kMenuRowsOffset;
  constexpr uint32_t kSelected = native::kMainMenu + native::kMenuRowSelectedOffset;
  constexpr uint32_t kState = native::kMainMenu + native::kMenuStateOffset;
  const bool present = core.mem_r16(native::kMainMenuRows) == native::kStringContinue;
  int32_t row = signedHalf(core, kSelected);
  const bool taken =
      present && row == 0 && core.mem_r16(native::kMainMenu + native::kMenuCallReasonOffset) == native::kMenuCallTaken;
  if (present) {
    writeRetailTable(core, native::kMainMenuRows, kRetailRows);
    writeRetailTable(core, native::kMainMenuRowsWithScrapbook, kRowsWithScrapbook);
    core.mem_w32(kRows, native::kMainMenuRows);
    if (row > 0) {
      core.mem_w16(kSelected, static_cast<uint16_t>(row - 1));
    }
  }
  // CONTINUE goes in as ADVENTURE, which sets the mode up; the title then leaves for the load list without NEW / LOAD.
  original();
  if (taken) {
    core.mem_w32(kState, core.mem_r32(kState) & ~native::kMenuDrawsNext);
    core.mem_w32(native::kTitleState, native::kTitleStateLeaving);
    core.mem_w32(native::kTitleRoute, native::kTitleRouteLoadAdventure);
    if (!core.writeRollback.armed()) {
      chosen_ = true;
    }
  }
  if (hasSave(core)) {
    const bool scrapbook = core.mem_r32(kRows) == native::kMainMenuRowsWithScrapbook;
    writeContinueTable(core, scrapbook ? kRowsWithScrapbook : kRetailRows);
    core.mem_w32(kRows, native::kMainMenuRows);
    if (!present && row > 0) {
      ++row;
    }
    core.mem_w16(kSelected, static_cast<uint16_t>(row));
  }
}

void TitleContinue::onTitleUpdate(Core *core) {
  Core &c = *core;
  guest::callOriginalToReturn(c, native::kTitleUpdate, "MM_Title_MenuUpdate");
  TitleContinue &title = session(c).titleContinue;
  if (c.writeRollback.armed() || !title.chosen_ || c.mem_r32(native::kMenuDesired) != native::kMenuSaveList) {
    return;
  }
  title.chosen_ = false;
  if (!load(c)) {
    lucent::warn("ctr-save", "CONTINUE found no save; the load list opens");
  }
}

// What the load list does with a game it took (SelectProfile_AllProfiles_MenuProc's load and its leave).
bool TitleContinue::load(Core &core) {
  const std::vector<SavedGame> saves = allSaves(core, autosaves(core));
  if (saves.empty()) {
    return false;
  }
  const SavedGame &game = saves.front();
  addUnlocks(core, game);
  for (uint32_t i = 0; i < native::kAdventureBytes; ++i) {
    core.mem_w8(native::kAdventureProgress + i, game.adventure[i]);
  }
  core.mem_w16(native::kCharacterIds, core.mem_r16(native::kAdventureProgress + native::kAdventureCharacterOffset));
  copyName(core, game.adventure, native::kGameTracker + native::kTrackerPreviousNameOffset);
  copyName(core, game.adventure, native::kGameTracker + native::kTrackerCurrentNameOffset);
  const uint32_t hub = game.hubLevel();
  core.mem_w32(native::kGameTracker + native::kTrackerNextLevelOffset, hub != 0u ? hub : native::kFirstAdventureHub);
  core.mem_w16(native::kSaveListLastRow, static_cast<uint16_t>(game.place.value_or(firstFreePlace(core).value_or(0u))));
  call(core, native::kSaveListClose, "SelectProfile_InitAndDestroy");
  call(core, native::kCardStopAction, "RefreshCard_StopMemcardAction");
  core.mem_w16(native::kAdventurePlace, static_cast<uint16_t>(game.place.value_or(0xFFFFu)));
  core.mem_w32(native::kMenuDesired, call(core, native::kGetQueueLoadMenu, "QueueLoadTrack_GetMenuPtr"));
  lucent::info("ctr-save", "CONTINUE loads {}, hub 0x{:X}", game.place ? "a place" : "an autosave", hub);
  return true;
}

} // namespace ctr::save
