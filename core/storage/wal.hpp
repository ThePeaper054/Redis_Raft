#pragma once

// Write-Ahead Log.
// Spec section 3.5. Every acknowledged write is appended here before
// it is applied to the MemTable, and the batch is flushed to disk
// with one fsync (group commit).
//
// On-disk layout of ONE record, little-endian integers:
//   CRC32   (4B)  checksum of every byte that follows, not of itself
//   Term    (8B)  0 in milestone 1
//   Index   (8B)  monotonic sequence, starts at 1
//   HLC     (8B)  0 in milestone 1
//   KeyLen  (4B)
//   ValLen  (4B)
//   Key     (KeyLen bytes)
//   Value   (ValLen bytes)
//
// The file is a concatenation of these records. There is no batch header.
// A "group commit" is several records written back to back, then one flush.
// Replay does not need to know where the batches were.

#include "types.hpp"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <vector>

namespace kv::storage {

enum class DecodeStatus {
    Ok,        // one full record was consumed
    TornTail,  // not enough bytes for another full record; stop, this is a crash mid-write
    Corrupt,   // a full record's bytes are present but the CRC does not match
};

class WriteAheadLog {
public:
    explicit WriteAheadLog(std::filesystem::path path);

    WriteAheadLog(const WriteAheadLog&) = delete;
    WriteAheadLog& operator=(const WriteAheadLog&) = delete;

    ~WriteAheadLog();

    // Create the file if it does not exist. Do not replay it here.
    // Recovery calls Replay() afterwards.
    static std::unique_ptr<WriteAheadLog> Open(const std::filesystem::path& path);

    // Encode `record` and append those bytes to the in-memory group-commit
    // buffer. This function does not flush and does not make the record durable.
    void Append(const WalRecord& record);

    // Write the buffered records to the file and flush them to stable storage.
    // When this returns, every record appended since the previous GroupCommit
    // must survive a process kill.
    // On Windows, writing into an ofstream is not enough: after the write,
    // call FlushFileBuffers on the file HANDLE (or _commit on the CRT fd).
    // If the flush fails, throw. The caller must not publish those records
    // into the MemTable.
    void GroupCommit();

    // Read the file from the start and return every record whose CRC matches,
    // in log order.
    // Stop at the first torn tail (a crash cut the last record short) and
    // drop that partial record. Do not treat the torn tail as corruption.
    // A CRC mismatch on a complete record is corruption: stop and throw,
    // so a hole in the middle of the log is not silently skipped.
    // This is the path that restores acknowledged writes after SIGKILL.
    std::vector<WalRecord> Replay() const;

    // Remove every record with index <= up_to_index.
    // The caller may do this only after those keys are durable inside an
    // SSTable. If the WAL prefix is deleted first, a crash loses those keys.
    // The milestone 1 recovery test still passes if you never truncate;
    // truncation only keeps the log from growing without bound.
    // After a truncate, Replay() must still return every record that was
    // not covered by that SSTable.
    void TruncateUpTo(std::uint64_t up_to_index);

    // Highest index passed to Append and successfully group-committed.
    // 0 if the log has no durable records.
    std::uint64_t LastIndex() const;

    // Serialize one record, including the leading CRC32 of the payload.
    static std::vector<std::uint8_t> Encode(const WalRecord& record);

    // Parse one record from data[offset .. size).
    //   Ok:        fill `out`, advance `offset` past this record.
    //   TornTail:  not enough bytes. Leave `offset` unchanged.
    //   Corrupt:   the length fields describe a record that fits in `size`,
    //              but CRC32 of the payload does not equal the stored CRC.
    static DecodeStatus DecodeOne(const std::uint8_t* data,
                                  std::size_t size,
                                  std::size_t& offset,
                                  WalRecord& out);

private:
    std::filesystem::path path_;
    std::vector<std::uint8_t> buffer_;
    std::uint64_t last_index_{0};

    // File handle. Keep a Win32 HANDLE here as void* so this header does
    // not include windows.h. nullptr means the log is not open.
    // Open() stores the handle; the destructor closes it.
    void* file_{nullptr};
};

}  // namespace kv::storage
