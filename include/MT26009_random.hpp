
/*
 * Author: Abhiyanshu Anand
 * Roll Number: MT26009
 * Project: CSE600 Assignment 3
 * Description: Deterministic random number generation.
 */

#ifndef MT26009_RANDOM_HPP
#define MT26009_RANDOM_HPP

#include <cstdint>

namespace mt26009 {

    // Generates a deterministic 64-bit pseudorandom value.
    std::uint64_t randomBits(
        std::uint64_t seed,
        std::uint64_t day,
        std::uint64_t cellId,
        std::uint64_t stream
    ) noexcept;

    // Converts the generated value into [0.0, 1.0).
    double rand01(
        std::uint64_t seed,
        std::uint64_t day,
        std::uint64_t cellId,
        std::uint64_t stream
    ) noexcept;

}

#endif // MT26009_RANDOM_HPP
