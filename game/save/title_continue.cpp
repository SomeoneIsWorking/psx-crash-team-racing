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

void copyName(Core &core, const Adventure &adventure, uint32_t address) {
  for (uint32_t i = 0; i < native::kNameBytes; ++i) {
    core.mem_w8(address + i, adventure[native::kAdventureNameOffset + i]);
  }
}

} // namespace

std::span<const FieldOverrideBinding> TitleContinue::bindings() {
  static constexpr std::array<FieldOverrideBinding, 1> kBindings{{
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

// The title leaves for the load list without NEW / LOAD.
void TitleContinue::choose(Core &core) {
  constexpr uint32_t kState = native::kMainMenu + native::kMenuStateOffset;
  core.mem_w32(kState, core.mem_r32(kState) & ~native::kMenuDrawsNext);
  core.mem_w32(native::kTitleState, native::kTitleStateLeaving);
  core.mem_w32(native::kTitleRoute, native::kTitleRouteLoadAdventure);
  if (!core.writeRollback.armed()) {
    chosen_ = true;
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
