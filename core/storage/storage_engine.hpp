#pragma once

// Facade for milestone 1.
// Spec section 2.1 layer 4, section 3.5, and roadmap step 1.
//
// Put path (a write is acknowledged only at the end):
//   assign a WAL index -> append to the WAL -> group commit (fsync)
//   -> insert into the MemTable -> maybe freeze and flush.
//
// Get path, newest state first:
//   active MemTable -> immutable MemTables, newest first
//   -> SSTables, newest first.
// The first table that contains the key wins.
//
// Crash path:
//   Open() loads every finished SSTable, then replays the WAL into a
//   MemTable. A kill after group commit and before the MemTable insert
//   is repaired by that replay. A kill during an SSTable flush is repaired
//   because the unfinished file has no footer and the WAL still has the keys.

#include "memtable.hpp"
#include "sstable.hpp"
#include "types.hpp"
#include "wal.hpp"

#include <filesystem>
#include <memory>
#include <optional>
#include <shared_mutex>
#include <utility>
#include <vector>

namespace kv::storage {

class StorageEngine {
public:
    explicit StorageEngine(std::filesystem::path directory);

    StorageEngine(const StorageEngine&) = delete;
    StorageEngine& operator=(const StorageEngine&) = delete;

    ~StorageEngine();

    // Open `directory` (create it on the first run).
    // Load finished SSTables, open the WAL, replay it onto the active MemTable.
    // When this returns, Get() sees every Put / PutBatch that returned
    // before the process was killed.
    static std::unique_ptr<StorageEngine> Open(const std::filesystem::path& directory);

    // Durable put of one key. Same rules as PutBatch, for a single pair.
    // Do not return before that key's WAL record has been group-committed.
    void Put(const Key& key, const Value& value);

    // Durable put of many keys with ONE group commit.
    // Use this for the 100,000-key run. One fsync per key will pass the
    // test but throws away the group-commit requirement in the spec.
    //
    // 1. Under the exclusive lock, give the pairs consecutive indexes
    //    starting at next_index_. Do not advance next_index_ yet.
    // 2. Append each WalRecord (term 0, hlc 0, that index, key, value).
    // 3. GroupCommit() once.
    // 4. If GroupCommit throws, append nothing to the MemTable and leave
    //    next_index_ where it was.
    // 5. On success, advance next_index_ past the batch and MemTable::Put
    //    each pair with its index.
    // 6. If the active table's ApproximateSize() >= kMemTableFlushBytes,
    //    freeze it and flush the oldest immutable table.
    void PutBatch(const std::vector<std::pair<Key, Value>>& pairs);

    // See the file comment for the lookup order.
    // A missing key returns nullopt. Do not treat "missing from the MemTable"
    // as the final answer while older SSTables exist.
    std::optional<Value> Get(const Key& key) const;

    // Flush every immutable table and the active table, then close the WAL.
    // SIGKILL does not call this. Recovery must work without it.
    // A clean Close() is how a process exits without depending on WAL replay
    // for the last MemTable, but replay must still be correct if Close()
    // is skipped.
    void Close();

    // Merge the SSTables named by `inputs` into one sorted file at `output`.
    // k-way merge on SSTable::AllEntries().
    // The same key in several files: keep the largest sequence, drop the rest.
    // Write `output` with SSTable::Build (that function already fsyncs and
    // renames). The caller then drops the input files from sstables_ and
    // deletes them only after the new file is openable.
    //
    // The 100,000-key kill test does not require this. The spec still asks
    // for compaction so a long run does not leave one small SSTable per flush.
    void Compact(const std::vector<std::filesystem::path>& inputs,
                 const std::filesystem::path& output);

private:
    // Move the active MemTable onto the immutable list (it is now read-only)
    // and install a new empty active table.
    // Newest immutable table goes at the back of `immutable_`.
    // Flush reads from the front (the oldest), because WAL truncation is
    // only safe for a prefix of the log.
    void FreezeActiveMemTable();

    // Take the oldest immutable MemTable.
    // Build an SSTable from SortedEntries(), fsync included inside Build().
    // Install that SSTable at the back of sstables_ (newest at the back).
    // Drop the immutable table.
    // Then WAL TruncateUpTo(the max sequence in the flushed table).
    // Order is the whole point: the SSTable is durable before any WAL byte
    // that describes those keys is deleted.
    void FlushImmutableMemTable();

    std::filesystem::path directory_;
    std::unique_ptr<WriteAheadLog> wal_;
    std::unique_ptr<MemTable> active_;
    std::vector<std::unique_ptr<MemTable>> immutable_;  // front = oldest
    std::vector<std::unique_ptr<SSTable>> sstables_;    // front = oldest
    std::uint64_t next_index_{1};
    mutable std::shared_mutex mutex_;
};

}  // namespace kv::storage
