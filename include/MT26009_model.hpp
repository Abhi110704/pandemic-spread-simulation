
/*
 * Author: Abhiyanshu Anand
 * Roll Number: MT26009
 * Project: CSE600 Assignment 3
 * Description: Core data structures and population management.
 */

#ifndef MT26009_MODEL_HPP
#define MT26009_MODEL_HPP

#include <cstdint>
#include <vector>
#include <cstddef>

// Represents the five possible states of a person.
enum class State : std::uint8_t {
    S,
    I,
    R,
    V,
    D
};

// Represents one person in the population.
struct Cell {
    State state = State::S;
    int infectedDays = 0;
};

// Simulation parameters.
struct Parameters {
    int N = 1000;
    int maxDays = 200;

    double beta = 0.08;
    int infectiousDays = 7;
    double mortality = 0.01;

    int initialInfected = 10;
    double vaccinatedFraction = 0.0;

    double maskFactor = 1.0;

    double lockdownFactor = 0.3;
    double lockdownOn = 0.02;
    double lockdownOff = 0.005;

    std::uint64_t seed = 42;

    int threads = 1;
    int chunks = 1;
};

// Stores population statistics.
struct Counts {
    std::uint64_t S = 0;
    std::uint64_t I = 0;
    std::uint64_t R = 0;
    std::uint64_t V = 0;
    std::uint64_t D = 0;
};

// One-dimensional population grid.
using Grid = std::vector<Cell>;

namespace mt26009 {

    // Converts 2D coordinates into a 1D index.
    std::size_t cellIndex(
        std::size_t row,
        std::size_t col,
        std::size_t N
    );

    // Calculates the total population size safely.
    std::size_t populationSize(int N);

    // Creates and initializes the population.
    Grid initializePopulation(const Parameters& params);

    // Counts all five population states.
    Counts countPopulation(const Grid& grid);

    // Checks whether population counts are consistent.
    bool validPopulationCounts(
        const Counts& counts,
        std::size_t expectedPopulation
    ) noexcept;

}

#endif // MT26009_MODEL_HPP
