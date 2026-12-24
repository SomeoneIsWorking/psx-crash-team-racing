#pragma once

class Core;

namespace ctr {

// ElimBG_SaveScreenshot_Full: retail's call, then its sepia page declared as a read-back of the displayed picture, so
// the pause screen shows that picture at scale and across both margins.
void savePauseBackdrop(Core *core);

} // namespace ctr
