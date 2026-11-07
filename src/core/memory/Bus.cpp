#include "Bus.h"

#include <cstdint>
#include <stdexcept>
#include <string>

using namespace core::memory;

Bus::Bus() = default;

void Bus::IoWrite(uint16_t address, uint8_t value) {
  ioRanges_[address - kIoRangesStartAddress] = value;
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
  } else {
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
  throw std::out_of_range("Address out of range: " + std::to_string(address));
}
