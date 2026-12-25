#include "debug/debug_menu.h"

#include "core.h"
#include "debug/level_warp.h"
#include "frame/frame_driver.h"
#include "game.h"
#include "title/native_ownership.h"
#include "video/scene_cut.h"

#include <lucent/log.h>

#include <vector>

namespace ctr {
namespace {

std::string warpRefused(Core &core) {
  return core.game->frameDriverIf<FrameDriver>() != nullptr && LevelWarp::legal(core)
             ? std::string()
             : "a warp is legal only during a race, in the main menu or in an adventure hub with no hint and no load "
               "pending";
}

} // namespace

DebugMenu::DebugMenu() {
  warp({
      .levels = {"place"},
      .places =
          [](Core &) {
            std::vector<psx::game::WarpPlace> tracks;
            for (std::uint32_t level = 0; level <= native::kLastRaceTrackLevel; ++level) {
              tracks.push_back({
                  .name = lucent::format("track 0x{:02X}", level),
                  .arrive =
                      [level](Core &core) {
                        return core.game->frameDriverAs<FrameDriver>().armWarp(level);
                      },
              });
            }
            // The adventure: its hubs through the main menu's adventure setup, then the hub's own link and swap.
            for (std::uint32_t level = native::kFirstHubLevel; level <= native::kLastHubLevel; ++level) {
              tracks.push_back({
                  .name = lucent::format("adventure hub 0x{:02X}", level),
                  .arrive =
                      [level](Core &core) {
                        return core.game->frameDriverAs<FrameDriver>().armWarp(level);
                      },
              });
            }
            for (const bool thenSwap : {false, true}) {
              for (std::uint32_t link = 0; link < 3u; ++link) {
                tracks.push_back({
                    .name = lucent::format("hub link {}{}", link, thenSwap ? " and swap" : ""),
                    .arrive =
                        [link, thenSwap](Core &core) {
                          return core.game->frameDriverAs<FrameDriver>().armHubLink(link, thenSwap);
                        },
                });
              }
            }
            tracks.push_back({
                .name = "hub swap",
                .arrive =
                    [](Core &core) {
                      return core.game->frameDriverAs<FrameDriver>().armHubSwap();
                    },
            });
            return tracks;
          },
      .refusal = warpRefused,
  });
  using psx::game::DebugParam;
  verb({
      .name = "race",
      .summary = "a race of any mode",
      .params = {DebugParam::word("mode", psx::game::DebugNames::of(RaceSetup::kModeNames)),
                 DebugParam::integer("people", 1, 4),
                 DebugParam::hex("level", 0, native::kLastArenaLevel)},
      .run =
          [](const psx::game::DebugCall &call) {
            const RaceSetup race{.mode = static_cast<RaceSetup::Mode>(call.values.u32(0)),
                                 .players = call.values.u32(1),
                                 .level = call.values.u32(2)};
            const std::string refusal = race.refusal();
            call.reply =
                refusal.empty() ? call.core.game->frameDriverAs<FrameDriver>().armRace(race) : "refused: " + refusal;
          },
      .refusal = warpRefused,
  });
  verb({
      .name = "checkpoint",
      .summary = "the karts at a checkpoint of the track",
      .params = {DebugParam::integer("number", 0, 255)},
      .run =
          [](const psx::game::DebugCall &call) {
            call.reply = placeAtCheckpoint(call.core, call.values.u32(0));
          },
      .refusal =
          [](Core &core) {
            return warpRefused(core).empty() && SceneCut::read(core).levelId <= native::kLastHubLevel
                       ? std::string()
                       : "karts can be moved in a race or an adventure hub";
          },
  });
}

} // namespace ctr
