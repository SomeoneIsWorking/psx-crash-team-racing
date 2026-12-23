#include "save/save_lists.h"

#include "core.h"
#include "execution/guest_turns.h"
#include "runtime/session.h"
#include "save/guest_menu.h"
#include "title/native_ownership.h"

#include <lucent/log.h>

#include <algorithm>
#include <array>
#include <utility>

namespace ctr::save {
namespace {

constexpr uint32_t kPlacesBytes = native::kSaveFilePlaces * native::kAdventureBytes;
constexpr uint32_t kRowsPerLine = 2u;
// SAVE COMPLETED, in the game's frames of two fields.
constexpr uint32_t kCompletedFrames = 20u;
constexpr uint32_t kSoundCursor = 0u;

// The boxes (61 lines high) with their two lines of words under them; retail's stand at 60 and 127.
constexpr std::array<int32_t, 2> kLineY{45, 125};
constexpr int32_t kBoxCentre = 110;
constexpr int32_t kHubLine = 63;
constexpr int32_t kTimeLine = 72;
constexpr int32_t kPageX = 256;
constexpr int32_t kPageY = 207;

uint32_t half(Core &core, uint32_t address) {
  return core.mem_r16(address);
}

bool isLoadList(Core &core) {
  const uint32_t screen = half(core, native::kSaveListScreen);
  return half(core, native::kSaveListAction) == native::kSaveActionLoad &&
         (screen == native::kSaveScreenLoadAdventure || screen == native::kSaveScreenHub);
}

// The two answers of the card after which its saves can be listed: a save file read, and no save file yet.
bool cardAnswered(Core &core) {
  const uint32_t message = half(core, native::kCardMessage);
  return message == native::kCardMessageNone || message == native::kCardMessageNoFile;
}

// The saves could not be read, after which the game keeps an empty save file in memory (RefreshCard_Unknown2).
bool cardFailed(Core &core) {
  const uint32_t message = half(core, native::kCardMessage);
  return message <= native::kCardMessageUnreadable || message == native::kCardMessageError;
}

} // namespace

std::span<const FieldOverrideBinding> SaveLists::bindings() {
  static constexpr std::array<FieldOverrideBinding, 5> kBindings{{
      {native::kSaveListOpen, "save list open", onOpen},
      {native::kSaveListRun, "save list", onRun},
      {native::kSaveListInput, "save list input", onInput},
      {native::kSaveListDrawGame, "save list game box", onDrawGame},
      {native::kCardStartAction, "card action start", onStartCardAction},
  }};
  return kBindings;
}

uint32_t SaveLists::visible() const {
  const auto count = static_cast<uint32_t>(list_.size());
  return std::min(count - std::min(count, state_.first), native::kSaveFilePlaces);
}

void SaveLists::onOpen(Core *core) {
  SaveLists &lists = session(*core).saveLists;
  guest::callOriginalToReturn(*core, native::kSaveListOpen, "SelectProfile_ToggleMode");
  if (!core->writeRollback.armed()) {
    lists.state_ = {};
  }
}

void SaveLists::onRun(Core *core) {
  Core &c = *core;
  SaveLists &lists = session(c).saveLists;
  const uint32_t menu = c.r[psx::cpu::kA0];
  if (!c.writeRollback.armed()) {
    lists.before_ = lists.state_;
    lists.runList(c, menu);
    return;
  }
  State live = std::exchange(lists.state_, lists.before_);
  lists.runList(c, menu);
  lists.state_ = std::move(live);
}

// Any save list; the list of saves stands in only while one is loaded.
void SaveLists::runList(Core &core, uint32_t menu) {
  const auto run = [&core] {
    guest::callOriginalToReturn(core, native::kSaveListRun, "SelectProfile_AllProfiles_MenuProc");
    if (half(core, native::kSaveListCompletedFrames) > kCompletedFrames) {
      core.mem_w16(native::kSaveListCompletedFrames, static_cast<uint16_t>(kCompletedFrames));
    }
  };
  const bool failed = cardFailed(core);
  if (!isLoadList(core) || !fileInMemory(core) || (!failed && !cardAnswered(core))) {
    run();
    return;
  }
  const uint32_t row = menu + native::kMenuRowSelectedOffset;
  if (!state_.open) {
    state_.open = true;
    if (!core.writeRollback.armed()) {
      kept_ = autosaves(core);
    }
    core.mem_w16(row, 0u);
  }
  // Damaged saves leave the autosaves to load; with none, the game's own message.
  if (failed && kept_.empty()) {
    run();
    return;
  }
  list_ = allSaves(core, kept_);

  std::array<uint8_t, kPlacesBytes> places{};
  const uint32_t window = placeAddress(core, 0);
  for (uint32_t i = 0; i < kPlacesBytes; ++i) {
    places[i] = core.mem_r8(window + i);
  }
  const uint32_t message = half(core, native::kCardMessage);
  const uint32_t shown = list_.empty() ? native::kCardMessageNoFile : native::kCardMessageNone;
  core.mem_w16(native::kCardMessage, static_cast<uint16_t>(shown));
  writeWindow(core);
  const bool listed = half(core, native::kSaveListBusy) == 0u;
  const bool loaded = half(core, native::kSaveListLoaded) != 0u;

  listing_ = true;
  run();
  listing_ = false;

  if (half(core, native::kCardMessage) == shown) {
    core.mem_w16(native::kCardMessage, static_cast<uint16_t>(message));
  }
  for (uint32_t i = 0; i < kPlacesBytes; ++i) {
    core.mem_w8(window + i, places[i]);
  }
  if (!loaded && half(core, native::kSaveListLoaded) != 0u && state_.first + core.mem_r16(row) < list_.size()) {
    state_.taken = list_[state_.first + core.mem_r16(row)];
    addUnlocks(core, *state_.taken);
    core.mem_w16(native::kSaveListLastRow,
                 static_cast<uint16_t>(state_.taken->place.value_or(firstFreePlace(core).value_or(0u))));
  }
  // The menu took its row for the place the adventure is saved in; an autosave has none, so its first save by hand
  // over another game asks.
  if (state_.taken && core.mem_r32(native::kMenuDesired) != 0u) {
    const std::optional<uint32_t> place = state_.taken->place;
    core.mem_w16(native::kAdventurePlace, static_cast<uint16_t>(place ? *place : 0xFFFFu));
    if (!core.writeRollback.armed()) {
      lucent::info("ctr-save", "loaded {}", place ? lucent::format("place {}", *place) : state_.taken->when());
    }
    state_.taken.reset();
  }
  if (listed && half(core, native::kSaveListBusy) == 0u) {
    drawPage(core);
  }
}

// The boxes' games in the save file's places; the rest of them empty.
void SaveLists::writeWindow(Core &core) const {
  for (uint32_t box = 0; box < native::kSaveFilePlaces; ++box) {
    const uint32_t address = placeAddress(core, box);
    if (box >= visible()) {
      core.mem_w16(address + native::kAdventureCharacterOffset, 0xFFFFu);
      continue;
    }
    const Adventure &adventure = list_[state_.first + box].adventure;
    for (uint32_t i = 0; i < native::kAdventureBytes; ++i) {
      core.mem_w8(address + i, adventure[i]);
    }
  }
}

void SaveLists::drawPage(Core &core) const {
  if (list_.size() > native::kSaveFilePlaces) {
    drawCentred(core,
                lucent::format("{}-{} OF {}", state_.first + 1u, state_.first + visible(), list_.size()),
                kPageX,
                kPageY,
                Font::Small,
                Ink::White);
  }
}

void SaveLists::onInput(Core *core) {
  Core &c = *core;
  SaveLists &lists = session(c).saveLists;
  const uint32_t menu = c.r[psx::cpu::kA0];
  const uint32_t row = menu + native::kMenuRowSelectedOffset;
  if (!lists.listing_) {
    // A new adventure's place.
    if (half(c, native::kSaveListAction) == native::kSaveActionSave &&
        half(c, native::kSaveListScreen) == native::kSaveScreenNewAdventure && c.r[psx::cpu::kA2] == 0u &&
        cardAnswered(c)) {
      if (const std::optional<uint32_t> place = firstFreePlace(c)) {
        c.mem_w16(row, static_cast<uint16_t>(*place));
        c.r[psx::cpu::kV0] = 1u;
        return;
      }
    }
    guest::callOriginalToReturn(c, native::kSaveListInput, "SelectProfile_InputLogic");
    return;
  }
  const uint32_t tapped = c.mem_r32(native::kButtonsTapped);
  const uint32_t selected = c.mem_r16(row);
  uint32_t &first = lists.state_.first;
  const bool up = (tapped & native::kTappedUp) != 0u && selected < kRowsPerLine && first >= kRowsPerLine;
  const bool down = !up && (tapped & native::kTappedDown) != 0u && selected >= kRowsPerLine &&
                    first + native::kSaveFilePlaces < lists.list_.size();
  if (up || down) {
    first = up ? first - kRowsPerLine : first + kRowsPerLine;
    c.mem_w16(row, static_cast<uint16_t>(std::min(selected, lists.visible() - 1u)));
    lists.writeWindow(c);
    call(c, native::kPlaySound, "OtherFX_Play", kSoundCursor, 1u);
    call(c, native::kMenuClearInput, "RECTMENU_ClearInput");
    c.r[psx::cpu::kV0] = 0u;
    return;
  }
  c.r[psx::cpu::kA1] = lists.visible();
  guest::callOriginalToReturn(c, native::kSaveListInput, "SelectProfile_InputLogic");
}

void SaveLists::onDrawGame(Core *core) {
  Core &c = *core;
  const SaveLists &lists = session(c).saveLists;
  const uint32_t address = c.r[psx::cpu::kA0];
  const uint32_t stack = c.r[psx::cpu::kSp];
  const auto box = static_cast<uint32_t>(signedHalf(c, stack + 0x10u));
  const bool ofFile =
      fileInMemory(c) && address >= placeAddress(c, 0) && address < placeAddress(c, native::kSaveFilePlaces);
  if (!ofFile || box >= native::kSaveFilePlaces) {
    guest::callOriginalToReturn(c, native::kSaveListDrawGame, "SelectProfile_DrawAdvProfile");
    return;
  }
  const Adventure adventure = adventureAt(c, address);
  if (lists.listing_ && box >= lists.visible()) {
    return;
  }
  const bool question = half(c, native::kSaveListOverwriteQuestion) != 0u;
  const auto x = static_cast<int32_t>(static_cast<int16_t>(c.r[psx::cpu::kA1]));
  const int32_t y = question ? static_cast<int16_t>(c.r[psx::cpu::kA2]) : kLineY[box / kRowsPerLine];
  c.r[psx::cpu::kA2] = static_cast<uint32_t>(y);
  guest::callOriginalToReturn(c, native::kSaveListDrawGame, "SelectProfile_DrawAdvProfile");
  if (isEmpty(adventure) || question) {
    return;
  }
  const SavedGame game = lists.listing_ ? lists.list_[lists.state_.first + box] : placeGame(box, adventure);
  const uint32_t hub = game.hubLevel();
  if (hub >= native::kFirstHubLevel && hub <= native::kLastHubLevel) {
    const uint32_t strings = c.mem_r32(native::kLanguageStringsPointer);
    const uint32_t name = c.mem_r32(strings + (native::kStringFirstHubName + hub - native::kFirstHubLevel) * 4u);
    std::string text;
    for (uint32_t i = 0; c.mem_r8(name + i) != 0u && i < 32u; ++i) {
      text += static_cast<char>(c.mem_r8(name + i));
    }
    drawCentred(c, text, x + kBoxCentre, y + kHubLine, Font::Small, Ink::White);
  }
  drawCentred(c, game.when(), x + kBoxCentre, y + kTimeLine, Font::Small, game.place ? Ink::Silver : Ink::Orange);
}

void SaveLists::onStartCardAction(Core *core) {
  Core &c = *core;
  const uint32_t screen = half(c, native::kSaveListScreen);
  if (c.r[psx::cpu::kA0] == native::kCardActionSave && half(c, native::kSaveListAction) == native::kSaveActionSave &&
      (screen == native::kSaveScreenNewAdventure || screen == native::kSaveScreenHub) &&
      half(c, native::kSaveListLastRow) < native::kSaveFilePlaces) {
    stampPlace(c, half(c, native::kSaveListLastRow));
  }
  guest::callOriginalToReturn(c, native::kCardStartAction, "RefreshCard_StartMemcardAction");
}

} // namespace ctr::save
