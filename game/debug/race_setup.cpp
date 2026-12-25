#include "debug/race_setup.h"

#include "core.h"
#include "execution/guest_turns.h"
#include "title/native_ownership.h"

#include <cmath>
#include <lucent/log.h>
#include <numbers>
#include <utility>

namespace ctr {
namespace {

constexpr uint32_t kLaps = 3u;
// The five hubs' boss races: track, bossID, the boss's character.
struct BossRace {
  uint32_t level;
  uint32_t boss;
  uint16_t character;
};
constexpr std::array<BossRace, 5> kBossRaces{
    {{0x0Du, 4u, 15u}, {0x06u, 0u, 10u}, {0x05u, 1u, 9u}, {0x01u, 2u, 11u}, {0x07u, 3u, 8u}}};

const BossRace *bossRaceAt(uint32_t level) {
  for (const BossRace &race : kBossRaces) {
    if (race.level == level) {
      return &race;
    }
  }
  return nullptr;
}

constexpr uint32_t kEveryMode = native::kGameModeBattle | native::kGameModeTimeTrial | native::kGameModeAdventure |
                                native::kGameModeAdventureArena | native::kGameModeArcade |
                                native::kGameModeAdventureCup | native::kGameModeRelicRace |
                                native::kGameModeCrystalChallenge | native::kGameModeBossRace |
                                native::kGameModeBattleLimits;

} // namespace

bool RaceSetup::adventure() const {
  return mode == Mode::Trophy || mode == Mode::Token || mode == Mode::Relic || mode == Mode::Crystal ||
         mode == Mode::Boss || mode == Mode::GemCup;
}

std::string RaceSetup::refusal() const {
  const bool arena = mode == Mode::Battle || mode == Mode::Crystal;
  if (arena != (level > native::kLastRaceTrackLevel)) {
    return arena ? "this mode is played in an arena, 0x12 to 0x18" : "this mode is played on a track, 0x00 to 0x11";
  }
  if (mode == Mode::Boss && bossRaceAt(level) == nullptr) {
    return "bosses race on 0x01, 0x05, 0x06, 0x07 and 0x0D";
  }
  const uint32_t least = mode == Mode::Versus || mode == Mode::Battle ? 2u : 1u;
  const uint32_t most = least == 2u ? 4u : mode == Mode::Arcade || mode == Mode::Cup ? 2u : 1u;
  if (players < least || players > most) {
    return lucent::format("this mode is for {} to {} people", least, most);
  }
  return {};
}

void RaceSetup::store(Core &core, uint32_t tracker) const {
  const uint32_t mode2 = tracker + native::kTrackerGameMode2Offset;
  if (adventure() && (core.mem_r32(tracker + native::kTrackerGameModeOffset) & native::kGameModeAdventure) == 0u) {
    core.r[psx::cpu::kA0] = native::kAdventureProgress;
    guest::callToReturn(core, native::kNewAdventureProfile, "GAMEPROG_NewProfile_InsideAdv");
  }
  uint32_t bits = adventure() ? native::kGameModeAdventure : 0u;
  uint32_t bits2 = core.mem_r32(mode2) &
                   ~(native::kGameMode2CupAnyKind | native::kGameMode2TokenRace | native::kGameMode2SpawnAtBoss);
  const uint32_t characters = native::kCharacterIds;
  switch (mode) {
  case Mode::TimeTrial:
    bits |= native::kGameModeTimeTrial;
    break;
  case Mode::Arcade:
    bits |= native::kGameModeArcade;
    break;
  case Mode::Cup:
    bits |= native::kGameModeArcade;
    bits2 |= native::kGameMode2CupAnyKind;
    break;
  case Mode::Battle: {
    // MM_Battle: a life limit of three, every weapon it offers, each player a team of his own.
    bits |= native::kGameModeBattle | native::kGameModeLifeLimit;
    const uint32_t setup = tracker + native::kTrackerBattleSetupOffset;
    core.mem_w32(setup, 3u);
    core.mem_w32(setup + native::kBattleWeaponsOffset, native::kBattleDefaultWeapons);
    uint32_t weapons = 0;
    for (uint32_t weapon = 0; weapon < 32u; ++weapon) {
      if ((native::kBattleDefaultWeapons >> weapon & 1u) != 0u) {
        core.mem_w32(setup + native::kBattleWeaponListOffset + weapons * 4u, weapon);
        ++weapons;
      }
    }
    core.mem_w32(setup + native::kBattleWeaponCountOffset, weapons);
    for (uint32_t player = 0; player < 4u; ++player) {
      core.mem_w8(setup + native::kBattleTeamsOffset + player, static_cast<uint8_t>(player));
    }
    core.mem_w32(setup + native::kBattleTeamFlagsOffset, (1u << players) - 1u);
    core.mem_w32(setup + native::kBattleTeamCountOffset, players);
    break;
  }
  case Mode::Token:
    bits2 |= native::kGameMode2TokenRace;
    break;
  case Mode::Relic:
    bits |= native::kGameModeRelicRace;
    break;
  case Mode::Crystal:
    bits |= native::kGameModeCrystalChallenge;
    break;
  case Mode::Boss: {
    const BossRace *race = bossRaceAt(level);
    bits |= native::kGameModeBossRace;
    core.mem_w32(tracker + native::kTrackerBossIdOffset, race->boss);
    core.mem_w16(characters + 2u, race->character);
    break;
  }
  case Mode::GemCup:
    bits |= native::kGameModeAdventureCup;
    break;
  case Mode::Versus:
  case Mode::Trophy:
    break;
  }
  if (mode == Mode::Cup || mode == Mode::GemCup) {
    for (uint32_t word = 0; word < native::kCupWords; ++word) {
      core.mem_w32(tracker + native::kTrackerCupOffset + word * 4u, 0u);
    }
  }
  // People after the first take the first characters nobody has.
  for (uint32_t player = 1; player < players; ++player) {
    uint16_t character = 0;
    for (uint32_t before = 0; before < player;) {
      if (core.mem_r16(characters + before * 2u) == character) {
        ++character;
        before = 0;
      } else {
        ++before;
      }
    }
    core.mem_w16(characters + player * 2u, character);
  }
  core.mem_w32(mode2, bits2);
  core.mem_w32(tracker + native::kTrackerEventTimeOffset, native::kEventTimeThreeMinutes);
  core.mem_w32(tracker + native::kTrackerCurrentLevelOffset, level);
  core.mem_w8(tracker + native::kTrackerLapCountOffset, kLaps);
  core.mem_w8(tracker + native::kTrackerNextPlayerCountOffset, static_cast<uint8_t>(players));
  // The load takes the one away after it has added the other.
  core.mem_w32(native::kLoadingRemoveModeBits, kEveryMode & ~bits);
  core.mem_w32(native::kLoadingAddModeBits, bits);
}

std::string placeAtCheckpoint(Core &core, uint32_t index) {
  const uint32_t tracker = core.mem_r32(native::kGameTrackerPointer);
  const uint32_t level = core.mem_r32(tracker + native::kTrackerLevelPointerOffset);
  const uint32_t count = core.mem_r32(level + native::kLevelCheckpointCountOffset);
  const uint32_t first = core.mem_r32(level + native::kLevelCheckpointsOffset);
  if (count == 0u) {
    return "refused: this level has no checkpoints";
  }
  const auto place = [&](uint32_t node, uint32_t axis) {
    return static_cast<int16_t>(core.mem_r16(first + node * native::kCheckpointBytes + axis * 2u));
  };
  const uint32_t people = core.mem_r8(tracker + native::kTrackerPlayerCountOffset);
  for (uint32_t player = 0; player < people; ++player) {
    // The others stand further along, so each view shows a place of its own.
    const uint32_t node = (index + player * (count / people)) % count;
    const uint32_t next = core.mem_r8(first + node * native::kCheckpointBytes + native::kCheckpointNextOffset) % count;
    const uint32_t driver = core.mem_r32(tracker + native::kTrackerDriversOffset + player * 4u);
    for (uint32_t axis = 0; axis < 3u; ++axis) {
      const uint32_t at = static_cast<uint32_t>(place(node, axis) * 256 + (axis == 1u ? 0x4000 : 0));
      core.mem_w32(driver + native::kDriverPositionOffset + axis * 4u, at);
      core.mem_w32(driver + native::kDriverPreviousPositionOffset + axis * 4u, at);
    }
    const double heading = std::atan2(place(next, 0u) - place(node, 0u), place(next, 2u) - place(node, 2u));
    const auto angle = static_cast<uint16_t>(static_cast<int>(heading * 2048.0 / std::numbers::pi) & 0xFFF);
    core.mem_w16(driver + native::kDriverHeadingOffset, angle);
    core.mem_w16(driver + native::kDriverMoveHeadingOffset, angle);
  }
  return lucent::format("ok: checkpoint {} of {}", index % count, count);
}

} // namespace ctr
