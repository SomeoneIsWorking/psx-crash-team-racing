#include "runtime/runtime.h"

#include "core.h"
#include "ctr_menu_skin.h"
#include "execution/platform_leaves.h"
#include "frame/frame_driver.h"
#include "game.h"
#include "input/controls.h"
#include "runtime/session.h"
#include "title/native_ownership.h"
#include "ui/game_options.h"

#include <lucent/log.h>

#include <cstdlib>

namespace ctr {
namespace {

// CdRead is the title's wrapper (the owed completion callback) and CdSync answers as CdInit expects.
constexpr psx::cd::StockLibcd::Entries kLibcdEntries{.readSync = native::kCdReadSync, .command = native::kCdCommand};
// libcd's CdlDataReady, from the callback's own bytes; a synchronous CdRead owes no INT1 completion.
constexpr psx::cd::GuestInterruptLibcd::Completion kCdReadyCompletion{.status = native::kCdReadyCompletionStatus,
                                                                      .perStockRead = false};

} // namespace

Runtime::Runtime()
    : vsync_({.entry = native::kVSync, .queryCounter = native::kVSyncQueryCounter}),
      libgte_({.setGeomOffset = native::kSetGeomOffset, .setGeomScreen = native::kSetGeomScreen}),
      libcd_(kLibcdEntries, {}, native::kCdReadyCallbackSlot, kCdReadyCompletion) {}

const Runtime &Runtime::from(const Core &core) {
  const auto *const runtime = dynamic_cast<const Runtime *>(&core.runtime);
  if (runtime == nullptr) {
    lucent::error("ctr-runtime", "a CTR owner ran on a core with no CTR runtime");
    std::abort();
  }
  return *runtime;
}

void Runtime::registerOverrides(Game &game) {
  vsync_.bind(game);
  libgte_.bind(game);
  libcd_.bind(game);
  bindPlatformLeaves(game);
  game.cardAutosave.setHostOnly(true);
}

std::unique_ptr<psx::game::TitleSessionState> Runtime::createSession(Game &) {
  return std::make_unique<Session>();
}

std::unique_ptr<psx::game::FrameDriver> Runtime::createFrameDriver(Game &game) {
  return std::make_unique<FrameDriver>(game);
}

bool Runtime::quickSaveReady(Core &core) const {
  return core.game->frameDriverAs<FrameDriver>().atRest(core);
}

std::optional<double> Runtime::presentDeadline(Core &core, psx::frame::FieldCadence cadence) {
  return core.game->framePacer.presentedFieldsDeadline(core, cadence);
}

psx::present::ReplayFrame *Runtime::replayFrame(Core &core) {
  return &session(core).drawReplay.frame();
}

bool Runtime::sealedFrameIsCut(Core &core) const {
  return session(core).sceneCut.isCut();
}

std::span<const psx::game::TitleIntSetting> Runtime::titleIntSettings() const {
  return ui::GameOptions::settings();
}

psx::input::KeyLayout Runtime::keyLayout() const {
  return input::keyLayout();
}

psx::input::TouchLayout Runtime::touchLayout() const {
  return input::touchLayout();
}

std::uint32_t Runtime::touchButtonsShown(Core &core) const {
  return input::touchButtonsShown(core);
}

psx::input::EscapeStep Runtime::escapeStep(Core &core) const {
  return input::escapeStep(core);
}

bool Runtime::skippable(Core &core) const {
  return input::skippable(core);
}

psx::input::PadPacket Runtime::padAnswer(Core &core, const psx::input::PadPacket &packet) {
  return session(core).driveKeys.answer(core, packet);
}

bool Runtime::keyboardPlaysAlone() const {
  return ui::GameOptions::keyboardPlaysAlone();
}

std::uint16_t Runtime::playerButtons(Core &core, std::uint32_t port, std::uint16_t mask) {
  return session(core).driveKeys.buttons(core, port, mask);
}

std::span<const psx::present::OutlineFont> Runtime::outlineFonts(Core &core) const {
  return session(core).promptIcons.fonts(core);
}

const psx::present::OutlineGlyphs *Runtime::outlineGlyphs(Core &core) const {
  return &session(core).promptIcons;
}

const psx::ui::MenuSkin *Runtime::menuSkin() const {
  return &ctr_menu::skin;
}

const psx::present::GuestWidescreenProjection *Runtime::guestWidescreenProjection() const {
  return &widescreen_;
}

} // namespace ctr
