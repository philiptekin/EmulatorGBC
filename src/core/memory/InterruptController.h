#pragma once

#include <cstdint>

namespace core {
namespace memory {

enum class InterruptSource : uint8_t {
  VBlank,
  LCD,
  Timer,
  Serial,
  Joypad,
};

class InterruptController {
 public:
  static constexpr uint16_t kInterruptFlagAddress = 0xFF0F;

  void Request(InterruptSource source);
  uint8_t Read(uint16_t address) const;

 private:
  uint8_t interruptFlags_{};
};

}  // namespace memory
}  // namespace core
