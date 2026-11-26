#pragma once

// In-memory sorted table.
// Spec section 3.5: a skip list or a B-tree, guarded by a reader-writer lock.
// std::map is an ordered tree and is enough for this step. A skip list can
// replace `entries_` later; keep these methods the same if you do that.
//
// The active table takes Puts. Once the engine freezes it (moves it aside
// and installs a fresh table), this object is read-only.

#include "types.hpp"

#include <map>
#include <optional>
#include <shared_mutex>
#include <utility>
#include <vector>

namespace kv::storage {

class MemTable {
public:
    // Insert or replace `key`.
    // If `key` is already present, keep the new value only when `sequence`
    // is greater than the stored one. An older replayed write must not
    // hide a newer one.
    // Take the exclusive lock for the update.
    void Put(const Key& key, const Value& value, std::uint64_t sequence);

    // Point lookup. Return nullopt if this table does not contain `key`.
    // Take the shared lock. Absence here does not mean the key is missing
    // from the engine: it may live in an older table or an SSTable.
    std::optional<Value> Get(const Key& key) const;

    // Bytes occupied by keys and values (the raw payload, not the tree nodes).
    // The engine compares this with kMemTableFlushBytes (32MB).
    std::size_t ApproximateSize() const;

    bool Empty() const;

    // Every entry in ascending key order, including its sequence.
    // The engine calls this on a frozen table to build an SSTable.
    // Copying under the shared lock is enough; a frozen table has no writers.
    std::vector<std::pair<Key, MemEntry>> SortedEntries() const;

private:
    mutable std::shared_mutex mutex_;
    std::map<Key, MemEntry> entries_;
    std::size_t approximate_size_{0};
};

}  // namespace kv::storage
