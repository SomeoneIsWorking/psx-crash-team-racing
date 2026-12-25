#pragma once

#include "frame/field_override_scope.h"

#include <span>

namespace ctr {

// A kart the mask carries back from the ice keeps the ice's reflection plane while it hangs over the track, since its
// collision, which clears the plane, rests until the mask lets go: its body is cut away above it. The original's fault.
class MaskDrop final {
public:
  [[nodiscard]] static std::span<const FieldOverrideBinding> bindings();
};

} // namespace ctr
