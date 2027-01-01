#pragma once
#include <filesystem>
#include <optional>
#include <vector>

namespace core {

// Purpose of the RomCatalog is to know where roms are stored. This module does
// not handle loading the actual roms.
class RomCatalog {
 public:
  explicit RomCatalog(std::filesystem::path projectRoot);

  std::optional<std::filesystem::path> SelectFile(
      const std::filesystem::path& filePath) const;

  std::optional<std::vector<std::filesystem::path>> SelectDirectory(
      const std::filesystem::path& directoryPath) const;

  const std::filesystem::path& ProjectRoot() const;

 private:
  std::filesystem::path projectRoot_;
};
}  // namespace core
