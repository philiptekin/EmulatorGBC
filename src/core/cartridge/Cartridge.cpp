#include "Cartridge.h"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <format>
#include <iostream>
#include <memory>
#include <stdexcept>

#include "RomLoader.h"
#include "core/mapper/Mbc1Mapper.h"
#include "core/mapper/RomOnlyMapper.h"

using namespace core;
using namespace core::cartridge;

static constexpr uint16_t kMinimumHeaderSize = 0x150;
static constexpr uint16_t kCartridgeTypeAddress = 0x0147;
static constexpr uint16_t kRomSizeAddress = 0x0148;
static constexpr uint16_t kRamSizeAddress = 0x0149;
static constexpr uint16_t kDestinationCodeAddress = 0x014A;
static constexpr uint16_t kMaskRomVersionAddress = 0x014C;
static constexpr uint16_t kHeaderChecksumAddress = 0x014D;
static constexpr uint16_t kGlobalChecksumAddress = 0x014E;
static constexpr size_t kBytesPerKib = 1024;

static uint16_t ReadBigEndian16(const std::vector<uint8_t>& data,
                                uint16_t address) {
  return (static_cast<uint16_t>(data[address]) << 8) |
         static_cast<uint16_t>(data[address + 1]);
}

static GameBoyHeader ParseGameBoyHeader(const std::vector<uint8_t>& data) {
  if (data.size() < kMinimumHeaderSize) {
    throw std::runtime_error("ROM does not contain a complete Game Boy header");
  }

  return {
      .cartridge_type = data[kCartridgeTypeAddress],
      .rom_size = data[kRomSizeAddress],
      .ram_size = data[kRamSizeAddress],
      .destination_code = data[kDestinationCodeAddress],
      .mask_rom_version = data[kMaskRomVersionAddress],
      .header_checksum = data[kHeaderChecksumAddress],
      .global_checksum = ReadBigEndian16(data, kGlobalChecksumAddress),
  };
}

static size_t RomSize(uint8_t romSizeCode) {
  switch (romSizeCode) {
    case 0x00:
      return 32 * kBytesPerKib;
    case 0x01:
      return 64 * kBytesPerKib;
    case 0x02:
      return 128 * kBytesPerKib;
    case 0x03:
      return 256 * kBytesPerKib;
    case 0x04:
      return 512 * kBytesPerKib;
    case 0x05:
      return 1024 * kBytesPerKib;
    case 0x06:
      return 2048 * kBytesPerKib;
    case 0x07:
      return 4096 * kBytesPerKib;
    case 0x08:
      return 8196 * kBytesPerKib;
    case 0x52: {
      const size_t romSize = 1127 * kBytesPerKib;
      std::cerr << std::format("This size should not be used: {} , {}KiB", 0x52,
                               romSize);
      return romSize;
    }
    case 0x53: {
      const size_t romSize = 1229 * kBytesPerKib;
      std::cerr << std::format("This size should not be used: {} , {}KiB", 0x52,
                               romSize);
      return romSize;
    }
    case 0x54: {
      const size_t romSize = 1536 * kBytesPerKib;
      std::cerr << std::format("This size should not be used: {} , {}KiB", 0x52,
                               romSize);
      return romSize;
    }
  }
  std::cerr << std::format("Unknown rom size code: {}", romSizeCode);
  return 0;
}

static size_t ExternalRamSize(uint8_t ramSizeCode) {
  switch (ramSizeCode) {
    case 0x00:
      return 0;
    case 0x02:
      return 8 * kBytesPerKib;
    case 0x03:
      return 32 * kBytesPerKib;
    case 0x04:
      return 128 * kBytesPerKib;
    case 0x05:
      return 64 * kBytesPerKib;
    default:
      throw std::runtime_error(
          std::format("Unsupported cartridge RAM size code: 0x{:02X}",
                      static_cast<unsigned int>(ramSizeCode)));
  }
}

// Make sure that addresses 0x134 to 0x14C are per the header checksum value.
static bool verifyHeaderCheckSum(const std::vector<uint8_t>& data) {
  if (data.size() < kMinimumHeaderSize) {
    return false;
  }
  uint8_t checkSum = 0;
  for (uint16_t address = 0x134; address <= 0x14C; address++) {
    checkSum = checkSum - data[address] - 1;
  }
  return checkSum == data[0x14D];
}

// Make sure that addresses 0x134 to 0x14C are per the header checksum value.
static bool verifyGlobalCheckSum(const std::vector<uint8_t>& data) {
  static constexpr uint16_t kHighByteChecksumAddress = 0x014E;
  static constexpr uint16_t kLowByteChecksumAddress = 0x014F;
  uint16_t sum = 0;
  for (size_t address = 0; address < data.size(); ++address) {
    // Avoid header and global checksum entries when calculating checksum
    if (address == kHighByteChecksumAddress ||
        address == kLowByteChecksumAddress) {
      continue;
    }
    sum += data[address];
  }
  // Stored in big endian order, high byte at 0x014E and low at 0x014F
  const uint16_t expectedValue =
      (static_cast<uint16_t>(data[kHighByteChecksumAddress]) << 8) |
      static_cast<uint16_t>(data[kLowByteChecksumAddress]);
  return sum == expectedValue;
}

enum class MapperType : uint8_t {
  RomOnly = 0x00,
  Mbc1 = 0x01,
  Mbc1Ram = 0x02,
  Mbc1RamBattery = 0x03

};

static std::unique_ptr<mapper::Mapper> CreateMapper(uint8_t cartridgeType,
                                                    std::span<uint8_t> rom,
                                                    std::span<uint8_t> ram) {
  switch (static_cast<MapperType>(cartridgeType)) {
    case MapperType::RomOnly:
      return std::make_unique<mapper::RomOnlyMapper>(rom);
    case MapperType::Mbc1:
    case MapperType::Mbc1Ram:
    case MapperType::Mbc1RamBattery:
      return std::make_unique<mapper::Mbc1Mapper>(rom, ram);
  }
  throw std::runtime_error(
      std::format("Unsupported cartridge mapper type: 0x{:02X}",
                  static_cast<unsigned int>(cartridgeType)));
}

bool Cartridge::LoadCartridge(std::vector<uint8_t> romData) {
  isLoaded_ = false;
  mapper_.reset();
  data_ = std::move(romData);

  header_ = ParseGameBoyHeader(data_);
  externalRAM_.assign(ExternalRamSize(header_.ram_size), 0);

  if (!verifyHeaderCheckSum(data_)) {
    return false;
  }

  if (!verifyGlobalCheckSum(data_)) {
    std::cerr << "Global checksum failed" << "\n";
  }
  std::cout << "ROM size: " << data_.size() << '\n';

  std::cout << "Cartridge type: " << std::hex
            << static_cast<int>(header_.cartridge_type) << '\n';

  std::cout << "ROM size code: " << static_cast<int>(header_.rom_size) << '\n';

  std::cout << "RAM size code: " << static_cast<int>(header_.ram_size) << '\n';
  std::cout << std::dec;

  mapper_ = CreateMapper(header_.cartridge_type, data_, externalRAM_);

  isLoaded_ = true;
  return true;
}

void Cartridge::WriteByte(uint16_t address, std::uint8_t value) {
  mapper_->Write(address, value);
}

uint8_t Cartridge::ReadByte(uint16_t address) const {
  return mapper_->Read(address);
}

bool Cartridge::isCartridgeLoaded() const { return isLoaded_; }

GameBoyHeader Cartridge::ParseHeader() const { return header_; }

Cartridge::Cartridge(const std::filesystem::path& romPath)
    : Cartridge([&romPath]() -> std::vector<uint8_t> {
        RomLoadResult result = RomLoader{}.Load(romPath);
        if (!result.data) {
          const std::string error =
              result.error ? ToString(*result.error) : "unknown ROM load error";
          throw std::runtime_error("Failed to load ROM '" + romPath.string() +
                                   "': " + error);
        }
        return std::move(*result.data);
      }()) {}

Cartridge::Cartridge(std::vector<uint8_t> romData) {
  LoadCartridge(std::move(romData));
}
