#include "storage_engine.hpp"

namespace kv::storage {

StorageEngine::StorageEngine(std::filesystem::path directory)
    : directory_(std::move(directory)) {
    // Open() wires wal_, active_, and the SSTable list.
}

StorageEngine::~StorageEngine() {
    // If Close() was not called, do not invent a flush here that can throw.
    // Dropping the objects is enough: their destructors close handles.
    // Unflushed MemTable data is still in the WAL if PutBatch group-committed it.
}

std::unique_ptr<StorageEngine> StorageEngine::Open(const std::filesystem::path& directory) {
    // 1. Create `directory` if it is missing.
    // 2. Construct the engine. active_ = a new empty MemTable.
    // 3. For each "*.sst" file in the directory:
    //      try SSTable::Open. On failure (no magic / torn flush), skip the file.
    //      Ignore "*.sst.tmp" leftovers.
    //    Sort the opened tables by MaxSequence() ascending, so the front of
    //    sstables_ is the oldest and the back is the newest. Get() relies on that.
    // 4. next_index_ = 1.
    //    For each SSTable, next_index_ = max(next_index_, MaxSequence() + 1).
    // 5. wal_ = WriteAheadLog::Open(directory / "wal.log").
    //    Replay(). For each record: active_->Put(key, value, index).
    //    next_index_ = max(next_index_, record.index + 1) after each record.
    // 6. Return the engine.
    //
    // After a kill, steps 3 and 5 together are the whole recovery.
    // Keys already flushed are in the SSTables. Keys that were group-committed
    // and not yet flushed are in the WAL and land back in the MemTable.
    (void)directory;
    return nullptr;
}

void StorageEngine::Put(const Key& key, const Value& value) {
    // One-key group commit. PutBatch is the real implementation;
    // this is that path with a single pair, so the durability rules stay
    // in one place.
    (void)key;
    (void)value;
}

void StorageEngine::PutBatch(const std::vector<std::pair<Key, Value>>& pairs) {
    // Follow the numbered steps on StorageEngine::PutBatch in the header.
    // An empty vector returns immediately.
    //
    // Read-your-writes: a Get() that starts after PutBatch returns must
    // see these keys, which is why the MemTable insert happens before return
    // and after the fsync.
    (void)pairs;
}

std::optional<Value> StorageEngine::Get(const Key& key) const {
    // Shared lock.
    // 1. active_->Get. If it hits, return that value.
    // 2. Walk immutable_ from back to front (newest first). First hit wins.
    // 3. Walk sstables_ from back to front (newest first). First hit wins.
    //    SSTable::Get already applies the key-range check and the Bloom filter.
    // 4. If nobody has the key, return nullopt.
    //
    // Checking newest first is what makes the sequence number matter across
    // files: a newer table is consulted before an older one, so an older
    // value is never returned while a newer value exists.
    (void)key;
    return std::nullopt;
}

void StorageEngine::Close() {
    // 1. Freeze the active table if it is not empty.
    // 2. Flush immutable tables until none remain (each flush truncates
    //    the WAL prefix it covered).
    // 3. Reset wal_ so its destructor closes the handle.
    // After this, the directory's SSTables alone must be enough for Open()
    // to serve every key. The WAL may be empty.
}

void StorageEngine::FreezeActiveMemTable() {
    // If active_ is empty, return.
    // Push active_ to the back of immutable_.
    // active_ = a new empty MemTable.
    // Writers that arrive afterwards go to the new table. Readers of Get
    // still see the frozen one via the immutable list.
}

void StorageEngine::FlushImmutableMemTable() {
    // If immutable_ is empty, return.
    // Take the front table (oldest).
    // Choose a new file name in directory_, for example sst-<max sequence>.sst.
    // SSTable::Build(that path, table->SortedEntries()).
    // Push the result to the back of sstables_.
    // Remember the table's maximum sequence (the largest MemEntry::sequence).
    // Destroy the immutable table (erase the front).
    // wal_->TruncateUpTo(that maximum sequence).
    //
    // Do not truncate if Build() failed or threw. The WAL is then the only
    // complete copy of those keys.
}

void StorageEngine::Compact(const std::vector<std::filesystem::path>& inputs,
                            const std::filesystem::path& output) {
    // 1. Find each input path in sstables_. A path that is not open is an error.
    // 2. Pull AllEntries() from each.
    // 3. Merge the sorted vectors. At equal keys, keep the greater sequence.
    // 4. SSTable::Build(output, merged).
    // 5. Remove the input tables from sstables_ and insert the new one in
    //    sequence order (by MaxSequence).
    // 6. Delete the input files only after step 5. A crash before that still
    //    recovers from the old files.
    (void)inputs;
    (void)output;
}

}  // namespace kv::storage
