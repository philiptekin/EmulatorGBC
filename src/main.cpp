#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string_view>

#include "core/EmulatorDMG.h"
#include "core/rom-catalog/RomCatalog.h"

int main(int argc, char* argv[]) {
  const char* runAll = std::getenv("EMULATOR_RUN_ALL");

  const std::filesystem::path projectRoot = std::filesystem::current_path();
  core::RomCatalog romCatalog(projectRoot);

  for (int i = 1; i < argc; ++i) {
    if (std::string_view(argv[i]) == "--all") {
      const auto romPaths =
          romCatalog.SelectDirectory(projectRoot / "rom/cpu_instrs/individual");
      if (!romPaths) {
        std::cerr << "Invalid test-ROM directory\n";
        return 1;
      }
      for (const auto& romPath : *romPaths) {
        core::EmulatorDMG emulator(romPath);
        emulator.Initialize();
      }
      return 0;
    }
    if (std::string_view(argv[i]) == "--rom" && i + 1 < argc) {
      const auto romPath =
          romCatalog.SelectFile(std::filesystem::path(argv[i + 1]));
      if (!romPath) {
        std::cerr << "Invalid ROM path: " << argv[i + 1] << "\n";
        return 1;
      }
      core::EmulatorDMG emulator(*romPath);
      emulator.Initialize();
      return 0;
    }
  }

  if (runAll != nullptr && std::string_view(runAll) == "1") {
    const auto romPaths =
        romCatalog.SelectDirectory(projectRoot / "rom/cpu_instrs/individual");
    if (!romPaths) {
      std::cerr << "Invalid test-ROM directory\n";
      return 1;
    }
    for (const auto& romPath : *romPaths) {
      core::EmulatorDMG emulator(romPath);
      emulator.Initialize();
    }
    return 0;
  }

  std::cerr << "Specify a ROM with --rom <path>\n";
  return 1;
}
