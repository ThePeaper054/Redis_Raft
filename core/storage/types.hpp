#pragma once

// Milestone 1 — Single-Node Storage Engine.
// Spec sections 3.5 (tiered storage) and 8 (roadmap step 1).
//
// This step is one process and one disk directory. There is no Raft,
// no network, and no HLC clock yet. Term and HLC are still stored in
// every WAL record so the bytes on disk stay valid in later steps.
// Until those steps exist, write term = 0 and hlc = 0.

#include <cstdint>
#include <string>

namespace kv::storage {

using Key = std::string;
using Value = std::string;

// One durable write. The WAL file stores these, in order, with a CRC.
// `index` is the sequence number of the write. A later write to the
// same key has a larger index and must hide the older value.
struct WalRecord {
    uint64_t term{0};
    uint64_t index{0};
    uint64_t hlc{0};
    Key key;
    Value value;
};

// One version of a key kept in memory or inside an SSTable.
// `sequence` is the WAL index of the write that produced `value`.
struct MemEntry {
    Value value;
    uint64_t sequence{0};
};

// Spec: freeze the MemTable once it reaches about 32MB, then flush
// that frozen table to an SSTable in the background.
inline constexpr std::size_t kMemTableFlushBytes = 32ull * 1024ull * 1024ull;

// Spec: about 10 bits per key, which targets about a 1% false positive rate.
inline constexpr int kBloomBitsPerKey = 10;

// The spec requires a sparse index but does not fix the block size.
// 4KB is a reasonable block: the index stores the first key of each block.
inline constexpr std::size_t kSstableBlockBytes = 4096;

// Last bytes of a finished SSTable. Open() must reject a file that
// does not end with this magic: that file was a crash mid-flush.
inline constexpr std::uint32_t kSstableMagic = 0x31545353u;  // 'SST1' on disk, little-endian

}  // namespace kv::storage
