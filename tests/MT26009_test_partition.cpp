
/*
 * Author: Abhiyanshu Anand
 * Roll Number: MT26009
 * Project: CSE600 Assignment 3
 * Description: Tests square-block partition coverage and validity.
 */

#include "MT26009_parallel.hpp"

#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace mt26009;

namespace {

int passed = 0;
int failed = 0;

void check(bool condition, const std::string& name) {
    if (condition) {
        ++passed;
        std::cout << "[PASS] " << name << '\n';
    } else {
        ++failed;
        std::cout << "[FAIL] " << name << '\n';
    }
}

void testPartition(int N, int requestedChunks) {
    const auto blocks = createSquareBlocks(N, requestedChunks);

    const std::size_t expected =
        std::min(
            static_cast<std::size_t>(requestedChunks),
            static_cast<std::size_t>(N) * N
        );

    bool valid = blocks.size() == expected;

    std::vector<int> coverage(
        static_cast<std::size_t>(N) * N, 0
    );

    for (const auto& block : blocks) {
        if (block.rowStart >= block.rowEnd ||
            block.colStart >= block.colEnd ||
            block.rowEnd > static_cast<std::size_t>(N) ||
            block.colEnd > static_cast<std::size_t>(N)) {
            valid = false;
            continue;
        }

        for (std::size_t row = block.rowStart;
             row < block.rowEnd; ++row) {
            for (std::size_t col = block.colStart;
                 col < block.colEnd; ++col) {

                ++coverage[row * N + col];
            }
        }
    }

    for (int count : coverage) {
        if (count != 1) {
            valid = false;
            break;
        }
    }

    check(
        valid,
        "N=" + std::to_string(N) +
        ", requested C=" + std::to_string(requestedChunks) +
        ", actual blocks=" + std::to_string(blocks.size())
    );
}

void testInvalidInputs() {
    bool zeroGridRejected = false;
    bool zeroChunksRejected = false;
    bool negativeGridRejected = false;

    try {
        (void)createSquareBlocks(0, 2);
    } catch (const std::invalid_argument&) {
        zeroGridRejected = true;
    }

    try {
        (void)createSquareBlocks(5, 0);
    } catch (const std::invalid_argument&) {
        zeroChunksRejected = true;
    }

    try {
        (void)createSquareBlocks(-5, 2);
    } catch (const std::invalid_argument&) {
        negativeGridRejected = true;
    }

    check(zeroGridRejected, "Zero grid size rejected");
    check(zeroChunksRejected, "Zero chunk count rejected");
    check(negativeGridRejected, "Negative grid size rejected");
}

} // namespace

int main() {
    for (int chunks : {1, 2, 3, 5, 7, 16, 23, 50, 289, 400}) {
        testPartition(17, chunks);
    }

    testPartition(1, 1);
    testPartition(2, 4);
    testPartition(3, 9);
    testPartition(10, 37);

    testInvalidInputs();

    std::cout << "\nPartition tests: "
              << passed << " passed, "
              << failed << " failed.\n";

    return failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
