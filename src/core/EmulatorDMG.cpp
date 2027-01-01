#include "EmulatorDMG.h"

#include <filesystem>
#include <iostream>

#include "core/cartridge/Cartridge.h"

using namespace core;

// Temporary safety limit for test-ROM debugging. Remove this limit when
// execution can stop from an emulator-specific event.
static constexpr int32_t kMaxInstructionCount = 2'000'000;

EmulatorDMG::EmulatorDMG(const std::filesystem::path& romPath)
    : cartridge_(romPath), bus_(cartridge_), cpu_(bus_) {}

void EmulatorDMG::Initialize() {
  std::cout << "Initializing EmulatorDMG..." << "\n";
  if (!cpu_.Initialize()) {
    std::cerr << "Failed to initialize cpu" << "\n";
    return;
  }

  std::cout << "Running cpu instructions: " << "\n";
  int32_t instructionCount = 0;
  for (; instructionCount < kMaxInstructionCount && !bus_.IsTestComplete();
       ++instructionCount) {
    cpu_.Step();
  }

  std::cout << "\nExecuted " << instructionCount << " instructions.\n";
  if (bus_.DidTestPass()) {
    std::cout << "ROM result: Passed\n";
  } else if (bus_.DidTestFail()) {
    std::cout << "ROM result: Failed\n";
  } else {
    std::cout << "ROM result: Timeout after " << kMaxInstructionCount
              << " instructions\n";
  }
}
