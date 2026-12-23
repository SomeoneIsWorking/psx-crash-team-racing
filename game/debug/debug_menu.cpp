#include "debug/debug_menu.h"

#include "core.h"
#include "debug/level_warp.h"
#include "frame/frame_driver.h"
#include "game.h"
#include "title/native_ownership.h"

#include <lucent/log.h>

#include <vector>

namespace ctr {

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
      .refusal =
          [](Core &core) {
            return core.game->frameDriverIf<FrameDriver>() != nullptr && LevelWarp::legal(core)
                       ? std::string()
                       : "a warp is legal only during a race or in an adventure hub with no hint and no load pending";
          },
  });
}

} // namespace ctr
