#include "crc32.hpp"

namespace kv::storage {

std::uint32_t Crc32(const std::uint8_t* data, std::size_t length) {
    // Compute the IEEE CRC-32 of data[0 .. length).
    // A table-driven implementation is the usual one:
    //   1. Build a 256-entry table from polynomial 0xEDB88320 (once).
    //   2. Start from crc = 0xFFFFFFFF.
    //   3. For each input byte: crc = table[(crc ^ byte) & 0xFF] ^ (crc >> 8).
    //   4. Return crc XOR 0xFFFFFFFF.
    //
    // The WAL calls this on the bytes that follow the CRC field
    // (Term through the last value byte). It does not include the CRC field itself.
    // Confirm the result against CRC32("123456789") == 0xCBF43926 before using it.
    (void)data;
    (void)length;
    return 0;
}

}  // namespace kv::storage
