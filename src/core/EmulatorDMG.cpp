#include "EmulatorDMG.h"

#include <iostream>
#include <string_view>

#include "core/cartridge/Cartridge.h"

static constexpr int32_t kMaxIteration = 10000000;
static constexpr std::string_view kRomsPath(
    "/root/projects/EmulatorGBC/rom/cpu_instrs/individual/03-op sp,hl.gb");

EmulatorDMG::EmulatorDMG() : bus_(Cartridge{kRomsPath}), cpu_(bus_) {}

void EmulatorDMG::Initialize() {
  std::cout << "Initializing EmulatorDMG..." << "\n";
  if (!cpu_.Initialize()) {
    std::cerr << "Failed to initialize cpu" << "\n";
    return;
  }

  std::cout << "Running cpu instructions: " << "\n";
  for (int i = 0; i < kMaxIteration; i++) {
    cpu_.Step();
  }
}
