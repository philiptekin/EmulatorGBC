#pragma once

#include <cstdint>

#include "Hram.h"
#include "Vram.h"
#include "Wram.h"
#include "core/cartridge/Cartridge.h"

namespace core {
namespace memory {

class Bus {
 public:
  Bus(const Cartridge& cartridge);

  bool Initialize();

  std::uint8_t Read(uint16_t address) const;
  void Write(uint16_t address, std::uint8_t value);

 private:
  void IoWrite(uint16_t address, uint8_t value);
  uint8_t IoRead(uint16_t address) const;

  void CartridgeWrite(uint16_t address, uint8_t value);
  uint8_t CartridgeRead(uint16_t address) const;

  Hram hram_;
  Vram vram_;
  Wram wram_;
  Cartridge cartridge_;
  uint8_t interruptFlag{0};
  uint8_t interruptEnable{0};
  static constexpr uint16_t kIoRangesStartAddress = 0xFF00;
  static constexpr uint8_t kIoRangesSize = 0x80;
  static constexpr uint16_t kEchoRamStartAddress = 0xE000;
  static constexpr uint16_t kEchoRamSize = 0x1E00;
  static constexpr uint16_t kWramOffsetForEchoRam =
      kEchoRamStartAddress - Wram::kStartAddress;
  // 0x2000
  std::array<std::uint8_t, kIoRangesSize> ioRanges_{};
};

}  // namespace memory
}  // namespace core
