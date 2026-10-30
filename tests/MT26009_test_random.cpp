
/*
 * Author: Abhiyanshu Anand
 * Roll Number: MT26009
 * Project: CSE600 Assignment 3
 * Description: Unit tests for deterministic random generation.
 */

#include "MT26009_random.hpp"

#include <cstdint>
#include <iostream>
#include <limits>
#include <cmath>

using namespace mt26009;

int failures = 0;
int passed = 0;

void check(bool condition, const char* message) {

    if (condition) {
        ++passed;
        std::cout << "[PASS] " << message << '\n';
    }
    else {
        ++failures;
        std::cerr << "[FAIL] " << message << '\n';
    }
}

int main() {

    const std::uint64_t seed = 42;
    const std::uint64_t day = 5;
    const std::uint64_t cell = 100;
    const std::uint64_t stream = 0;

    // Test 1: Same input must produce the same result.
    const auto first = randomBits(seed, day, cell, stream);
    const auto second = randomBits(seed, day, cell, stream);

    check(first == second,
          "Same input produces identical random bits");

    // Test 2: Random values must be in [0, 1).
    const double value = rand01(seed, day, cell, stream);

    check(value >= 0.0 && value < 1.0,
          "Random value stays within [0, 1)");

    // Test 3: Different streams should be independent.
    check(
        randomBits(seed, day, cell, 0) !=
        randomBits(seed, day, cell, 1),
        "Infection and death streams produce different values"
    );

    // Test 4: Different seeds.
    check(
        randomBits(42, day, cell, stream) !=
        randomBits(43, day, cell, stream),
        "Changing seed changes the selected hash output"
    );

    // Test 5: Different days.
    check(
        randomBits(seed, 5, cell, stream) !=
        randomBits(seed, 6, cell, stream),
        "Changing day changes the selected hash output"
    );

    // Test 6: Different cell IDs.
    check(
        randomBits(seed, day, 100, stream) !=
        randomBits(seed, day, 101, stream),
        "Changing cell ID changes the selected hash output"
    );

    // Test 7: Zero-valued inputs.
    const double zeroInput = rand01(0, 0, 0, 0);

    check(
        std::isfinite(zeroInput) &&
        zeroInput >= 0.0 &&
        zeroInput < 1.0,
        "Zero inputs produce a valid random value"
    );

    // Test 8: Maximum integer inputs.
    const auto maximum =
        std::numeric_limits<std::uint64_t>::max();

    const double maxInput = rand01(
        maximum, maximum, maximum, maximum
    );

    check(
        std::isfinite(maxInput) &&
        maxInput >= 0.0 &&
        maxInput < 1.0,
        "Maximum integer inputs produce a valid value"
    );

    // Test 9: Large sample range test.
    bool validRange = true;

    for (std::uint64_t i = 0; i < 100000; ++i) {

        const double r = rand01(seed, i, i, 0);

        if (!std::isfinite(r) || r < 0.0 || r >= 1.0) {
            validRange = false;
            break;
        }
    }

    check(validRange,
          "100000 generated values remain within [0, 1)");

    // Test 10: No shared mutable generator state.
    const auto before = randomBits(seed, day, cell, stream);

    for (std::uint64_t i = 0; i < 1000; ++i) {
        (void)randomBits(seed, i, i * 2, 1);
    }

    const auto after = randomBits(seed, day, cell, stream);

    check(before == after,
          "Other random calls do not affect previous results");

    std::cout << "\n========== TEST SUMMARY ==========\n";
    std::cout << "Passed: " << passed << '\n';
    std::cout << "Failed: " << failures << '\n';

    return failures == 0 ? 0 : 1;
}
