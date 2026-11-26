// Milestone 1 acceptance test (spec section 8, roadmap step 1).
//
// The function below is intentionally empty. Fill it in when the engine works.
// What it has to do:
//
//   1. Open a data directory (the argument).
//   2. PutBatch 100,000 distinct keys. Suggested pairs: key "key-000000"
//      .. "key-099999", value "value-<n>". PutBatch must return, which means
//      the WAL group commit finished.
//   3. Stop the process from the outside, without calling Close().
//      From a second terminal:
//        taskkill /F /IM DistributedKVStore.exe
//      That is the Windows stand-in for SIGKILL. A debugger "stop" is not
//      the same thing: the test is a kill that skips destructors.
//   4. Start the program again with the same directory. Open() replays the WAL
//      and loads any SSTable that was fully flushed.
//   5. Get all 100,000 keys. Every value must match what was written.
//      Return 0 on full recovery, non-zero if any key is missing or wrong.
//
// Split the run with an argument or a marker file if you need one process
// to write and a second process to check. Both processes use the same directory.
// The working directory under the debugger is the solution folder, so "data"
// is created next to DistributedKVStore.sln.

#include "storage_engine.hpp"

#include <filesystem>
#include <iostream>

namespace {

int RunMilestone1RecoveryCheck(const std::filesystem::path& data_dir) {
    // Write the five steps from the file comment here.
    // Until you do, this returns 0 and does not touch the disk.
    (void)data_dir;
    return 0;
}

}  // namespace

int main() {
    const int rc = RunMilestone1RecoveryCheck("data");
    if (rc != 0) {
        std::cerr << "milestone 1 recovery check failed, code " << rc << '\n';
    }
    return rc;
}
