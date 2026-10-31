/*
 * Author: Abhiyanshu Anand
 * Roll Number: MT26009
 * Project: CSE600 Assignment 3
 * Description: Tests blocking and bounded asynchronous PPM snapshots.
 */

#include "MT26009_snapshot.hpp"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

void check(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

std::string readPpmHeader(std::ifstream& input) {
    std::string line;

    std::getline(input, line);
    check(line == "P6", "PPM magic number must be P6.");

    std::getline(input, line);
    check(line == "2 2", "PPM dimensions must be 2 2.");

    std::getline(input, line);
    check(line == "255", "PPM maximum value must be 255.");

    return line;
}

std::string readFirstPixel(const std::string& path) {
    check(std::filesystem::exists(path), "Snapshot file does not exist: " + path);

    std::ifstream input(path, std::ios::binary);
    check(input.is_open(), "Could not open snapshot file: " + path);

    readPpmHeader(input);

    char pixel[3] = {};
    input.read(pixel, 3);

    check(input.gcount() == 3, "Snapshot does not contain a complete RGB pixel: " + path);

    return std::string(pixel, 3);
}

void testSnapshotFailureHandling() {
    using namespace mt26009;

    const std::string blocker = "MT26009_snapshot_blocker";
    const std::string prefix = blocker + "/snapshot";

    std::filesystem::remove_all(blocker);

    // Create a regular file where the writer expects a directory.
    {
        std::ofstream file(blocker);
        check(file.is_open(), "Could not create snapshot blocker file.");
        file << "not a directory";
    }

    Grid grid(4);

    // Test blocking failure reporting.
    {
        SnapshotWriter writer(prefix, SnapshotMode::Blocking, 1, 0);
        writer.submit(1, grid);
        writer.finish();

        check(writer.snapshotsSubmitted() == 1,
              "Blocking submission count is incorrect.");
        check(writer.failures().size() == 1,
              "Blocking write failure was not reported.");
    }

    // Test asynchronous failure reporting and queue draining.
    {
        SnapshotWriter writer(prefix, SnapshotMode::Async, 2, 10);

        writer.submit(1, grid);
        writer.submit(2, grid);
        writer.submit(3, grid); // Forces the oldest future to be collected.
        writer.finish();

        check(writer.snapshotsSubmitted() == 3,
              "Async submission count is incorrect.");
        check(writer.failures().size() == 3,
              "Async write failures were not all reported.");
    }

    std::filesystem::remove(blocker);
    std::cout << "[PASS] Blocking and asynchronous snapshot failure handling\n";
}

} // namespace

int main() {
    try {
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
            SnapshotWriter writer(
                dir + "/blocking", SnapshotMode::Blocking, 1, 0);
            writer.submit(2, grid);
            writer.finish();

            check(writer.snapshotsSubmitted() == 1,
                  "Blocking snapshot submission count is incorrect.");
            check(writer.failures().empty(),
                  "Blocking snapshot unexpectedly reported a failure.");
        }

        {
            SnapshotWriter writer(
                dir + "/async", SnapshotMode::Async, 2, 5);

            writer.submit(1, grid);
            grid[0].state = State::S; // Submitted snapshot must retain I.
            writer.submit(2, grid);
            writer.submit(3, grid); // Forces waiting when Q=2.
            writer.finish();

            check(writer.snapshotsSubmitted() == 3,
                  "Async snapshot submission count is incorrect.");
            check(writer.failures().empty(),
                  "Async snapshot unexpectedly reported a failure.");
        }

        const std::string blockingPixel =
            readFirstPixel(dir + "/blocking_day0002.ppm");
        const std::string asyncDay1Pixel =
            readFirstPixel(dir + "/async_day0001.ppm");
        const std::string asyncDay2Pixel =
            readFirstPixel(dir + "/async_day0002.ppm");

        // Day 1 was submitted before grid[0] changed from I to S.
        // Day 2 was submitted after the mutation.
        check(asyncDay1Pixel == blockingPixel,
              "Async day-1 snapshot did not preserve the submitted grid copy.");
        check(asyncDay1Pixel != asyncDay2Pixel,
              "Async snapshots did not reflect the grid mutation between submissions.");

        check(
            std::filesystem::exists(dir + "/async_day0003.ppm"),
            "Async day-3 snapshot file is missing.");

        std::filesystem::remove_all(dir);
        std::cout << "[PASS] Snapshot file, PPM header, queue, and copy-safety checks\n";
        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        std::cerr << "[FAIL] Snapshot tests: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}