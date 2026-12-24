#include "ui/title_menu.h"

#include "core.h"
#include "execution/guest_turns.h"
#include "runtime/session.h"
#include "save/guest_menu.h"
#include "title/native_ownership.h"
#include "ui/options_menu.h"

#include <algorithm>
#include <array>

namespace ctr::ui {
namespace {

constexpr uint32_t kScrapbookString = 0x234u;
// ADVENTURE to HIGH SCORE, string ids 0x4C to 0x51, then the scrapbook once it is open.
constexpr uint32_t kRetailRows = 6u;
constexpr uint32_t kRowsWithScrapbook = kRetailRows + 1u;
constexpr uint32_t kMostRows = kRowsWithScrapbook + 2u;
// The port's table lies over both of retail's, which end where the menu begins.
static_assert(native::kMainMenuRows + (kMostRows + 1u) * native::kMenuRowBytes <= native::kMainMenu);

constexpr uint32_t kRows = native::kMainMenu + native::kMenuRowsOffset;
constexpr uint32_t kSelected = native::kMainMenu + native::kMenuRowSelectedOffset;

uint32_t stringAt(Core &core, uint32_t row) {
  return core.mem_r16(native::kMainMenuRows + row * native::kMenuRowBytes);
}

void writeRow(Core &core, uint32_t table, uint32_t row, uint32_t count, uint32_t string) {
  const uint32_t address = table + row * native::kMenuRowBytes;
  core.mem_w16(address, static_cast<uint16_t>(string));
  core.mem_w8(address + 2u, static_cast<uint8_t>(row == 0u ? 0u : row - 1u));
  core.mem_w8(address + 3u, static_cast<uint8_t>(row + 1u < count ? row + 1u : row));
  core.mem_w8(address + 4u, static_cast<uint8_t>(row));
  core.mem_w8(address + 5u, static_cast<uint8_t>(row));
}

void endRows(Core &core, uint32_t table, uint32_t count) {
  core.mem_w16(table + count * native::kMenuRowBytes, static_cast<uint16_t>(native::kMenuRowsEnd));
}

uint32_t retailString(uint32_t row) {
  return row < kRetailRows ? native::kStringAdventure + row : kScrapbookString;
}

void writeRetailTable(Core &core, uint32_t table, uint32_t count) {
  for (uint32_t row = 0; row < count; ++row) {
    writeRow(core, table, row, count, retailString(row));
  }
  endRows(core, table, count);
}

// The rows the port adds, as the table in guest memory holds them now.
struct PortRows {
  bool continues = false;
  bool options = false;

  static PortRows read(Core &core) {
    PortRows rows;
    rows.continues = stringAt(core, 0u) == native::kStringContinue;
    for (uint32_t row = 0; row < kMostRows && stringAt(core, row) != native::kMenuRowsEnd; ++row) {
      rows.options = rows.options || stringAt(core, row) == native::kStringOptions;
    }
    return rows;
  }
};

// The port's table; returns its last row, OPTIONS.
uint32_t writePortTable(Core &core, bool continues, uint32_t retailCount) {
  const uint32_t first = continues ? 1u : 0u;
  const uint32_t count = first + retailCount + 1u;
  if (continues) {
    writeRow(core, native::kMainMenuRows, 0u, count, native::kStringContinue);
  }
  for (uint32_t row = 0; row < retailCount; ++row) {
    writeRow(core, native::kMainMenuRows, first + row, count, retailString(row));
  }
  writeRow(core, native::kMainMenuRows, count - 1u, count, native::kStringOptions);
  endRows(core, native::kMainMenuRows, count);
  core.mem_w32(kRows, native::kMainMenuRows);
  return count - 1u;
}

} // namespace

std::span<const FieldOverrideBinding> TitleMenu::bindings() {
  static constexpr std::array<FieldOverrideBinding, 1> kBindings{{
      {native::kMainMenuProc, "main menu rows", onMainMenu, native::kFrontEndImage},
  }};
  return kBindings;
}

void TitleMenu::onMainMenu(Core *guest) {
  Core &core = *guest;
  const auto original = [&core] {
    guest::callOriginalToReturn(core, native::kMainMenuProc, "MM_MenuProc_Main");
  };
  if (core.r[psx::cpu::kA0] != native::kMainMenu) {
    original();
    return;
  }
  const PortRows present = PortRows::read(core);
  int32_t row = save::signedHalf(core, kSelected);
  const bool taken = core.mem_r16(native::kMainMenu + native::kMenuCallReasonOffset) == native::kMenuCallTaken;
  const bool onOptions =
      present.options && row >= 0 && stringAt(core, static_cast<uint32_t>(row)) == native::kStringOptions;
  if (taken && onOptions) {
    OptionsMenu::open(core);
    return;
  }
  if (OptionsMenu::isOpen(core)) {
    // The demo waits for the menu to close.
    core.mem_w32(native::kGameTracker + native::kTrackerDemoCountdownOffset, native::kDemoCountdownFrames);
  }
  if (present.options) {
    writeRetailTable(core, native::kMainMenuRows, kRetailRows);
    writeRetailTable(core, native::kMainMenuRowsWithScrapbook, kRowsWithScrapbook);
    core.mem_w32(kRows, native::kMainMenuRows);
    if (present.continues && row > 0) {
      core.mem_w16(kSelected, static_cast<uint16_t>(row - 1));
    }
  }
  // CONTINUE goes in as ADVENTURE, which sets the mode up.
  original();
  save::TitleContinue &saved = session(core).titleContinue;
  if (taken && present.continues && row == 0) {
    saved.choose(core);
  }
  const bool continues = saved.hasSave(core);
  const uint32_t retailCount =
      core.mem_r32(kRows) == native::kMainMenuRowsWithScrapbook ? kRowsWithScrapbook : kRetailRows;
  const uint32_t last = writePortTable(core, continues, retailCount);
  // The cursor keeps its row while CONTINUE comes or goes; on ADVENTURE, the first, it goes to CONTINUE.
  if (row > 0) {
    row += (continues ? 1 : 0) - (present.continues ? 1 : 0);
    row = onOptions ? static_cast<int32_t>(last) : std::min(row, static_cast<int32_t>(last));
  }
  core.mem_w16(kSelected, static_cast<uint16_t>(row));
}

} // namespace ctr::ui
