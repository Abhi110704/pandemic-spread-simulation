/*
 * Author: Abhiyanshu Anand
 * Roll Number: MT26009
 * Project: CSE600 Assignment 3
 * Description: Blocking and bounded asynchronous PPM snapshot output.
 */
#ifndef MT26009_SNAPSHOT_HPP
#define MT26009_SNAPSHOT_HPP

#include "MT26009_model.hpp"
#include <cstddef>
#include <deque>
#include <future>
#include <string>
#include <vector>

namespace mt26009 {

enum class SnapshotMode { Blocking, Async };

class SnapshotWriter {
public:
    SnapshotWriter(std::string prefix, SnapshotMode mode,
                   std::size_t maxPending, unsigned int ioLatencyMs);
    ~SnapshotWriter();

    SnapshotWriter(const SnapshotWriter&) = delete;
    SnapshotWriter& operator=(const SnapshotWriter&) = delete;

    void submit(int day, const Grid& grid);
    void finish();
    std::size_t snapshotsSubmitted() const noexcept;
    const std::vector<std::string>& failures() const noexcept;

private:
    struct PendingWrite {
        int day;
        std::future<void> future;
    };

    std::string filenameForDay(int day) const;
    void waitOldest();

    std::string prefix_;
    SnapshotMode mode_;
    std::size_t maxPending_;
    unsigned int ioLatencyMs_;
    std::deque<PendingWrite> pending_;
    std::vector<std::string> failures_;
    std::size_t submitted_ = 0;
    bool finished_ = false;
};

} // namespace mt26009
#endif
