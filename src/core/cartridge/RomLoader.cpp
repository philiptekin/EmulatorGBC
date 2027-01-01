#include "RomLoader.h"

#include <fstream>
#include <ios>

using namespace core;
using namespace core::cartridge;

std::string cartridge::ToString(RomLoadError error) {
  switch (error) {
    case RomLoadError::FileOpenFailed:
      return "failed to open ROM file";
    case RomLoadError::FileTooSmall:
      return "ROM file is too small";
    case RomLoadError::FileReadFailed:
      return "failed to read ROM file";
  }
  return "unknown ROM load error";
}

RomLoadResult RomLoader::Load(const std::filesystem::path& romPath) const {
  std::ifstream file(romPath, std::ios_base::binary | std::ios_base::ate);
  if (!file) {
    return {.data = std::nullopt, .error = RomLoadError::FileOpenFailed};
  }

  const std::streampos fileSize = file.tellg();
  if (fileSize < 0) {
    return {.data = std::nullopt, .error = RomLoadError::FileReadFailed};
  }

  constexpr std::streamoff kMinimumHeaderSize = 0x150;
  if (fileSize < kMinimumHeaderSize) {
    return {.data = std::nullopt, .error = RomLoadError::FileTooSmall};
  }

  std::vector<uint8_t> data(static_cast<size_t>(fileSize));
  file.seekg(0, std::ios_base::beg);
  if (!file.read(reinterpret_cast<char*>(data.data()),
                 static_cast<std::streamsize>(data.size()))) {
    return {.data = std::nullopt, .error = RomLoadError::FileReadFailed};
  }

  return {.data = std::move(data), .error = std::nullopt};
}
