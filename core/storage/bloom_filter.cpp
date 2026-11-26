#include "bloom_filter.hpp"

namespace kv::storage {

BloomFilter::BloomFilter(std::size_t expected_keys, int bits_per_key) {
    // bit_count_ = expected_keys * bits_per_key.
    // If expected_keys is 0, leave the filter empty (MayContain returns false).
    // Allocate bits_ with enough bytes for bit_count_ bits (zero-filled).
    // hash_count_ = max(1, round(bits_per_key * 0.693147))  // ln(2).
    (void)expected_keys;
    (void)bits_per_key;
}

void BloomFilter::Add(std::string_view key) {
    // If bit_count_ is 0, return.
    // HashKey -> h1, h2.
    // For i in [0, hash_count_): set bit (h1 + i * h2) % bit_count_ to 1.
    (void)key;
}

bool BloomFilter::MayContain(std::string_view key) const {
    // If bit_count_ is 0, return false.
    // HashKey -> h1, h2.
    // For i in [0, hash_count_): if bit (h1 + i * h2) % bit_count_ is 0,
    // return false immediately.
    // If every probe bit is 1, return true.
    (void)key;
    return false;
}

std::vector<std::uint8_t> BloomFilter::Serialize() const {
    // Little-endian:
    //   bit_count_  (u64)
    //   hash_count_ (u32)
    //   bits_.size() (u64)   // byte length, so a short read is detectable
    //   bits_ bytes
    // Use the helpers in coding.hpp.
    return {};
}

BloomFilter BloomFilter::Deserialize(const std::uint8_t* data, std::size_t size) {
    // Inverse of Serialize.
    // If the buffer is shorter than the header, or shorter than the claimed
    // byte length, throw. A truncated filter must not become a filter that
    // answers "definitely absent" for keys that were added, because that
    // would hide live keys.
    (void)data;
    (void)size;
    return BloomFilter{};
}

void BloomFilter::HashKey(std::string_view key, std::uint64_t& h1, std::uint64_t& h2) {
    // Produce two non-trivial 64-bit mixes of the key bytes.
    // If h2 comes out 0, set it to 1 so the probe step (h1 + i * h2) still moves.
    // The same key must yield the same pair every call and every process run.
    (void)key;
    (void)h1;
    (void)h2;
}

}  // namespace kv::storage
