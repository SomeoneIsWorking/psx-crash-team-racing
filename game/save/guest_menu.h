#pragma once

#include <cstdint>
#include <string_view>

class Core;

namespace ctr::save {

int32_t signedHalf(Core &core, uint32_t address);
// A guest call of the menu code with up to four arguments, from an override: the caller's link is kept.
uint32_t call(Core &core, uint32_t address, std::string_view owner, uint32_t a0 = 0, uint32_t a1 = 0);

enum class Font : uint32_t { Big = 1, Small = 2 };
enum class Ink : uint32_t { Orange = 0, Periwinkle = 1, White = 4, Silver = 22, LightGreen = 29 };
// `text` (at most 60 letters) centred on column `x` of the game's 512 x 216 screen, by DecalFont_DrawLine.
void drawCentred(Core &core, std::string_view text, int32_t x, int32_t y, Font font, Ink ink);

} // namespace ctr::save
