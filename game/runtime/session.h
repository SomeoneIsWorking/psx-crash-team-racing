#pragma once

#include "disc/async_disc_owner.h"
#include "frame/draw_replay.h"
#include "game_runtime.h"
#include "input/controls.h"
#include "save/adventure_autosave.h"
#include "save/save_lists.h"
#include "save/title_continue.h"
#include "ui/game_options.h"
#include "ui/prompt_icons.h"
#include "ui/prompt_words.h"
#include "video/scene_cut.h"
#include "video/view_margins.h"

class Core;

namespace ctr {

// What one Core of CTR owns outside guest RAM, created with its Game.
class Session final : public psx::game::TitleSessionState {
public:
  // A new session's first field is a cut.
  SceneCut sceneCut;
  // The CD read completion the title's CdRead owes the guest.
  DiscReadOwner discRead;
  // The 60 fps in-betweens, sampled at each RenderFrame entry.
  DrawReplay drawReplay;
  // What the world shows in a wide picture's margins, of the frame or the in-between being drawn.
  ViewMargins viewMargins;
  // Saves: the hub autosave, the save lists and the main menu's CONTINUE.
  save::AdventureAutosave autosave;
  save::SaveLists saveLists;
  save::TitleContinue titleContinue;
  input::DriveKeys driveKeys;
  // The game's own options, from the player's settings.
  ui::GameOptions options;
  // The buttons in the game's texts, as the player has set them.
  ui::PromptIcons promptIcons;
  ui::PromptWords promptWords;
};

// The session of the Game `core` belongs to; aborts when it has none.
Session &session(Core &core);

} // namespace ctr
