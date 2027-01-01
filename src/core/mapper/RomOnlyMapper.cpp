#include "RomOnlyMapper.h"

#include <stdexcept>

using namespace core;
using namespace mapper;

RomOnlyMapper::RomOnlyMapper(std::span<uint8_t> rom) : rom_(rom) {}

uint8_t RomOnlyMapper::Read(uint16_t address) {
  if (address >= kSize) {
    throw std::out_of_range("Cartridge address out of ROM range");
  }
  if (rom_.empty()) {
    throw std::runtime_error("ROM is empty");
  }
  if (address >= rom_.size()) {
    throw std::out_of_range("Cartridge address out of ROM range");
  }
  return rom_[address];
}

void RomOnlyMapper::Write(uint16_t address, uint8_t value) {}
