#include "TimerDMG.h"

#include <array>
#include <cstdint>
#include <format>
#include <stdexcept>

/*
Example of how those are calculated:
9 is calculated from the table given in pandocs, where it specifies 00 in TAC
frequency value means increment every 256 M cycles. This means that 256 * 4 =
1024 T Cycles, which means that log2(1024) = 10. So the 10th bit when counting
from 0 is bit 9.
*/
static constexpr std::array<uint8_t, 4> kTimerCounterBits{9, 3, 5, 7};

using namespace core;
using namespace memory;

TimerDMG::TimerDMG(InterruptController& interruptController)
    : interruptController_(interruptController) {}

// Fetches if the bit in systemCounter specified by tac is set.
static bool isTacBitSet(uint64_t systemCounter, uint8_t tac) {
  if ((tac & 0x04) == 0) {
    return false;
  }

  const uint8_t bit = kTimerCounterBits[static_cast<size_t>(tac & 0x03)];
  return (systemCounter & (1ULL << bit)) != 0;
}

void TimerDMG::TimaIncrement() {
  if (tima_ == 0xFF) {
    tima_ = 0x00;
    overflowPending_ = true;
    overflowDelayCycles_ = 4;
    overflowReloadValue_ = tma_;
    return;
  }

  ++tima_;
}

void TimerDMG::Advance(uint32_t cycles) {
  for (uint32_t elapsedCycles = 0; elapsedCycles < cycles; ++elapsedCycles) {
    const uint64_t previousSystemCounter = systemCounter_;
    ++systemCounter_;

    if (overflowPending_) {
      --overflowDelayCycles_;
      if (overflowDelayCycles_ == 0) {
        tima_ = overflowReloadValue_;
        interruptController_.Request(InterruptSource::Timer);
        overflowPending_ = false;
        overflowReloadValue_ = 0;
      }
    }

    const bool isPreviousSystemCounterSet =
        isTacBitSet(previousSystemCounter, tac_);
    const bool isCurrentSystemCounterSet = isTacBitSet(systemCounter_, tac_);

    if (isPreviousSystemCounterSet && !isCurrentSystemCounterSet) {
      TimaIncrement();
    }
  }
}

void TimerDMG::Write(uint16_t address, uint8_t value) {
  switch (address) {
    case kDivAddress:
      systemCounter_ = 0;
      return;
    case kTimaAddress:
      tima_ = value;
      return;
    case kTmaAddress:
      tma_ = value;
      return;
    case kTacAddress:
      tac_ = static_cast<uint8_t>(value & 0x07);  // bottom 3 bits of value
      return;
  }
  throw(std::out_of_range(
      std::format("Address out of range for Timer with address: {}", address)));
}

uint8_t TimerDMG::Read(uint16_t address) const {
  switch (address) {
    case kDivAddress:
      return GetDiv();
    case kTimaAddress:
      return tima_;
    case kTmaAddress:
      return tma_;
    case kTacAddress:
      return static_cast<uint8_t>(
          0xF8 | (tac_ & 0x07));  // upper five bits are set to 1, which is why
                                  // we or with 0xF8
  }
  throw std::out_of_range(
      std::format("Address out of range for Timer with address: {}", address));
}

uint8_t TimerDMG::GetDiv() const {
  return static_cast<uint8_t>(systemCounter_ >> 8);
}
