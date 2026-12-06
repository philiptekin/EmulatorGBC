#include "Cartridge.h"

#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <ios>
#include <iostream>

static constexpr uint16_t kMinimumHeaderSize = 0x150;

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

void Cartridge::LoadCartridge(const std::filesystem::path& romPath) {
  isLoaded_ = false;
  std::ifstream file(romPath, std::ios_base::binary | std::ios_base::ate);
  if (!file) {
    std::cerr << "Failed to open: " << romPath << "\n"
              << "Exists: " << std::filesystem::exists(romPath) << "\n"
              << "Reason: " << std::strerror(errno) << "\n";
    return;
  }
  std::streamsize size = file.tellg();
  if (size < kMinimumHeaderSize) {
    return;
  }
  data_.resize(size);

  // Fetch rom contents
  file.seekg(0, std::ios::beg);
  if (!file.read(reinterpret_cast<char*>(data_.data()), size)) {
    return;
  }

  // Fetch header contents
  static constexpr uint16_t kHeaderStartAddress = 0x100;
  file.seekg(kHeaderStartAddress, std::ios::beg);
  file.read(reinterpret_cast<char*>(&header_), sizeof(GameBoyHeader));

  if (!verifyHeaderCheckSum(data_)) {
    return;
  }

  if (!verifyGlobalCheckSum(data_)) {
    std::cerr << "Global checksum failed" << "\n";
  }
  isLoaded_ = true;
}

void Cartridge::WriteByte(uint16_t address, std::uint8_t value) {
  if (address < kStartAddress || address >= kStartAddress + kSize) {
    throw std::out_of_range("Address out of HRAM range");
  }
  if (address >= 0x2000 && address < 0x3FFF) {
    uint8_t bank = value & 0x1F;
    if (bank == 0) {
      bank = 1;
    }
    romBank_ = bank;
    std::cout << "[Bank -> " << (int)romBank_ << "]";
  }
  data_[address - kStartAddress] = value;
}

uint8_t Cartridge::ReadByte(uint16_t address) const {
  if (address < 0x4000) {
    return data_[address];
  }
  if (address < 0x8000) {
    const size_t num_banks = data_.size() / 0x4000;
    const size_t effective_bank = romBank_ % num_banks;
    const size_t offset = (effective_bank * 0x4000) + (address - 0x4000);
    return data_[offset];
  }
  throw std::out_of_range("Cartridge address out of range");
}

bool Cartridge::isCartridgeLoaded() const { return isLoaded_; }

Cartridge::Cartridge(const std::filesystem::path& romPath) {
  LoadCartridge(romPath);
}
