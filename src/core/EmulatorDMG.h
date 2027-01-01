#pragma once

#include <filesystem>

#include "cartridge/Cartridge.h"
#include "cpu/Cpu.h"
#include "memory/Bus.h"

namespace core {

class EmulatorDMG {
 public:
  explicit EmulatorDMG(const std::filesystem::path& romPath);

  void Initialize();

 private:
  core::Cartridge cartridge_;
  core::memory::Bus bus_;
  core::cpu::Cpu cpu_;
};

}  // namespace core
