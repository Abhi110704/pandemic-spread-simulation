/*
 * Author: Abhiyanshu Anand
 * Roll Number: MT26009
 * Project: CSE600 Assignment 3
 * Description: Tests blocking and bounded asynchronous PPM snapshots.
 */
#include "MT26009_snapshot.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <stdexcept>

void testSnapshotFailureHandling() {
    using namespace mt26009;

    const std::string blocker = "MT26009_snapshot_blocker";
    const std::string prefix = blocker + "/snapshot";

    std::filesystem::remove_all(blocker);

    // Create a regular file where the writer expects a directory.
    {
        std::ofstream file(blocker);
        if (!file) {
            throw std::runtime_error("Could not create snapshot blocker file.");
        }
        file << "not a directory";
    }

    Grid grid(4);

    // Test blocking failure reporting.
    {
        SnapshotWriter writer(prefix, SnapshotMode::Blocking, 1, 0);
        writer.submit(1, grid);
        writer.finish();

        if (writer.snapshotsSubmitted() != 1)
            throw std::runtime_error("Blocking submission count is incorrect.");

        if (writer.failures().size() != 1)
            throw std::runtime_error("Blocking write failure was not reported.");
    }

    // Test asynchronous failure reporting and queue draining.
    {
        SnapshotWriter writer(prefix, SnapshotMode::Async, 2, 10);

        writer.submit(1, grid);
        writer.submit(2, grid);
        writer.submit(3, grid); // Forces the oldest future to be collected.
        writer.finish();

        if (writer.snapshotsSubmitted() != 3)
            throw std::runtime_error("Async submission count is incorrect.");

        if (writer.failures().size() != 3)
            throw std::runtime_error("Async write failures were not all reported.");
    }

    std::filesystem::remove(blocker);
    std::cout << "[PASS] Blocking and asynchronous snapshot failure handling\n";
}

int main() {
    testSnapshotFailureHandling();
    using namespace mt26009;
    const std::string dir = "MT26009_snapshot_test_output";
    std::filesystem::remove_all(dir);
    Grid grid(4);
    grid[0].state = State::I;
    grid[1].state = State::R;
    grid[2].state = State::V;
    grid[3].state = State::D;

    {
        SnapshotWriter writer(dir + "/blocking", SnapshotMode::Blocking, 1, 0);
        writer.submit(2, grid);
        writer.finish();
        assert(writer.snapshotsSubmitted() == 1);
        assert(writer.failures().empty());
    }
    {
        SnapshotWriter writer(dir + "/async", SnapshotMode::Async, 2, 5);
        writer.submit(1, grid);
        grid[0].state = State::S; // Writer must retain the submitted copy.
        writer.submit(2, grid);
        writer.submit(3, grid); // Forces waiting when Q=2.
        writer.finish();
        assert(writer.snapshotsSubmitted() == 3);
        assert(writer.failures().empty());
    }

    for (const auto& file : {
        dir + "/blocking_day0002.ppm",
        dir + "/async_day0001.ppm",
        dir + "/async_day0002.ppm",
        dir + "/async_day0003.ppm"
    }) {
        assert(std::filesystem::exists(file));
        std::ifstream in(file, std::ios::binary);
        std::string header;
        std::getline(in, header);
        assert(header == "P6");
        std::getline(in, header);
        assert(header == "2 2");
        std::getline(in, header);
        assert(header == "255");
        char pixel[3] = {};
        in.read(pixel, 3);
        assert(in.gcount() == 3);
    }

    std::filesystem::remove_all(dir);
    std::cout << "Snapshot tests passed.\n";
    return 0;
}
