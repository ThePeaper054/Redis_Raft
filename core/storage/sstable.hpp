#pragma once

// Sorted string table: one immutable sorted run on disk.
// Spec section 3.5: sorted file, sparse index, Bloom filter.
//
// File layout (little-endian), which this project uses for milestone 1:
//
//   Data section
//     repeated blocks. A block holds consecutive sorted records and is
//     about kSstableBlockBytes (4KB) of payload.
//     One record:
//       KeyLen   (u32)
//       ValLen   (u32)
//       Sequence (u64)   // WAL index
//       Key bytes
//       Value bytes
//
//   Sparse index
//     Count (u32)
//     then Count entries, one per data block:
//       KeyLen (u32), Key bytes of the FIRST key in that block,
//       Offset (u64) of that block in the file
//
//   Bloom filter
//     the bytes from BloomFilter::Serialize(), built with every key in the file
//
//   Footer, fixed 40 bytes at the end of the file:
//     index_offset (u64)
//     index_length (u64)
//     bloom_offset (u64)
//     bloom_length (u64)
//     magic        (u32)  kSstableMagic
//     version      (u32)  1
//
// Write the file to a temp path and rename it into place only after the
// bytes are flushed. Open() rejects a file whose footer magic is missing
// or whose trailing bytes are short: that is a flush that died mid-write.

#include "bloom_filter.hpp"
#include "types.hpp"

#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace kv::storage {

class SSTable {
public:
    explicit SSTable(std::filesystem::path path);

    SSTable(const SSTable&) = delete;
    SSTable& operator=(const SSTable&) = delete;

    ~SSTable();

    // `sorted_entries` must be in ascending key order.
    // If the same key appears twice, keep the entry with the larger sequence.
    // Write the layout above to `path`, flush it, and return an SSTable that
    // can serve Get() without reopening.
    // An empty input still produces a valid file (empty index, empty bloom,
    // footer present) so Open() can tell it apart from a torn file.
    static std::unique_ptr<SSTable> Build(
        const std::filesystem::path& path,
        const std::vector<std::pair<Key, MemEntry>>& sorted_entries);

    // Map an existing file built by Build().
    // Throw if the footer is missing, the magic is wrong, or a section
    // offset points outside the file. The caller (StorageEngine::Open)
    // skips those files: the WAL still has the keys.
    static std::unique_ptr<SSTable> Open(const std::filesystem::path& path);

    // 1. If the index is empty, return nullopt.
    // 2. If key < smallest_ or key > largest_, return nullopt.
    // 3. If bloom_.MayContain(key) is false, return nullopt and do not read
    //    a data block. This is the disk-access skip from the spec.
    // 4. Binary-search the sparse index for the last entry whose key is
    //    <= the lookup key. That entry's offset is the block to read.
    // 5. Read that block and scan its records for an equal key.
    // 6. Return the value, or nullopt if the block does not contain the key
    //    (a Bloom false positive, or a key between blocks).
    std::optional<Value> Get(const Key& key) const;

    // All records in ascending key order. Compaction reads this.
    // Loading one whole file is acceptable for the 100,000-key test.
    std::vector<std::pair<Key, MemEntry>> AllEntries() const;

    // Highest sequence stored in the file. 0 if the file has no records.
    // StorageEngine::Open uses this so a new write does not reuse an index
    // that is already sitting in an SSTable.
    std::uint64_t MaxSequence() const;

    const Key& SmallestKey() const { return smallest_; }
    const Key& LargestKey() const { return largest_; }
    const std::filesystem::path& Path() const { return path_; }

private:
    std::filesystem::path path_;
    BloomFilter bloom_;
    Key smallest_;
    Key largest_;
    std::uint64_t max_sequence_{0};

    struct IndexEntry {
        Key key;
        std::uint64_t offset{0};
        std::uint64_t block_length{0};
    };
    std::vector<IndexEntry> index_;

    // Same HANDLE convention as the WAL. nullptr means closed.
    void* file_{nullptr};
};

}  // namespace kv::storage
