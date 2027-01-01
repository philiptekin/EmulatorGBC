#pragma once
#include <cstdint>
#include <filesystem>
#include <vector>

#include "../mapper/Mapper.h"
#include "core/mapper/RomOnlyMapper.h"

namespace core {

struct GameBoyHeader {
  uint8_t cartridge_type{};
  uint8_t rom_size{};
  uint8_t ram_size{};
  uint8_t destination_code{};
  uint8_t mask_rom_version{};
  uint8_t header_checksum{};
  uint16_t global_checksum{};
};

// Cartridge class that is responsible for handling roms.
/*
Cartridge memory structure:
Restart and interrupt vectors: 0x0000 - 0x00FF
Cartridge headers: 0x0100 - 0x014F
Game Code and Data: 0x0150 - 0x7FFF

Bank 0 range is always 0x0000 - 0x3FFF
Then the rest of the banks are swapped at 0x4000-0x7FFF
*/
class Cartridge {
 public:
  explicit Cartridge(const std::filesystem::path& romPath);
  explicit Cartridge(std::vector<uint8_t> romData);
  GameBoyHeader ParseHeader() const;
  bool LoadCartridge(std::vector<uint8_t> romData);
  bool isCartridgeLoaded() const;

  std::uint8_t ReadByte(uint16_t address) const;
  void WriteByte(uint16_t address, std::uint8_t value);

  static constexpr uint16_t kStartAddress = 0x0000;
  static constexpr uint16_t kSize = 0x8000;  // 32 KiB

  static constexpr uint16_t kExternalRAMStartAddress = 0xA000;
  static constexpr uint16_t kExternalRAMBankSize = 8 * 1024;  // 8 KiB

 private:
  std::vector<uint8_t> data_{};
  GameBoyHeader header_{};
  std::unique_ptr<mapper::Mapper> mapper_;

  std::vector<uint8_t> externalRAM_{};
  bool isLoaded_ = false;
};

}  // namespace core
