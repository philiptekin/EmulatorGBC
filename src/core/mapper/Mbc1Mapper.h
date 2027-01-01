#pragma once
#include <cstdint>
#include <span>

#include "Mapper.h"

namespace core {
namespace mapper {

enum class Mode : uint8_t { ROMMode = 0x0, RAMMode = 0x1 };

struct Registers {
  bool ramEnable{false};            // 0x0000 - 1FFFF (Write only)
  uint8_t romBankLow{1};            // 0x2000 - 3FFFF (Write only)
  uint8_t ramOrRomBankHigh{0};      // 0x4000 - 5FFFF (Write only)
  Mode bankingMode{Mode::ROMMode};  // 6000 - 7FFFF (Write only)
};

class Mbc1Mapper : public Mapper {
 public:
  Mbc1Mapper(std::span<uint8_t> rom, std::span<uint8_t> externalRam);

  uint8_t Read(uint16_t address) override;
  void Write(uint16_t address, uint8_t value) override;

 private:
  std::span<uint8_t> rom_;
  std::span<uint8_t> externalRam_;
  Registers registers_{};
};
}  // namespace mapper
}  // namespace core
