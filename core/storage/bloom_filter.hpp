#pragma once

// Bloom filter stored in memory and inside each SSTable.
// Spec section 3.5: about 10 bits per key, about 1% false positives.
// A "no" answer means the key is definitely not in that SSTable, so Get
// must not touch the disk for it. A "yes" answer can be wrong; the block
// read then confirms.

#include "types.hpp"

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

namespace kv::storage {

class BloomFilter {
public:
    BloomFilter() = default;

    // Size the bit array for `expected_keys` at `bits_per_key` bits each
    // (default kBloomBitsPerKey == 10).
    // Number of hash functions k = max(1, round(bits_per_key * ln(2))).
    // For 10 bits per key, k is 7.
    explicit BloomFilter(std::size_t expected_keys, int bits_per_key = kBloomBitsPerKey);

    // Set the k bit positions for this key.
    void Add(std::string_view key);

    // False: every probe bit was 0, so the key was never added.
    // True:  all k bits are 1, so the key may be present.
    // An empty filter (no bits allocated) returns false.
    bool MayContain(std::string_view key) const;

    // Bytes written into the SSTable bloom section.
    // Include the parameters a reader needs to rebuild the same filter:
    //   bit count, hash count, then the bit bytes.
    // The bit layout must be stable. Deserialize is the inverse.
    std::vector<std::uint8_t> Serialize() const;

    static BloomFilter Deserialize(const std::uint8_t* data, std::size_t size);

private:
    // Two deterministic 64-bit hashes of `key`.
    // Do not use std::hash. It is not required to be stable across runs,
    // and this filter is written to disk. A fixed mix (FNV-1a, or Crc32
    // of the key with two different seeds) keeps Add and MayContain in
    // agreement after a restart.
    // Bit i is (h1 + i * h2) % bit_count_.
    static void HashKey(std::string_view key, std::uint64_t& h1, std::uint64_t& h2);

    std::vector<std::uint8_t> bits_;
    std::size_t bit_count_{0};
    int hash_count_{0};
};

}  // namespace kv::storage
