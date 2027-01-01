#pragma once

#include <cstdint>

namespace core {
namespace mapper {

// The purpose of the mapper is to extend the 16 bit addressable space. Roms are
// addressable as 32 KiB from 0x0000 - 0x7FFF and with a mapper we can swap the
// higher 16 KiB addresses with memory banks. So 0x4000 - 0x7FFF are swapped
// between different banks 1 to N. 0x0000 - 0x3FFF is always bank 0 and cannot
// be replaced.
class Mapper {
 public:
  Mapper() = default;
  virtual ~Mapper() = default;

  Mapper(const Mapper&) = delete;
  Mapper& operator=(const Mapper&) = delete;
  Mapper(Mapper&&) = delete;
  Mapper& operator=(Mapper&&) = delete;
  virtual uint8_t Read(uint16_t address) = 0;
  virtual void Write(uint16_t address, uint8_t value) = 0;

  static constexpr uint16_t kStartAddress = 0x0000;
  static constexpr uint16_t kSize = 0x8000;  // 32 kib
};

}  // namespace mapper
}  // namespace core
