
/*
 * Author: Abhiyanshu Anand
 * Roll Number: MT26009
 * Project: CSE600 Assignment 3
 * Description: Population initialization and grid management.
 */

#include "MT26009_model.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <random>
#include <stdexcept>
#include <utility>

namespace mt26009 {

    std::size_t cellIndex(
        std::size_t row,
        std::size_t col,
        std::size_t N
    ) {

        if (N == 0 || row >= N || col >= N) {
            throw std::out_of_range("Invalid grid coordinates");
        }

        return row * N + col;
    }

    std::size_t populationSize(int N) {

        if (N <= 0) {
            throw std::invalid_argument(
                "Grid size N must be positive"
            );
        }

        const std::size_t n = static_cast<std::size_t>(N);

        if (n > std::numeric_limits<std::size_t>::max() / n) {
            throw std::length_error(
                "Population size overflows size_t"
            );
        }

        return n * n;
    }

    Grid initializePopulation(const Parameters& params) {

        // Validate grid size.
        const std::size_t total = populationSize(params.N);

        // Validate vaccination fraction.
        if (!std::isfinite(params.vaccinatedFraction) ||
            params.vaccinatedFraction < 0.0 ||
            params.vaccinatedFraction > 1.0) {

            throw std::invalid_argument(
                "Vaccinated fraction must be between 0 and 1"
            );
        }

        // Validate initial infection count.
        if (params.initialInfected < 0) {

            throw std::invalid_argument(
                "Initial infected count cannot be negative"
            );
        }

        // Calculate vaccination count.
        const long double exactVaccinated =
            static_cast<long double>(params.vaccinatedFraction) *
            static_cast<long double>(total);

        const std::size_t vaccinatedCount =
            static_cast<std::size_t>(std::floor(exactVaccinated));

        const std::size_t infectedCount =
            static_cast<std::size_t>(params.initialInfected);

        // Ensure enough susceptible people remain.
        if (vaccinatedCount > total ||
            infectedCount > total - vaccinatedCount) {

            throw std::invalid_argument(
                "Vaccination and initial infections exceed population"
            );
        }

        // Ensure the grid can be allocated.
        Grid grid(total);

        // Generate all cell IDs.
        std::vector<std::size_t> indices(total);

        for (std::size_t i = 0; i < total; ++i) {
            indices[i] = i;
        }

        // Sequential deterministic initialization.
        std::mt19937_64 rng(params.seed);

        std::shuffle(
            indices.begin(),
            indices.end(),
            rng
        );

        // Step 1: Vaccinate selected people.
        for (std::size_t i = 0; i < vaccinatedCount; ++i) {

            grid[indices[i]].state = State::V;
        }

        // Step 2: Infect susceptible people.
        for (std::size_t i = vaccinatedCount;
             i < vaccinatedCount + infectedCount;
             ++i) {

            grid[indices[i]].state = State::I;

            grid[indices[i]].infectedDays = 0;
        }

        return grid;
    }

    Counts countPopulation(const Grid& grid) {

        Counts counts;

        for (const Cell& cell : grid) {

            switch (cell.state) {

                case State::S:
                    ++counts.S;
                    break;

                case State::I:
                    ++counts.I;
                    break;

                case State::R:
                    ++counts.R;
                    break;

                case State::V:
                    ++counts.V;
                    break;

                case State::D:
                    ++counts.D;
                    break;

                default:
                    throw std::invalid_argument(
                        "Grid contains an invalid cell state"
                    );
            }
        }

        return counts;
    }

    bool validPopulationCounts(
        const Counts& counts,
        std::size_t expectedPopulation
    ) noexcept {

        const std::uint64_t total =
            counts.S + counts.I + counts.R +
            counts.V + counts.D;

        return total == expectedPopulation;
    }

}
