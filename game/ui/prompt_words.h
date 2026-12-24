#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

class Core;

namespace ctr::ui {

// The hints of the masks write four buttons in words ("PRESS THE L1 BUTTON"); they name the key or button that is set.
class PromptWords {
public:
  static constexpr std::size_t kHints = 6;

  // Before a field's guest work.
  void onFieldStart(Core &core);

private:
  struct Hint {
    std::uint32_t address = 0;
    std::string retail;
  };
  std::array<Hint, kHints> hints_;
};

} // namespace ctr::ui
