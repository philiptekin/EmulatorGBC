#pragma once

#include <cstdint>

#include "Hram.h"
#include "Vram.h"
#include "Wram.h"

namespace core {
namespace memory {

class Bus {
 public:
  Bus();

  std::uint8_t Read(uint16_t address) const;
  void Write(uint16_t address, std::uint8_t value);

 private:
  void IoWrite(uint16_t address, uint8_t value);
  uint8_t IoRead(uint16_t address) const;

  Hram hram_;
  Vram vram_;
  Wram wram_;
  static constexpr uint16_t kIoRangesStartAddress = 0xFF00;
  static constexpr uint8_t kIoRangesSize = 0x80;
  std::array<std::uint8_t, kIoRangesSize> ioRanges_{};
};

}  // namespace memory
}  // namespace core
