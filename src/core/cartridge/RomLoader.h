#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace core {
namespace cartridge {

//! @brief Errors that can occur while loading a ROM file.
enum class RomLoadError : uint8_t {
  FileOpenFailed,
  FileTooSmall,
  FileReadFailed,
};

//! @brief Result of loading a ROM file.
struct RomLoadResult {
  std::optional<std::vector<uint8_t>> data;
  std::optional<RomLoadError> error;
};

//! @brief Converts a ROM load error to a human-readable message.
std::string ToString(RomLoadError error);

//! @brief Loads raw ROM bytes from disk.
class RomLoader {
 public:
  //! @brief Loads all bytes from a ROM file.
  //! @param romPath Path to the ROM file.
  //! @return ROM bytes on success or an error describing the failure.
  RomLoadResult Load(const std::filesystem::path& romPath) const;
};

}  // namespace cartridge
}  // namespace core
