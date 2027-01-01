#pragma once

#include <cstdint>

#include "InterruptController.h"

namespace core {
namespace memory {

class TimerDMG {
 public:
  static constexpr uint16_t kDivAddress = 0xFF04;
  static constexpr uint16_t kTimaAddress = 0xFF05;
  static constexpr uint16_t kTmaAddress = 0xFF06;
  static constexpr uint16_t kTacAddress = 0xFF07;

  explicit TimerDMG(InterruptController& interruptController);

  void Advance(uint32_t cycles);

  void Write(uint16_t address, uint8_t value);

  uint8_t Read(uint16_t address) const;

 private:
  uint8_t GetDiv() const;
  void TimaIncrement();
  InterruptController& interruptController_;
  uint64_t systemCounter_{};
  uint8_t tima_{};  // Timer counter
  uint8_t tma_{};   // Timer modulo
  uint8_t tac_{};   // Timer control
  bool overflowPending_{false};
  uint32_t overflowDelayCycles_{0};
  uint8_t overflowReloadValue_{};
};
}  // namespace memory
}  // namespace core
