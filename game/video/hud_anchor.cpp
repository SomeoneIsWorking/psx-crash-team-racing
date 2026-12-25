#include "video/hud_anchor.h"

#include "core.h"
#include "execution/guest_turns.h"
#include "frame/frame_driver.h"
#include "frame/ordering_table_head.h"
#include "game.h"
#include "gte_control.h"
#include "guest_redraw.h"
#include "hud_anchor_packets.h"
#include "r3000.h"
#include "title/native_ownership.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <lucent/log.h>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace ctr {
namespace {

// One element: a drawer, or a shared drawer only when a race frame (UI_RenderFrame_Racing or _CrystChall) calls it
// directly; a group's lead sets the shift its instance takes.
struct Element {
  uint32_t address = 0;
  const char *name = nullptr;
  bool fromRaceFrameOnly = false;
  std::optional<HudAnchor::Group> group;
  // The top left corner, the one without a touch control.
  psx::present::HudRow row = psx::present::HudRow::Other;
};

constexpr std::array kElements{
    Element{.address = native::kUiMapDrawMap, .name = "HUD UI_Map_DrawMap"},
    Element{.address = native::kUiMapDrawDrivers, .name = "HUD UI_Map_DrawDrivers"},
    Element{.address = native::kUiMapDrawGhosts, .name = "HUD UI_Map_DrawGhosts"},
    Element{.address = native::kUiMapDrawTracking, .name = "HUD UI_Map_DrawTracking"},
    Element{.address = native::kUiDrawRaceClock, .name = "HUD UI_DrawRaceClock", .row = psx::present::HudRow::Top},
    Element{.address = native::kUiDrawPosSuffix, .name = "HUD UI_DrawPosSuffix", .group = HudAnchor::Group::Rank},
    Element{.address = native::kUiDrawLapCount, .name = "HUD UI_DrawLapCount"},
    Element{.address = native::kUiWeaponDrawSelf, .name = "HUD UI_Weapon_DrawSelf"},
    Element{.address = native::kUiWeaponDrawBg, .name = "HUD UI_Weapon_DrawBG"},
    Element{.address = native::kUiDrawNumWumpa, .name = "HUD UI_DrawNumWumpa", .group = HudAnchor::Group::Wumpa},
    Element{.address = native::kUiDrawNumTimebox, .name = "HUD UI_DrawNumTimebox"},
    Element{.address = native::kUiDrawNumRelic, .name = "HUD UI_DrawNumRelic", .group = HudAnchor::Group::Relic},
    Element{.address = native::kUiDrawNumTrophy, .name = "HUD UI_DrawNumTrophy", .group = HudAnchor::Group::Trophy},
    Element{.address = native::kUiDrawLimitClock, .name = "HUD UI_DrawLimitClock", .row = psx::present::HudRow::Top},
    Element{.address = native::kUiDrawNumCrystal, .name = "HUD UI_DrawNumCrystal", .group = HudAnchor::Group::Crystal},
    Element{.address = native::kUiDrawBattleScores, .name = "HUD UI_DrawBattleScores"},
    Element{.address = native::kUiDrawSpeedNeedle, .name = "HUD UI_DrawSpeedNeedle"},
    Element{.address = native::kUiDrawSpeedBg, .name = "HUD UI_DrawSpeedBG"},
    Element{.address = native::kUiJumpMeterDraw, .name = "HUD UI_JumpMeter_Draw"},
    Element{.address = native::kUiDrawSlideMeter, .name = "HUD UI_DrawSlideMeter"},
    Element{.address = native::kUiDrawRankedDrivers, .name = "HUD UI_DrawRankedDrivers"},
    Element{.address = native::kDecalFontDrawLine, .name = "HUD DecalFont_DrawLine", .fromRaceFrameOnly = true},
    Element{.address = native::kDecalHudDrawPolyGt4, .name = "HUD DecalHUD_DrawPolyGT4", .fromRaceFrameOnly = true},
};

// A group's instance: the one in the player's driver slot, or the reward instance of a static model.
struct GroupInstance {
  uint32_t driverOffset = 0;
  uint32_t rewardModel = 0;
};

constexpr std::array<GroupInstance, static_cast<std::size_t>(HudAnchor::Group::Count)> kGroupInstances{{
    {.driverOffset = native::kDriverRankDigitOffset},
    {.driverOffset = native::kDriverWumpaFruitOffset},
    {.rewardModel = native::kModelRelic},
    {.rewardModel = native::kModelTrophy},
    {.rewardModel = native::kModelCrystal},
}};

bool isGroupInstance(Core &core, const GroupInstance &group, uint32_t tracker, uint32_t driver, uint32_t instance) {
  if (group.driverOffset != 0u) {
    return driver != 0u && instance == core.mem_r32(driver + group.driverOffset);
  }
  const uint32_t model = core.mem_r32(tracker + native::kTrackerModelsOffset + group.rewardModel * 4u);
  const uint32_t thread = core.mem_r32(instance + native::kInstanceThreadOffset);
  return model != 0u && core.mem_r32(instance + native::kInstanceModelOffset) == model && thread != 0u &&
         core.mem_r32(thread + native::kThreadTickOffset) == native::kUiThTickReward;
}

// One view, or two one above the other; three and four are quarters.
constexpr uint32_t kFullWidthViews = 2u;

// Longer than any list the instance pool can queue.
constexpr uint32_t kRenderListLimit = 0x10000u;
constexpr uint32_t kPacketCountShift = 24u;
constexpr uint32_t kPacketLinkMask = 0x00FFFFFFu;

HudAnchor &owner(Core &core) {
  return core.game->frameDriverAs<FrameDriver>().hudAnchor();
}

bool calledFromRaceFrame(const Core &core) {
  const uint32_t caller = core.r[psx::cpu::kRa];
  return (caller >= native::kUiRenderFrameRacing && caller < native::kUiRenderFrameRacingEnd) ||
         (caller >= native::kUiRenderFrameCrystal && caller < native::kUiRenderFrameCrystalEnd);
}

template <std::size_t Index> void drawAnchored(Core *core) {
  constexpr Element element = kElements[Index];
  Core &c = *core;
  const uint32_t tracker = c.mem_r32(native::kGameTrackerPointer);
  if ((element.fromRaceFrameOnly && !calledFromRaceFrame(c)) ||
      c.mem_r8(tracker + native::kTrackerPlayerCountOffset) > kFullWidthViews) {
    guest::callOriginalToReturn(c, element.address, element.name);
    return;
  }
  const uint32_t driver = c.r[psx::cpu::kA2]; // of a group's element
  const uint32_t buffer = c.mem_r32(tracker + native::kTrackerBackBufferOffset);
  const uint32_t first = c.mem_r32(buffer + native::kBufferPrimCursorOffset);
  guest::callOriginalToReturn(c, element.address, element.name);
  const int dx =
      psx::present::anchorHudElement(c,
                                     orderingTableHead(c, tracker),
                                     {.first = first, .end = c.mem_r32(buffer + native::kBufferPrimCursorOffset)},
                                     c.game->guestDisplay.plan().nativeExtent.width / 2,
                                     element.row);
  if constexpr (element.group.has_value()) {
    if (*element.group == HudAnchor::Group::Wumpa && c.mem_r8(tracker + native::kTrackerPlayerCountOffset) > 1u) {
      return; // its instance draws into a texture; drawSharedFruit moves the quads
    }
    owner(c).shiftGroup(*element.group, driver, dx);
  }
}

// The quads that show the shared fruit, each anchored like the count beside it: the last packets the call takes from
// the pool. The draw environment before them takes more of it than its packet counts.
void drawSharedFruit(Core *core) {
  constexpr uint32_t kQuadBytes = 0x28u;
  constexpr uint32_t kQuadWords = 9u;
  constexpr uint32_t kTexturedQuad = 0x2Cu;
  constexpr uint32_t kShapeMask = 0xFCu;
  Core &c = *core;
  const uint32_t tracker = c.mem_r32(native::kGameTrackerPointer);
  const uint32_t cursor = c.mem_r32(tracker + native::kTrackerBackBufferOffset) + native::kBufferPrimCursorOffset;
  const uint32_t first = c.mem_r32(cursor);
  guest::callOriginalToReturn(c, native::kUiRenderFrameWumpa, "UI_RenderFrame_Wumpa3D_2P3P4P");
  const uint32_t players = c.mem_r8(tracker + native::kTrackerPlayerCountOffset);
  if (players > kFullWidthViews) {
    return;
  }
  uint32_t end = c.mem_r32(cursor);
  for (uint32_t player = 0; player < players && end >= first + kQuadBytes; ++player, end -= kQuadBytes) {
    const uint32_t quad = end - kQuadBytes;
    if (c.mem_r8(quad + 3u) != kQuadWords || (c.mem_r8(quad + 7u) & kShapeMask) != kTexturedQuad) {
      return;
    }
    psx::present::anchorHudElement(c,
                                   orderingTableHead(c, tracker),
                                   {.first = quad, .end = end},
                                   c.game->guestDisplay.plan().nativeExtent.width / 2);
  }
}

void drawInstances(Core *core) {
  owner(*core).drawInstances(*core);
}

template <std::size_t... Index> constexpr auto makeBindings(std::index_sequence<Index...>) {
  return std::array<FieldOverrideBinding, sizeof...(Index) + 2>{
      {{.address = kElements[Index].address, .name = kElements[Index].name, .function = drawAnchored<Index>}...,
       {.address = native::kUiRenderFrameWumpa, .name = "HUD UI_RenderFrame_Wumpa3D", .function = drawSharedFruit},
       {.address = native::kRenderBucketExecute, .name = "HUD RenderBucket_Execute", .function = drawInstances}}};
}

constexpr auto kBindings = makeBindings(std::make_index_sequence<kElements.size()>{});

// A shifted group's instance at its place in the render list.
struct Target {
  uint32_t entry = 0;
  int dx = 0;
};

// The words of its packets as the sandboxed run drew them.
struct Drawn {
  int dx = 0;
  std::vector<uint32_t> words;
};

// Whether the packets at `address` are these, whatever they link to.
bool holds(Core &core, uint32_t address, std::span<const uint32_t> words) {
  uint32_t tag = 0; // the next packet's
  for (uint32_t word = 0; word < words.size(); ++word) {
    uint32_t differs = core.mem_r32(address + word * 4u) ^ words[word];
    if (word == tag) {
      tag += (words[word] >> kPacketCountShift) + 1u;
      differs &= ~kPacketLinkMask;
    }
    if (differs != 0u) {
      return false;
    }
  }
  return true;
}

} // namespace

std::span<const FieldOverrideBinding> HudAnchor::bindings() {
  return kBindings;
}

void HudAnchor::shiftGroup(Group group, uint32_t driver, int dx) {
  std::erase_if(shifts_, [&](const Shift &shift) {
    return shift.group == group && shift.driver == driver;
  });
  if (dx != 0) {
    shifts_.push_back({.group = group, .driver = driver, .dx = dx});
  }
}

void HudAnchor::drawInstances(Core &core) {
  const uint32_t list = core.r[psx::cpu::kA0];
  const uint32_t primMem = core.r[psx::cpu::kA1];
  const psx::present::GteControl gte = psx::present::readGteControl(core.gte());
  const uint32_t first = core.mem_r32(primMem + native::kPrimMemCursorOffset);
  guest::callOriginalToReturn(core, native::kRenderBucketExecute, "RenderBucket_Execute");
  const auto shifts = std::exchange(shifts_, {});
  if (shifts.empty()) {
    return;
  }
  const uint32_t tracker = core.mem_r32(native::kGameTrackerPointer);
  std::vector<Target> targets;
  for (uint32_t entry = 0; core.mem_r32(list + entry * native::kRenderListEntryBytes) != 0u; ++entry) {
    if (entry == kRenderListLimit) {
      lucent::error("ctr-hud", "RenderBucket_Execute list 0x{:08X} has no end", list);
      std::abort();
    }
    const uint32_t instance =
        core.mem_r32(list + entry * native::kRenderListEntryBytes + native::kRenderListInstanceOffset);
    const auto shift = std::ranges::find_if(shifts, [&](const Shift &candidate) {
      const GroupInstance &group = kGroupInstances[static_cast<std::size_t>(candidate.group)];
      return isGroupInstance(core, group, tracker, candidate.driver, instance);
    });
    if (shift != shifts.end()) {
      targets.push_back({.entry = entry, .dx = shift->dx});
    }
  }
  if (targets.empty()) {
    return;
  }

  // Each target alone in a sandbox, with the GTE as the call found it: its packets there are the ones the call left
  // somewhere in the pool.
  std::vector<Drawn> drawn;
  {
    psx::present::GuestRedraw redraw(core);
    for (const Target &target : targets) {
      psx::present::writeGteControl(core.gte(), gte);
      const uint32_t entry = list + target.entry * native::kRenderListEntryBytes;
      const uint32_t next = core.mem_r32(entry + native::kRenderListEntryBytes);
      redraw.writeWord(entry + native::kRenderListEntryBytes, 0u);
      const uint32_t start = core.mem_r32(primMem + native::kPrimMemCursorOffset);
      const std::array<uint32_t, 2> arguments{entry, primMem};
      if (!redraw.run(native::kRenderBucketExecute, arguments)) {
        lucent::error("ctr-hud", "RenderBucket_Execute entry {} did not draw in a redraw", target.entry);
        std::abort();
      }
      redraw.writeWord(entry + native::kRenderListEntryBytes, next);
      Drawn packets{.dx = target.dx};
      const uint32_t end = core.mem_r32(primMem + native::kPrimMemCursorOffset);
      for (uint32_t address = start; address < end; address += 4u) {
        packets.words.push_back(core.mem_r32(address));
      }
      if (!packets.words.empty()) {
        drawn.push_back(std::move(packets));
      }
    }
  }

  const uint32_t root = orderingTableHead(core, tracker);
  const uint32_t poolEnd = core.mem_r32(primMem + native::kPrimMemCursorOffset);
  for (const Drawn &packets : drawn) {
    const uint32_t bytes = static_cast<uint32_t>(packets.words.size()) * 4u;
    uint32_t packet = first;
    while (packet + bytes <= poolEnd && !holds(core, packet, packets.words)) {
      packet += ((core.mem_r32(packet) >> kPacketCountShift) + 1u) * 4u;
    }
    if (packet + bytes > poolEnd) {
      lucent::warn("ctr-hud", "a HUD instance's packets are not in the pool; it stays at its 4:3 place");
      continue;
    }
    psx::present::moveHudElement(core, root, {.first = packet, .end = packet + bytes}, packets.dx);
  }
}

} // namespace ctr
