#pragma once

#include <cstdint>

class Core;

namespace ctr {

// The load census readout (PSXPORT_DEBUG=ctrload): one line per displayed field in which the main-loop state, the
// level, the load stage or the loading flag's position moved.
class LoadTrace {
public:
  void observe(Core &core, uint32_t field);

private:
  uint32_t stage_ = 0xDEADu;
  uint32_t level_ = 0xDEADu;
  uint32_t mainState_ = 0xDEADu;
  uint32_t flag_ = 0xDEADu;
};

} // namespace ctr
