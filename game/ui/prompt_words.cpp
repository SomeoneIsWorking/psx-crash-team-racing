#include "ui/prompt_words.h"

#include "core.h"
#include "game.h"
#include "host_input.h"
#include "input/controls.h"
#include "title/native_ownership.h"

#include <cctype>
#include <string_view>

namespace ctr::ui {
namespace {

struct Naming {
  std::uint32_t string; // its number in the language file
  std::string_view words;
  std::uint16_t button;
};
constexpr std::array<Naming, PromptWords::kHints> kNamings{{
    {0x177u, "THE START BUTTON", psx::input::kButtonStart},
    {0x198u, "THE R1 BUTTON", psx::input::kButtonR1},
    {0x19Au, "THE R1 BUTTON", psx::input::kButtonR1},
    {0x19Cu, "THE L1 BUTTON", psx::input::kButtonL1},
    {0x19Eu, "THE SQUARE BUTTON", input::kBrake},
    {0x232u, "THE START BUTTON", psx::input::kButtonStart},
}};
constexpr std::size_t kLongestString = 512;

// In the capitals the game's font has, and never longer than the words it stands for.
std::string controlName(Core &core, const Naming &naming) {
  psx::input::HostInput &input = core.game->hostInput;
  const bool keyboard = input.glyphs().family() == psx::input::PadFamily::Keyboard;
  const psx::input::KeyCode code = keyboard ? input.keys().keyFor(naming.button) : input.keys().padFor(naming.button);
  std::string name;
  if (code != psx::input::kNoKey) {
    for (const char letter : keyboard ? psx::input::KeyMap::describe({.keys = {code}}) : input.glyphs().padName(code)) {
      if (letter == ' ' || std::isalnum(static_cast<unsigned char>(letter)) != 0) {
        name += static_cast<char>(std::toupper(static_cast<unsigned char>(letter)));
      }
    }
  }
  return name.empty() || name.size() > naming.words.size() ? "THE SET KEY" : name;
}

bool holds(Core &core, std::uint32_t address, std::string_view text) {
  for (const char letter : text) {
    if (core.mem_r8(address++) != static_cast<std::uint8_t>(letter)) {
      return false;
    }
  }
  return true;
}

} // namespace

void PromptWords::onFieldStart(Core &core) {
  const std::uint32_t table = core.mem_r32(native::kLanguageStringsPointer);
  if (table == 0u) {
    return;
  }
  for (std::size_t i = 0; i < kHints; ++i) {
    const Naming &naming = kNamings.at(i);
    Hint &hint = hints_.at(i);
    const std::uint32_t address = core.mem_r32(table + naming.string * 4u);
    if (address != hint.address) {
      std::string text;
      while (address != 0u && text.size() < kLongestString) {
        const auto letter = static_cast<char>(core.mem_r8(address + static_cast<std::uint32_t>(text.size())));
        if (letter == '\0') {
          break;
        }
        text += letter;
      }
      if (text.find(naming.words) == std::string::npos) {
        continue; // the language file is not read yet
      }
      hint = {.address = address, .retail = text};
    }
    const std::size_t at = hint.retail.find(naming.words);
    const std::string rest = controlName(core, naming) + hint.retail.substr(at + naming.words.size());
    const std::uint32_t place = address + static_cast<std::uint32_t>(at);
    if (holds(core, place, rest)) {
      continue;
    }
    for (std::size_t letter = 0; letter <= rest.size(); ++letter) {
      core.mem_w8(place + static_cast<std::uint32_t>(letter), static_cast<std::uint8_t>(rest.c_str()[letter]));
    }
  }
}

} // namespace ctr::ui
