#pragma once

// CRC32 used as the first field of every WAL record.
// Spec layout: CRC32 (4 bytes) then the rest of the record.
// The checksum covers only the bytes after the CRC field.

#include <cstddef>
#include <cstdint>

namespace kv::storage {

// IEEE CRC-32 (ISO-HDLC), the common "CRC-32" used in zip and Ethernet.
//   polynomial: 0xEDB88320 (reflected form of 0x04C11DB7)
//   initial value: 0xFFFFFFFF
//   final step: XOR the result with 0xFFFFFFFF
//
// Check your function with the standard vector:
//   CRC32 of the ASCII bytes "123456789" is 0xCBF43926.
std::uint32_t Crc32(const std::uint8_t* data, std::size_t length);

}  // namespace kv::storage
