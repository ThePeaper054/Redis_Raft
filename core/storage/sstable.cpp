#include "sstable.hpp"

#include "coding.hpp"

namespace kv::storage {

SSTable::SSTable(std::filesystem::path path) : path_(std::move(path)) {
    // Build() and Open() fill the index, the bloom filter, and the handle.
}

SSTable::~SSTable() {
    // Close `file_` if it is open. Do not delete the file: the SSTable
    // is durable state. Do not throw.
}

std::unique_ptr<SSTable> SSTable::Build(
    const std::filesystem::path& path,
    const std::vector<std::pair<Key, MemEntry>>& sorted_entries) {
    // 1. Walk sorted_entries. They are already sorted. Collapse duplicate
    //    keys to the larger sequence.
    // 2. Write to path + ".tmp", not straight to `path`, so a crash cannot
    //    leave a half-written file under the real name.
    // 3. Pack records into blocks of about kSstableBlockBytes.
    //    Remember, for each block, the first key, the file offset, and the
    //    block length.
    // 4. Add every stored key to a BloomFilter sized for the key count
    //    (kBloomBitsPerKey).
    // 5. After the data section, write the sparse index, then
    //    bloom.Serialize(), then the 40-byte footer. The footer offsets
    //    point at the index and the bloom bytes.
    // 6. Flush the temp file (FlushFileBuffers / _commit).
    // 7. Rename the temp file onto `path`. On Windows, delete an existing
    //    destination first if ReplaceFile is not used; a crash before the
    //    rename leaves the previous SSTable (if any) and a .tmp you can ignore.
    // 8. Open the finished file and return it.
    //
    // Track the smallest key, the largest key, and the max sequence while
    // writing. Store them on the returned object so Get() and MaxSequence()
    // do not scan the file.
    (void)path;
    (void)sorted_entries;
    return nullptr;
}

std::unique_ptr<SSTable> SSTable::Open(const std::filesystem::path& path) {
    // 1. Read the whole file (or at least the last 40 bytes, then the sections).
    // 2. Parse the footer. If the file is shorter than 40 bytes, or magic
    //    is not kSstableMagic, or version is not 1, throw.
    // 3. Load the sparse index into index_. Fill block_length from the gap
    //    between this block's offset and the next block's offset. The last
    //    block ends where the index section begins (index_offset).
    // 4. BloomFilter::Deserialize the bloom section onto bloom_.
    // 5. smallest_ = first index key, largest_ = last key of the last block
    //    (scan that block, or store the largest key in the footer if you
    //    would rather not scan — the scan is fine).
    // 6. max_sequence_ = the maximum Sequence field in the file.
    // 7. Keep the file open for later Get() reads of a single block.
    (void)path;
    return nullptr;
}

std::optional<Value> SSTable::Get(const Key& key) const {
    // Follow the steps on SSTable::Get in the header.
    // A Bloom "yes" that is a false positive falls out of the block scan
    // as nullopt. That is expected at about a 1% rate and is not an error.
    (void)key;
    return std::nullopt;
}

std::vector<std::pair<Key, MemEntry>> SSTable::AllEntries() const {
    // Walk index_ in order. For each block, read it and append its records.
    // The result is sorted because the file is sorted.
    // Include sequence, not just the value: compaction breaks ties with it.
    return {};
}

std::uint64_t SSTable::MaxSequence() const {
    // Return max_sequence_.
    return 0;
}

}  // namespace kv::storage
