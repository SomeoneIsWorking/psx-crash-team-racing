#pragma once

#include "save/saved_games.h"

#include <optional>

class Core;

namespace ctr::save {

// The adventure saved by itself as psxport CardAutosave host copies, the card untouched: when a hub is reached or a
// prize is won in one, if the hub or the prizes differ from the newest copy's. The adventure saves by hand at the hub's
// screen as before.
class AdventureAutosave {
public:
  // Before the main loop resumes.
  void onFieldStart(Core &core);

private:
  // The adventure as last looked at, its hub the one it stands in.
  std::optional<Adventure> last_;
};

} // namespace ctr::save
