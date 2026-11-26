#include "wal.hpp"

#include "coding.hpp"
#include "crc32.hpp"

namespace kv::storage {

WriteAheadLog::WriteAheadLog(std::filesystem::path path) : path_(std::move(path)) {
    // Open() fills `file_`. The constructor only stores the path.
}

WriteAheadLog::~WriteAheadLog() {
    // Close `file_` if it is open (CloseHandle on Windows).
    // Do not throw from the destructor.
    // Bytes still sitting in `buffer_` were never group-committed, so a
    // close must not pretend they are durable. Discard them.
}

std::unique_ptr<WriteAheadLog> WriteAheadLog::Open(const std::filesystem::path& path) {
    // 1. Create parent directories if needed.
    // 2. Open the file for read and append. Create it if it is missing.
    //    On Windows, CreateFileW with FILE_APPEND_DATA / FILE_GENERIC_READ
    //    is a direct way to get a HANDLE you can FlushFileBuffers later.
    // 3. Store the HANDLE in file_.
    // 4. Scan the existing file enough to set last_index_ to the index of
    //    the last valid record (0 if the file is empty or only a torn tail).
    // 5. Return the object.
    // If the file cannot be opened, throw. Do not return a half-open log.
    (void)path;
    return nullptr;
}

void WriteAheadLog::Append(const WalRecord& record) {
    // Encode(record) and insert those bytes at the end of `buffer_`.
    // Do not write the file here and do not update last_index_ here.
    // last_index_ moves forward only after GroupCommit succeeds, because
    // last_index_ means "durable", not "sitting in RAM".
    (void)record;
}

void WriteAheadLog::GroupCommit() {
    // If `buffer_` is empty, return.
    // 1. Write every buffered byte to the file. A short write must be retried
    //    until all bytes are in the file, or thrown as a failure.
    // 2. FlushFileBuffers(file_) / _commit. This is the fsync. Without it,
    //    SIGKILL can drop the batch even though write() returned.
    // 3. Decode the buffer (or remember the indexes while appending) and set
    //    last_index_ to the highest index in this batch.
    // 4. Clear `buffer_`.
    // If step 1 or 2 fails, leave `buffer_` intact and throw, so the caller
    // can refuse to publish the batch in the MemTable.
}

std::vector<WalRecord> WriteAheadLog::Replay() const {
    // 1. Read the whole file into memory (milestone 1 logs are small enough).
    // 2. offset = 0. Loop DecodeOne.
    //      Ok:        push the record.
    //      TornTail:  stop. Those leftover bytes are an incomplete last write.
    //      Corrupt:   throw. A bad CRC in the middle is not a clean crash tail.
    // 3. Return the records in the order they were stored.
    // Do not apply them to the MemTable here. StorageEngine::Open does that.
    return {};
}

void WriteAheadLog::TruncateUpTo(std::uint64_t up_to_index) {
    // Precondition, enforced by the caller: every key with index <= up_to_index
    // is already inside an fsync'd SSTable.
    //
    // 1. Replay the current file (or walk it) and keep records with index
    //    > up_to_index, in order.
    // 2. Write those records to a temporary file in the same directory,
    //    fsync it, then replace the live log with that file (rename).
    // 3. Re-open the handle on the new file.
    // 4. Leave last_index_ as the max remaining index, or unchanged if the
    //    highest index was not truncated.
    //
    // Replacing via a temp file avoids a crash window where the only copy
    // of the tail has already been deleted.
    (void)up_to_index;
}

std::uint64_t WriteAheadLog::LastIndex() const {
    // Return last_index_.
    return 0;
}

std::vector<std::uint8_t> WriteAheadLog::Encode(const WalRecord& record) {
    // Build the payload with the coding helpers, in this order:
    //   Term, Index, HLC, KeyLen, ValLen, key bytes, value bytes.
    // KeyLen and ValLen are the byte lengths (uint32). Reject a key or
    // value whose length does not fit in uint32.
    // CRC = Crc32(payload).
    // Return CRC (4 bytes, little-endian) followed by the payload.
    (void)record;
    return {};
}

DecodeStatus WriteAheadLog::DecodeOne(const std::uint8_t* data,
                                       std::size_t size,
                                       std::size_t& offset,
                                       WalRecord& out) {
    // Fixed header after the CRC is 8+8+8+4+4 = 32 bytes.
    // A record needs 4 (CRC) + 32 + KeyLen + ValLen bytes.
    //
    // 1. If fewer than 4 bytes remain, return TornTail.
    // 2. Read the stored CRC. If the remaining bytes are shorter than the
    //    32-byte fixed payload header, return TornTail (and do not consume).
    //    Peek at KeyLen and ValLen. If the claimed key and value bytes are
    //    not fully present, return TornTail.
    // 3. CRC the payload bytes. If it does not equal the stored CRC, return
    //    Corrupt and do not consume (the caller stops the whole replay).
    // 4. Fill `out` (term, index, hlc, key, value), add the record size to
    //    `offset`, return Ok.
    //
    // On TornTail and Corrupt, `offset` must stay where the caller left it
    // so the failure position is obvious.
    (void)data;
    (void)size;
    (void)offset;
    (void)out;
    return DecodeStatus::TornTail;
}

}  // namespace kv::storage
