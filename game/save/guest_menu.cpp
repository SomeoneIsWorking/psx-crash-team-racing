#include "save/guest_menu.h"

#include "core.h"
#include "execution/guest_turns.h"
#include "title/native_ownership.h"

#include <algorithm>

namespace ctr::save {
namespace {

constexpr uint32_t kCentre = 0x8000u;
// The callee's argument words, then the text, on the guest's own stack.
constexpr uint32_t kFrameBytes = 0x60u;
constexpr uint32_t kFifthArgument = 0x10u;
constexpr uint32_t kTextOffset = 0x20u;
constexpr uint32_t kTextLimit = kFrameBytes - kTextOffset - 1u;

} // namespace

int32_t signedHalf(Core &core, uint32_t address) {
  return static_cast<int16_t>(core.mem_r16(address));
}

uint32_t call(Core &core, uint32_t address, std::string_view owner, uint32_t a0, uint32_t a1) {
  const uint32_t link = core.r[psx::cpu::kRa];
  core.r[psx::cpu::kA0] = a0;
  core.r[psx::cpu::kA1] = a1;
  guest::callToReturn(core, address, owner);
  core.r[psx::cpu::kRa] = link;
  return core.r[psx::cpu::kV0];
}

void drawCentred(Core &core, std::string_view text, int32_t x, int32_t y, Font font, Ink ink) {
  const uint32_t link = core.r[psx::cpu::kRa];
  const uint32_t stack = core.r[psx::cpu::kSp];
  const uint32_t frame = stack - kFrameBytes;
  const auto letters = static_cast<uint32_t>(std::min<std::size_t>(text.size(), kTextLimit));
  for (uint32_t i = 0; i < letters; ++i) {
    core.mem_w8(frame + kTextOffset + i, static_cast<uint8_t>(text[i]));
  }
  core.mem_w8(frame + kTextOffset + letters, 0u);
  core.mem_w32(frame + kFifthArgument, kCentre | static_cast<uint32_t>(ink));
  core.r[psx::cpu::kSp] = frame;
  core.r[psx::cpu::kA0] = frame + kTextOffset;
  core.r[psx::cpu::kA1] = static_cast<uint32_t>(x);
  core.r[psx::cpu::kA2] = static_cast<uint32_t>(y);
  core.r[psx::cpu::kA3] = static_cast<uint32_t>(font);
  guest::callToReturn(core, native::kDecalFontDrawLine, "DecalFont_DrawLine");
  core.r[psx::cpu::kSp] = stack;
  core.r[psx::cpu::kRa] = link;
}

} // namespace ctr::save
