#include "InterruptController.h"

#include <format>
#include <stdexcept>

using namespace core::memory;

void InterruptController::Request(InterruptSource source) {
  switch (source) {
    case InterruptSource::VBlank:
      interruptFlags_ |= 0x01;
      return;
    case InterruptSource::LCD:
      interruptFlags_ |= 0x02;
      return;
    case InterruptSource::Timer:
      interruptFlags_ |= 0x04;
      return;
    case InterruptSource::Serial:
      interruptFlags_ |= 0x08;
      return;
    case InterruptSource::Joypad:
      interruptFlags_ |= 0x10;
      return;
  }

  throw std::invalid_argument("Unknown interrupt source");
}

uint8_t InterruptController::Read(uint16_t address) const {
  if (address == kInterruptFlagAddress) {
    return interruptFlags_;
  }
  throw std::out_of_range(std::format(
      "Address out of range for interrupt controller: {}", address));
}
