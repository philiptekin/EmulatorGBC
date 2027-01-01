
#include "Mbc1Mapper.h"

#include <cstdint>
#include <format>
#include <iostream>
#include <stdexcept>

using namespace core;
using namespace mapper;

static void ExternalRamWrite(const Registers& registers,
                             std::span<uint8_t> externalRam, uint16_t address,
                             uint8_t value) {
  if (!registers.ramEnable) {
    return;
  }
  size_t offset = address - 0xA000;
  if (registers.bankingMode == Mode::RAMMode) {
    offset += static_cast<size_t>(registers.ramOrRomBankHigh) * 0x2000;
  }
  if (offset >= externalRam.size()) {
    return;
  }
  externalRam[offset] = value;
}
static uint8_t ExternalRamRead(const Registers& registers,
                               std::span<uint8_t> externalRam,
                               uint16_t address) {
  if (!registers.ramEnable) {
    return 0xFF;
  }

  size_t offset = address - 0xA000;
  if (registers.bankingMode == Mode::RAMMode) {
    offset += static_cast<size_t>(registers.ramOrRomBankHigh) * 0x2000;
  }
  if (offset >= externalRam.size()) {
    return 0xFF;
  }
  return externalRam[offset];
}

static void RomWrite(Registers& registers, uint16_t address, uint8_t value) {
  // RAM enable check
  if (address >= 0x0000 && address < 0x2000) {
    registers.ramEnable = (value & 0xF) == 0xA;
  }
  // ROM bank number
  if (address >= 0x2000 && address < 0x4000) {
    const uint8_t bankNumber = static_cast<uint8_t>(value & 0x1F);

    // Lower five bits determine bank number.
    registers.romBankLow = bankNumber;

    // Special case for trying to assign bank 0 to switchable bank.
    if (bankNumber == 0x0 || bankNumber == 0x20 || bankNumber == 0x40 ||
        bankNumber == 0x60) {
      registers.romBankLow = bankNumber + 1;
    }
  }

  // RAM bank number
  if (address >= 0x4000 && address < 0x6000) {
    registers.ramOrRomBankHigh = value & 0x03;
  }

  // ROM/RAM mode select
  if (address >= 0x6000 && address < 0x8000) {
    registers.bankingMode = (value & 0x01) == 0 ? Mode::ROMMode : Mode::RAMMode;
  }
}

static uint8_t RomRead(Registers registers, std::span<uint8_t> rom,
                       uint16_t address) {
  static constexpr size_t kBankSize = 0x4000;
  if (rom.empty()) {
    throw std::runtime_error("ROM is empty");
  }
  if (rom.size() % kBankSize != 0) {
    throw std::runtime_error("ROM size is not divisible by 16 KiB");
  }
  const size_t bankCount = rom.size() / kBankSize;
  if (address < 0x4000) {
    uint8_t bank = 0;

    if (registers.bankingMode == Mode::RAMMode) {
      bank = registers.ramOrRomBankHigh << 5;
    }
    return rom[((bank % bankCount) * 0x4000) + address];
  }
  uint8_t bank = static_cast<uint8_t>(registers.ramOrRomBankHigh << 5 |
                                      registers.romBankLow);
  const size_t offset = (bank % bankCount) * 0x4000 + (address - 0x4000);
  return rom[offset];
}

Mbc1Mapper::Mbc1Mapper(std::span<uint8_t> rom, std::span<uint8_t> externalRam)
    : rom_(rom), externalRam_(externalRam) {}

uint8_t Mbc1Mapper::Read(uint16_t address) {
  if (address >= 0xA000 && address < 0xC000) {
    return ExternalRamRead(registers_, externalRam_, address);
  }
  if (address < 0x8000) {
    return RomRead(registers_, rom_, address);
  }
  throw std::out_of_range(
      std::format("Mapper could not map address: {}", address));
}

void Mbc1Mapper::Write(uint16_t address, uint8_t value) {
  if (address >= 0xA000 && address < 0xC000) {
    ExternalRamWrite(registers_, externalRam_, address, value);
  } else if (address < 0x8000) {
    RomWrite(registers_, address, value);
  }
};
