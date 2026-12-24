#pragma once

#include "outline_text.h"

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

class Core;

namespace ctr::ui {

// The pictures of PlayStation buttons in the game's texts (the font's *, @, [ and ^), drawn as the key or button the
// player has set. They are found by where the font's icon groups hold them now.
class PromptIcons final : public psx::present::OutlineGlyphs {
public:
  // Asked as each frame seals: one font a texture page.
  std::span<const psx::present::OutlineFont> fonts(Core &core);
  [[nodiscard]] std::optional<std::uint8_t> glyphFont(std::uint32_t packet) const override;

private:
  struct Icon {
    std::uint32_t texel = 0; // its corner's u, v and CLUT, as its packet's first texture word
    std::uint8_t font = 0;
  };

  void add(std::uint32_t icon, std::uint16_t button);

  Core *core_ = nullptr;
  std::vector<Icon> icons_;
  std::array<std::vector<psx::present::OutlineGlyph>, psx::present::kMaxOutlineFonts> glyphs_;
  std::vector<psx::present::OutlineFont> fonts_;
};

} // namespace ctr::ui
