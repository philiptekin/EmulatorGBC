#pragma once

#include <span>

#include "Mapper.h"

namespace core {
namespace mapper {

// No mapping done, addresses the whole 0x0000 - 0x7FFF rom address space 32
// KiB.
class RomOnlyMapper : public Mapper {
 public:
  RomOnlyMapper(std::span<uint8_t> rom);
  uint8_t Read(uint16_t address) override;
  void Write(uint16_t address, uint8_t value) override;

 private:
  std::span<uint8_t> rom_;
};

}  // namespace mapper
}  // namespace core
