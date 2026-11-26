#include "coding.hpp"

namespace kv::storage {

void AppendU32LE(std::vector<std::uint8_t>& out, std::uint32_t value) {
    // Push value's 4 bytes into `out`, low byte first.
    // Example: 0x00000001 becomes the bytes 01 00 00 00.
    (void)out;
    (void)value;
}

void AppendU64LE(std::vector<std::uint8_t>& out, std::uint64_t value) {
    // Push value's 8 bytes into `out`, low byte first.
    (void)out;
    (void)value;
}

bool ReadU32LE(const std::uint8_t* data,
               std::size_t size,
               std::size_t& offset,
               std::uint32_t& value) {
    // If size - offset < 4, return false and do not move `offset`.
    // Otherwise assemble the next 4 bytes into `value` (low byte first),
    // add 4 to `offset`, and return true.
    (void)data;
    (void)size;
    (void)offset;
    (void)value;
    return false;
}

bool ReadU64LE(const std::uint8_t* data,
               std::size_t size,
               std::size_t& offset,
               std::uint64_t& value) {
    // Same as ReadU32LE, but 8 bytes.
    (void)data;
    (void)size;
    (void)offset;
    (void)value;
    return false;
}

}  // namespace kv::storage
