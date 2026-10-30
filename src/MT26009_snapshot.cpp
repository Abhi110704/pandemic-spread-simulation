/*
 * Author: Abhiyanshu Anand
 * Roll Number: MT26009
 * Project: CSE600 Assignment 3
 * Description: PPM snapshot rendering and bounded asynchronous writer.
 */
#include "MT26009_snapshot.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <cmath>
#include <sstream>
#include <stdexcept>
#include <thread>
#include <utility>

namespace mt26009 {
namespace {
void writePpm(const std::string& filename, const Grid& grid,
              unsigned int latencyMs) {
    if (latencyMs) std::this_thread::sleep_for(std::chrono::milliseconds(latencyMs));
    const std::size_t n = static_cast<std::size_t>(
        std::sqrt(static_cast<double>(grid.size())));
    if (n * n != grid.size() || n == 0)
        throw std::runtime_error("Snapshot grid is not a non-empty square.");

    const std::filesystem::path path(filename);
    if (!path.parent_path().empty())
        std::filesystem::create_directories(path.parent_path());

    std::ofstream out(filename, std::ios::binary | std::ios::trunc);
    if (!out) throw std::runtime_error("Cannot open snapshot: " + filename);
    out << "P6\n" << n << ' ' << n << "\n255\n";
    for (const Cell& cell : grid) {
        unsigned char rgb[3] = {255, 255, 255};
        switch (cell.state) {
            case State::S: rgb[0]=230; rgb[1]=230; rgb[2]=230; break;
            case State::I: rgb[0]=230; rgb[1]=35;  rgb[2]=35;  break;
            case State::R: rgb[0]=35;  rgb[1]=170; rgb[2]=70;  break;
            case State::V: rgb[0]=40;  rgb[1]=150; rgb[2]=220; break;
            case State::D: rgb[0]=20;  rgb[1]=20;  rgb[2]=20;  break;
        }
        out.write(reinterpret_cast<const char*>(rgb), 3);
    }
    out.flush();
    if (!out) throw std::runtime_error("Failed writing snapshot: " + filename);
}
}

SnapshotWriter::SnapshotWriter(std::string prefix, SnapshotMode mode,
                               std::size_t maxPending, unsigned int ioLatencyMs)
    : prefix_(std::move(prefix)), mode_(mode),
      maxPending_(maxPending), ioLatencyMs_(ioLatencyMs) {
    if (prefix_.empty()) throw std::invalid_argument("Snapshot prefix cannot be empty.");
    if (mode_ == SnapshotMode::Async && maxPending_ == 0)
        throw std::invalid_argument("Async snapshot max-pending must be positive.");
}

SnapshotWriter::~SnapshotWriter() {
    try { finish(); } catch (...) {}
}

std::string SnapshotWriter::filenameForDay(int day) const {
    std::ostringstream name;
    name << prefix_ << "_day" << std::setw(4) << std::setfill('0') << day << ".ppm";
    return name.str();
}

void SnapshotWriter::waitOldest() {
    if (pending_.empty()) return;
    PendingWrite item = std::move(pending_.front());
    pending_.pop_front();
    try { item.future.get(); }
    catch (const std::exception& e) {
        failures_.push_back(filenameForDay(item.day) + ": " + e.what());
    } catch (...) {
        failures_.push_back(filenameForDay(item.day) + ": unknown write failure");
    }
}

void SnapshotWriter::submit(int day, const Grid& grid) {
    if (finished_) throw std::logic_error("Cannot submit after SnapshotWriter::finish.");
    const std::string filename = filenameForDay(day);
    if (mode_ == SnapshotMode::Blocking) {
        ++submitted_;
        try { writePpm(filename, grid, ioLatencyMs_); }
        catch (const std::exception& e) { failures_.push_back(filename + ": " + e.what()); }
        return;
    }

    while (pending_.size() >= maxPending_) waitOldest();
    Grid snapshot = grid; // Own immutable copy; simulation can continue safely.
    ++submitted_;
    pending_.push_back({day, std::async(std::launch::async,
        [filename, snapshot = std::move(snapshot), latency = ioLatencyMs_]() {
            writePpm(filename, snapshot, latency);
        })});
}

void SnapshotWriter::finish() {
    if (finished_) return;
    while (!pending_.empty()) waitOldest();
    finished_ = true;
}

std::size_t SnapshotWriter::snapshotsSubmitted() const noexcept { return submitted_; }
const std::vector<std::string>& SnapshotWriter::failures() const noexcept { return failures_; }

} // namespace mt26009
