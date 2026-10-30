
/*
 * Author: Abhiyanshu Anand
 * Roll Number: MT26009
 * Project: CSE600 Assignment 3
 * Description: Sequential simulation interface.
 */

#ifndef MT26009_SIMULATION_HPP
#define MT26009_SIMULATION_HPP

#include "MT26009_model.hpp"

#include <cstddef>
#include <cstdint>

namespace mt26009 {

    // Counts infected neighbours around a cell.
    int countInfectedNeighbours(
        const Grid& current,
        std::size_t row,
        std::size_t col,
        std::size_t N
    );

    // Updates the population for exactly one day.
    Counts simulateDay(
        const Grid& current,
        Grid& next,
        const Parameters& params,
        std::uint64_t day,
        double betaEff
    );

    // Calculates the effective transmission probability.
    double calculateBetaEff(
        const Parameters& params,
        bool lockdownActive
    );

    // Updates lockdown status using the current day's totals.
    bool updateLockdown(
        bool lockdownActive,
        const Counts& counts,
        std::size_t totalPopulation,
        const Parameters& params
    );

}

#endif // MT26009_SIMULATION_HPP
