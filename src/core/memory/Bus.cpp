#include "Bus.h"

#include <cstdint>
#include <iostream>
#include <ostream>
#include <stdexcept>
#include <string>

#include "core/cartridge/Cartridge.h"

using namespace core::memory;

Bus::Bus(const Cartridge& cartridge) : cartridge_(cartridge) {}

bool Bus::Initialize() { return cartridge_.isCartridgeLoaded(); }

void Bus::IoWrite(uint16_t address, uint8_t value) {
  ioRanges_[address - kIoRangesStartAddress] = value;
  if (address == 0xFF02 && value == 0x81) {
    const char character = static_cast<char>(Read(0xFF01));
    std::cout << character << std::flush;
  }
}

uint8_t Bus::IoRead(uint16_t address) const {
  return ioRanges_[address - kIoRangesStartAddress];
}

void Bus::Write(uint16_t address, uint8_t value) {
  if (address >= Hram::kStartAddress &&
      address < Hram::kStartAddress + Hram::kSize) {
    hram_.WriteByte(address, value);
  } else if (address >= Vram::kStartAddress &&
             address < Vram::kStartAddress + Vram::kSize) {
    vram_.WriteByte(address, value);
  } else if (address >= Wram::kStartAddress &&
             address < Wram::kStartAddress + Wram::kSize) {
    wram_.WriteByte(address, value);
  } else if (address >= kIoRangesStartAddress &&
             address < kIoRangesStartAddress + kIoRangesSize) {
    IoWrite(address, value);
  } else if (address >= Cartridge::kStartAddress &&
             address < Cartridge::kStartAddress + Cartridge::kSize) {
    cartridge_.WriteByte(address, value);
  } else if (address >= kEchoRamStartAddress &&
             address < kEchoRamStartAddress + kEchoRamSize) {
    wram_.WriteByte(address - kWramOffsetForEchoRam, value);
  } else if (address == 0xFFFF) {
    interruptEnable = value;
  }

  else {
    throw std::out_of_range("Address out of range: " + std::to_string(address));
  }
}

uint8_t Bus::Read(uint16_t address) const {
  if (address >= Hram::kStartAddress &&
      address < Hram::kStartAddress + Hram::kSize) {
    return hram_.ReadByte(address);
  }
  if (address >= Vram::kStartAddress &&
      address < Vram::kStartAddress + Vram::kSize) {
    return vram_.ReadByte(address);
  }
  if (address >= Wram::kStartAddress &&
      address < Wram::kStartAddress + Wram::kSize) {
    return wram_.ReadByte(address);
  }
  if (address >= kIoRangesStartAddress &&
      address < kIoRangesStartAddress + kIoRangesSize) {
    return IoRead(address);
  }
  if (address >= Cartridge::kStartAddress &&
      address < Cartridge::kStartAddress + Cartridge::kSize) {
    return cartridge_.ReadByte(address);
  }
  if (address >= kEchoRamStartAddress &&
      address < kEchoRamStartAddress + kEchoRamSize) {
    return wram_.ReadByte(address - kWramOffsetForEchoRam);
  }
  if (address == 0xFFFF) {
    return interruptEnable;
  }
  throw std::out_of_range("Address out of range: " + std::to_string(address));
}
