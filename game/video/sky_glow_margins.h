#pragma once

class Core;

namespace ctr {

// CAM_SkyboxGlow, the bands of colour behind the sky model on the levels that have them (Papu's Pyramid). The guest's
// call is retail's and spans the view's 512 columns; each band then goes on along its own two lines into both margins
// as host packets, in its bucket right after the call's own. At 4:3 the call is retail's alone.
class SkyGlowMargins final {
public:
  void draw(Core &core) const;
};

} // namespace ctr
