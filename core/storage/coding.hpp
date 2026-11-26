#pragma once

// Little-endian integer helpers shared by the WAL and the SSTable.
// Every multi-byte integer in those files is little-endian so a log
// written on this machine can be read back after a restart.

#include <cstddef>
#include <cstdint>
#include <vector>

namespace kv::storage {

// Append 4 bytes, least significant byte first.
void AppendU32LE(std::vector<std::uint8_t>& out, std::uint32_t value);

// Append 8 bytes, least significant byte first.
void AppendU64LE(std::vector<std::uint8_t>& out, std::uint64_t value);

// Read 4 bytes at `offset`.
// On success: write `value`, add 4 to `offset`, return true.
// On failure: not enough bytes remain. Leave `offset` and `value` unchanged
// and return false. Callers treat that as a torn read, not as a zero.
bool ReadU32LE(const std::uint8_t* data,
               std::size_t size,
               std::size_t& offset,
               std::uint32_t& value);

// Same contract as ReadU32LE, for 8 bytes.
bool ReadU64LE(const std::uint8_t* data,
               std::size_t size,
               std::size_t& offset,
               std::uint64_t& value);

}  // namespace kv::storage
