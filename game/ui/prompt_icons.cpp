#include "ui/prompt_icons.h"

#include "core.h"
#include "host_input.h"
#include "title/native_ownership.h"

#include <algorithm>

namespace ctr::ui {
namespace {

using namespace psx::input;

struct ButtonIcon {
  std::uint32_t number; // in its icon group
  std::uint16_t button;
};
constexpr std::array kButtons{
    ButtonIcon{0x33u, kButtonCircle},
    ButtonIcon{0x34u, kButtonCross},
    ButtonIcon{0x35u, kButtonSquare},
    ButtonIcon{0x36u, kButtonTriangle},
};
// The icon groups of the large and the small letters.
constexpr std::array<std::uint32_t, 2> kFontGroups{4u, 5u};

bool inRam(std::uint32_t address) {
  return address >= 0x80000000u && address < 0x80200000u && (address & 3u) == 0u;
}

} // namespace

void PromptIcons::add(std::uint32_t icon, std::uint16_t button) {
  psx::gpu::TexPage page = psx::gpu::decodeTexPage(core_->mem_r16(icon + native::kIconTexturePage));
  page.blend = 0;
  if (page.depth == psx::gpu::TexDepth::Direct15) {
    return;
  }
  const auto at = std::ranges::find_if(fonts_, [&page](const psx::present::OutlineFont &font) {
    return font.page.x == page.x && font.page.y == page.y && font.page.depth == page.depth;
  });
  const auto font = static_cast<std::size_t>(at - fonts_.begin());
  if (font == glyphs_.size()) {
    return;
  }
  if (at == fonts_.end()) {
    fonts_.push_back({.page = page, .textFace = "FiraSans-Regular.ttf", .symbolFace = "FiraSans-Regular.ttf"});
  }
  const std::uint32_t texel = core_->mem_r32(icon + native::kIconFirstTexel);
  icons_.push_back({.texel = texel, .font = static_cast<std::uint8_t>(font)});
  const auto u = static_cast<std::uint8_t>(texel);
  const auto v = static_cast<std::uint8_t>(texel >> 8);
  if (std::ranges::any_of(glyphs_[font], [&](const psx::present::OutlineGlyph &glyph) {
        return glyph.u == u && glyph.v == v;
      })) {
    return;
  }
  glyphs_[font].push_back({.u = u,
                           .v = v,
                           .width = static_cast<std::uint16_t>(core_->mem_r8(icon + native::kIconRight) - u),
                           .height = static_cast<std::uint16_t>(core_->mem_r8(icon + native::kIconBottom) - v),
                           .face = psx::present::OutlineFace::Prompt,
                           .button = button,
                           .padArt = true});
}

std::span<const psx::present::OutlineFont> PromptIcons::fonts(Core &core) {
  core_ = &core;
  icons_.clear();
  fonts_.clear();
  for (std::vector<psx::present::OutlineGlyph> &glyphs : glyphs_) {
    glyphs.clear();
  }
  for (const std::uint32_t number : kFontGroups) {
    const std::uint32_t group = core.mem_r32(native::kGameTracker + native::kTrackerIconGroups + number * 4u);
    if (!inRam(group)) {
      continue;
    }
    for (const ButtonIcon &button : kButtons) {
      if (button.number >= core.mem_r16(group + native::kIconGroupCount)) {
        continue;
      }
      const std::uint32_t icon = core.mem_r32(group + native::kIconGroupIcons + button.number * 4u);
      if (inRam(icon)) {
        add(icon, button.button);
      }
    }
  }
  for (std::size_t font = 0; font < fonts_.size(); ++font) {
    fonts_[font].glyphs = glyphs_[font];
  }
  return fonts_;
}

// DecalHUD_DrawPolyGT4 draws every letter as a shaded textured quad (GP0 3Ch, 3Eh); its first texel is the third word.
std::optional<std::uint8_t> PromptIcons::glyphFont(std::uint32_t packet) const {
  if (core_ == nullptr || core_->mem_r32(packet + 4u) >> 26 != 0x3Cu >> 2) {
    return std::nullopt;
  }
  const auto at = std::ranges::find(icons_, core_->mem_r32(packet + 12u), &Icon::texel);
  return at == icons_.end() ? std::nullopt : std::optional(at->font);
}

} // namespace ctr::ui
