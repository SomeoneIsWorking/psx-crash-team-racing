#pragma once

#include "emit_memory.h"
#include "title/native_ownership.h"

#include <cstdint>

namespace ctr {

// MATH_Sin and MATH_Cos: 4096 angle units to the turn, 12 fraction bits. The table packs two 16-bit quarter-wave
// samples per word.
inline int32_t sine(const psx::present::EmitMemory &mem, uint32_t angle) {
  uint32_t word = mem.mem_r32(native::kTrigTable + (angle & 0x3FFu) * 4u);
  if ((angle & 0x400u) == 0u) {
    word <<= 16;
  }
  int32_t value = static_cast<int32_t>(word) >> 16;
  if ((angle & 0x800u) != 0u) {
    value = -value;
  }
  return value;
}

inline int32_t cosine(const psx::present::EmitMemory &mem, uint32_t angle) {
  return sine(mem, angle + 0x400u);
}

} // namespace ctr
