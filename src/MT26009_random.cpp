
/*
 * Author: Abhiyanshu Anand
 * Roll Number: MT26009
 * Project: CSE600 Assignment 3
 * Description: Stateless SplitMix64-based deterministic hashing.
 */

#include "MT26009_random.hpp"

namespace mt26009 {

    namespace {

        // Mixes a 64-bit integer using SplitMix64 constants.
        std::uint64_t mix64(std::uint64_t value) noexcept {

            value ^= value >> 30;

            value *= 0xBF58476D1CE4E5B9ULL;

            value ^= value >> 27;

            value *= 0x94D049BB133111EBULL;

            value ^= value >> 31;

            return value;
        }

    }

    std::uint64_t randomBits(
        std::uint64_t seed,
        std::uint64_t day,
        std::uint64_t cellId,
        std::uint64_t stream
    ) noexcept {

        // Domain separators distinguish the four input fields.
        constexpr std::uint64_t SEED_TAG =
            0x243F6A8885A308D3ULL;

        constexpr std::uint64_t DAY_TAG =
            0x13198A2E03707344ULL;

        constexpr std::uint64_t CELL_TAG =
            0xA4093822299F31D0ULL;

        constexpr std::uint64_t STREAM_TAG =
            0x082EFA98EC4E6C89ULL;

        std::uint64_t value = mix64(seed ^ SEED_TAG);

        value = mix64(value ^ mix64(day ^ DAY_TAG));

        value = mix64(value ^ mix64(cellId ^ CELL_TAG));

        value = mix64(value ^ mix64(stream ^ STREAM_TAG));

        return value;
    }

    double rand01(
        std::uint64_t seed,
        std::uint64_t day,
        std::uint64_t cellId,
        std::uint64_t stream
    ) noexcept {

        const std::uint64_t value =
            randomBits(seed, day, cellId, stream);

        // Keep the upper 53 bits for a uniform double fraction.
        constexpr double SCALE =
            1.0 / 9007199254740992.0;

        return static_cast<double>(value >> 11) * SCALE;
    }

}
