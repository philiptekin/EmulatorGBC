#include "RomCatalog.h"

#include <algorithm>
#include <filesystem>
#include <optional>
#include <utility>
#include <vector>

using namespace core;

RomCatalog::RomCatalog(std::filesystem::path projectRoot)
    : projectRoot_(std::move(projectRoot)) {}

std::optional<std::vector<std::filesystem::path>> RomCatalog::SelectDirectory(
    const std::filesystem::path& directoryPath) const {
  const std::filesystem::path folderPath =
      directoryPath.empty() ? projectRoot_ : directoryPath;

  if (!std::filesystem::is_directory(folderPath)) {
    return std::nullopt;
  }
  std::vector<std::filesystem::path> romPaths;
  for (const auto& entry : std::filesystem::directory_iterator(folderPath)) {
    if (entry.is_regular_file() && entry.path().extension() == ".gb") {
      romPaths.push_back(entry.path());
    }
  }
  std::sort(romPaths.begin(), romPaths.end());
  return romPaths;
}

std::optional<std::filesystem::path> RomCatalog::SelectFile(
    const std::filesystem::path& filePath) const {
  std::filesystem::path resolvedPath =
      filePath.empty() ? projectRoot_ : filePath;

  if (!std::filesystem::is_regular_file(resolvedPath)) {
    return std::nullopt;
  }
  if (resolvedPath.extension() != ".gb") {
    return std::nullopt;
  }
  return resolvedPath;
}

const std::filesystem::path& RomCatalog::ProjectRoot() const {
  return projectRoot_;
}
