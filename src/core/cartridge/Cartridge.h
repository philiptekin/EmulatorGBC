#pragma once
#include <cstdint>
#include <filesystem>
#include <vector>

struct GameBoyHeader {
  uint8_t entry_point[4];      // 0x0100 - 0x0103: Usually NOP + JP 0x0150
  uint8_t nintendo_logo[48];   // 0x0104 - 0x0133: Must match official bitmap
                               // to boot
  char title[11];              // 0x0134 - 0x013E: Uppercase ASCII game title
  char manufacturer_code[4];   // 0x013F - 0x0142: Manufacturer code (newer
                               // carts)
  uint8_t cgb_flag;            // 0x0143: 0x80 = CGB + DMG, 0xC0 = CGB only
  uint16_t new_licensee_code;  // 0x0144 - 0x0145: Two-character ASCII
                               // publisher code
  uint8_t sgb_flag;          // 0x0146: 0x03 = Super Game Boy features supported
  uint8_t cartridge_type;    // 0x0147: MBC type (e.g., 0x00 = ROM ONLY, 0x01 =
                             // MBC1)
  uint8_t rom_size;          // 0x0148: Size = 32 KB << rom_size
  uint8_t ram_size;          // 0x0149: External save RAM size code
  uint8_t destination_code;  // 0x014A: 0x00 = Japan, 0x01 = Overseas
  uint8_t old_licensee_code;  // 0x014B: 0x33 indicates use of new_licensee_code
  uint8_t mask_rom_version;   // 0x014C: Game revision number (usually 0x00)
  uint8_t header_checksum;    // 0x014D: Checksum of bytes 0x0134 - 0x014C
  uint16_t global_checksum;  // 0x014E - 0x014F: Big-endian sum of all ROM bytes
};

// Cartridge class that is responsible for handling roms.
/*
Cartridge memory structure:
Restart and interrupt vectors: 0x0000 - 0x00FF
Cartridge headers: 0x0100 - 0x014F
Game Code and Data: 0x0150 - 0x7FFF
*/
class Cartridge {
 public:
  explicit Cartridge(const std::filesystem::path& romPath);
  GameBoyHeader ParseHeader() const;
  void LoadCartridge(const std::filesystem::path& romPath);
  bool isCartridgeLoaded() const;

  std::uint8_t ReadByte(uint16_t address) const;
  void WriteByte(uint16_t address, std::uint8_t value);

  static constexpr uint16_t kStartAddress = 0x0000;
  static constexpr uint16_t kSize = 0x8000;  // 32 kib

 private:
  std::vector<uint8_t> data_{};
  GameBoyHeader header_{};
  bool isLoaded_ = false;
  uint8_t romBank_{1};
};
