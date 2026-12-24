#include "video/pause_backdrop.h"

#include "core.h"
#include "execution/guest_turns.h"
#include "frame_record.h"
#include "gpu_device.h"
#include "title/native_ownership.h"

#include <cstdint>

namespace ctr {
namespace {

constexpr int kPictureWidth = 512;
constexpr int kPictureHeight = 216;
constexpr int kBufferRows = 0x128;

// Four 4-bit texels a halfword.
constexpr int kPageX = 512;
constexpr int kPageWidth = kPictureWidth / 4;
constexpr int kFourBitMode = 0;

} // namespace

void savePauseBackdrop(Core *core) {
  Core &c = *core;
  const uint32_t tracker = c.r[4];
  const int buffer = static_cast<int>(c.mem_r32(tracker + native::kTrackerSwapchainIndexOffset));
  guest::callOriginalToReturn(c, native::kPauseScreenshot, "ElimBG_SaveScreenshot_Full");
  // After the call: the frame that loads the page also draws it, and a load would end the declaration.
  c.gpuDevice().declareReadBack({.readX = 0,
                                 .readY = buffer * kBufferRows,
                                 .readWidth = kPictureWidth,
                                 .readHeight = kPictureHeight,
                                 .pageX = kPageX,
                                 .pageY = 0,
                                 .pageWidth = kPageWidth,
                                 .pageHeight = kPictureHeight,
                                 .texMode = kFourBitMode,
                                 .green = 1,
                                 .shift = 1});
}

} // namespace ctr
