#pragma once

#include "debug/debug_menu.h"
#include "game_runtime.h"
#include "guest_widescreen_projection.h"
#include "stock_libcd.h"
#include "stock_libgte.h"
#include "stock_vsync.h"

#include <cstdint>
#include <memory>
#include <span>

class Core;
class Game;

namespace ctr {

// CTR (SCUS_944.26) on Record: the stock libetc/libgte/libcd bindings at this executable's addresses, the title's
// own libgpu-timeout and CD leaves, and the frame driver that owns every dispatch after boot.
class Runtime final : public psx::game::GameRuntime {
public:
  // The game scans 216 lines, 12 below the television's first.
  psx::present::VisibleLines visibleLines() const override {
    return {.top = 12, .count = 216};
  }
  Runtime();

  void registerOverrides(Game &game) override;
  std::unique_ptr<psx::game::TitleSessionState> createSession(Game &game) override;
  std::unique_ptr<psx::game::FrameDriver> createFrameDriver(Game &game) override;

  bool quickSaves() const override {
    return true;
  }
  bool quickSaveReady(Core &core) const override;
  bool interpolates() const override {
    return true;
  }
  psx::present::ReplayFrame *replayFrame(Core &core) override;
  // The frame driver delivers each field itself (FrameDriver::deliverFields); the present only plans its deadline.
  std::optional<double> presentDeadline(Core &core, psx::frame::FieldCadence cadence) override;
  // A change of main-loop state, level or loading bit between two committed fields.
  bool sealedFrameIsCut(Core &core) const override;
  // The base nullptr would resolve every plan to 4:3.
  const psx::present::GuestWidescreenProjection *guestWidescreenProjection() const override;
  const psx::game::TitleDebugMenu &debugMenu() const override {
    return debugMenu_;
  }

  [[nodiscard]] const psx::cd::StockLibcd &libcd() const {
    return libcd_;
  }

  std::span<const psx::game::TitleIntSetting> titleIntSettings() const override;
  psx::input::KeyLayout keyLayout() const override;
  psx::input::TouchLayout touchLayout() const override;
  std::uint32_t touchButtonsShown(Core &core) const override;
  psx::input::EscapeStep escapeStep(Core &core) const override;
  bool skippable(Core &core) const override;
  std::uint32_t padPorts() const override {
    return psx::input::kMaxPadPorts;
  }
  bool keyboardPlaysAlone() const override;
  std::uint16_t playerButtons(Core &core, std::uint32_t port, std::uint16_t mask) override;
  psx::input::PadPacket padAnswer(Core &core, const psx::input::PadPacket &packet) override;
  const psx::ui::MenuSkin *menuSkin() const override;
  std::span<const psx::present::OutlineFont> outlineFonts(Core &core) const override;
  const psx::present::OutlineGlyphs *outlineGlyphs(Core &core) const override;

  // The runtime of the title running on `core`; another title's core stops the run.
  static const Runtime &from(const Core &core);

private:
  psx::hle::StockVSync vsync_;
  psx::hle::StockLibgte libgte_;
  // The guest interrupt delivers CD data-ready: 0x8001C7FC walks [0x8008D708] 2 -> 3 -> 4 per audio sector,
  // and state zero waits on it at 0x8003C94C.
  psx::cd::GuestInterruptLibcd libcd_;
  psx::present::GuestWidescreenProjection widescreen_;
  DebugMenu debugMenu_;
};

} // namespace ctr
