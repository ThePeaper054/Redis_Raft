#include "memtable.hpp"

namespace kv::storage {

void MemTable::Put(const Key& key, const Value& value, std::uint64_t sequence) {
    // Exclusive lock (std::unique_lock on mutex_).
    // If key is new:
    //   store {value, sequence}
    //   approximate_size_ += key.size() + value.size()
    // If key exists and sequence > stored sequence:
    //   subtract the old value size, store the new value and sequence,
    //   add the new value size. Key bytes are already counted.
    // If key exists and sequence <= stored sequence:
    //   do nothing. A replay of an older record must not roll the key back.
    (void)key;
    (void)value;
    (void)sequence;
}

std::optional<Value> MemTable::Get(const Key& key) const {
    // Shared lock (std::shared_lock on mutex_).
    // Find `key`. Return a copy of the value, or nullopt.
    (void)key;
    return std::nullopt;
}

std::size_t MemTable::ApproximateSize() const {
    // Shared lock. Return approximate_size_.
    return 0;
}

bool MemTable::Empty() const {
    // Shared lock. Return whether entries_ is empty.
    return true;
}

std::vector<std::pair<Key, MemEntry>> MemTable::SortedEntries() const {
    // Shared lock.
    // Walk entries_ from begin() to end(). std::map is already sorted by key.
    // Push {key, entry} for each.
    // The SSTable builder relies on this order. Do not sort again here
    // unless you replace std::map with an unordered structure.
    return {};
}

}  // namespace kv::storage
