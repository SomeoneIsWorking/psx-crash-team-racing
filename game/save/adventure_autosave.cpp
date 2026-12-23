#include "save/adventure_autosave.h"

#include "core.h"
#include "game.h"
#include "title/native_ownership.h"
#include "video/scene_cut.h"

#include <lucent/log.h>

#include <algorithm>
#include <vector>

namespace ctr::save {
namespace {

// The name the copies carry; the save file's own on the card.
constexpr const char *kFileName = "BASCUS-94426-SLOTS";

// Prizes, name, character and hub: what a player would miss. The hints heard and the races lost do not count.
bool sameProgress(const Adventure &a, const Adventure &b) {
  constexpr uint32_t kHintWord = (native::kAdventurePrizeWords - 1u) * 4u;
  constexpr uint32_t kHintByte = kHintWord + 2u;
  constexpr uint8_t kPrizeBits = static_cast<uint8_t>((native::kAdventureFirstHintBit >> 16) - 1u);
  return std::equal(a.begin(), a.begin() + kHintByte, b.begin()) && ((a[kHintByte] ^ b[kHintByte]) & kPrizeBits) == 0 &&
         std::equal(a.begin() + native::kAdventureNameOffset,
                    a.begin() + native::kAdventureHubOffset + 2u,
                    b.begin() + native::kAdventureNameOffset);
}

} // namespace

void AdventureAutosave::onFieldStart(Core &core) {
  const SceneIdentity scene = SceneCut::read(core);
  if (scene.mainState != native::kMainStateRunning || scene.loading || scene.levelId < native::kFirstHubLevel ||
      scene.levelId > native::kLastHubLevel || core.mem_r32(native::kLoadingStageAddress) != native::kNoLoadRequest ||
      (core.mem_r32(native::kGameTracker + native::kTrackerGameModeOffset) & native::kGameModeAdventureArena) == 0u) {
    return;
  }
  Adventure adventure = adventureAt(core, native::kAdventureProgress);
  adventure[native::kAdventureHubOffset] = static_cast<uint8_t>(scene.levelId);
  adventure[native::kAdventureHubOffset + 1u] = 0;
  if (isEmpty(adventure) || (last_ && sameProgress(*last_, adventure))) {
    return;
  }
  last_ = adventure;
  const std::vector<SavedGame> kept = autosaves(core);
  if (!kept.empty() && sameProgress(kept.front().adventure, adventure)) {
    return;
  }
  const bool saved = core.game->cardAutosave.keptBytes(kFileName, autosaveFile(core, scene.levelId));
  lucent::info("ctr-save", "autosave in hub 0x{:X} {}", scene.levelId, saved ? "kept" : "not written");
}

} // namespace ctr::save
