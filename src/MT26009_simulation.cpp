
/*
 * Author: Abhiyanshu Anand
 * Roll Number: MT26009
 * Project: CSE600 Assignment 3
 * Description: Sequential pandemic simulation engine.
 */

#include "MT26009_simulation.hpp"
#include "MT26009_random.hpp"

#include <cmath>
#include <stdexcept>

namespace mt26009 {

    int countInfectedNeighbours(
        const Grid& current,
        std::size_t row,
        std::size_t col,
        std::size_t N
    ) {

        if (N == 0 || current.size() != N * N ||
            row >= N || col >= N) {
            throw std::invalid_argument(
                "Invalid grid or coordinates"
            );
        }

        int infected = 0;

        // Check all eight surrounding positions.
        for (int dr = -1; dr <= 1; ++dr) {

            for (int dc = -1; dc <= 1; ++dc) {

                // Skip the current cell.
                if (dr == 0 && dc == 0) {
                    continue;
                }

                const long long nr =
                    static_cast<long long>(row) + dr;

                const long long nc =
                    static_cast<long long>(col) + dc;

                // Ignore cells outside the grid.
                if (nr < 0 || nc < 0 ||
                    nr >= static_cast<long long>(N) ||
                    nc >= static_cast<long long>(N)) {
                    continue;
                }

                const std::size_t id =
                    static_cast<std::size_t>(nr) * N +
                    static_cast<std::size_t>(nc);

                if (current[id].state == State::I) {
                    ++infected;
                }
            }
        }

        return infected;
    }

    Counts simulateDay(
        const Grid& current,
        Grid& next,
        const Parameters& params,
        std::uint64_t day,
        double betaEff
    ) {

        const std::size_t total =
            populationSize(params.N);

        if (current.size() != total ||
            next.size() != total) {
            throw std::invalid_argument(
                "Current and next grids must match N x N"
            );
        }

        if (params.infectiousDays <= 0) {
            throw std::invalid_argument(
                "Infectious period must be positive"
            );
        }

        if (!std::isfinite(params.mortality) ||
            params.mortality < 0.0 ||
            params.mortality > 1.0) {
            throw std::invalid_argument(
                "Mortality must be between 0 and 1"
            );
        }

        if (!std::isfinite(betaEff) ||
            betaEff < 0.0 ||
            betaEff > 1.0) {
            throw std::invalid_argument(
                "Effective transmission probability must be between 0 and 1"
            );
        }

        // Precompute infection probabilities for k = 0...8.
        double infectionProbability[9];

        for (int k = 0; k <= 8; ++k) {
            infectionProbability[k] =
                1.0 - std::pow(1.0 - betaEff, k);
        }

        // Process every cell independently.
        for (std::size_t row = 0;
             row < static_cast<std::size_t>(params.N);
             ++row) {

            for (std::size_t col = 0;
                 col < static_cast<std::size_t>(params.N);
                 ++col) {

                const std::size_t id = row *
                    static_cast<std::size_t>(params.N) + col;

                const Cell& person = current[id];
                Cell& updated = next[id];

                switch (person.state) {

                    case State::S: {

                        const int k = countInfectedNeighbours(
                            current, row, col,
                            static_cast<std::size_t>(params.N)
                        );

                        const double randomValue = rand01(
                            params.seed, day, id, 0
                        );

                        if (randomValue <
                            infectionProbability[k]) {

                            updated.state = State::I;
                            updated.infectedDays = 0;
                        }
                        else {
                            updated = person;
                        }

                        break;
                    }

                    case State::I: {

                        // Guard against invalid counters.
                        if (person.infectedDays < 0 ||
                            person.infectedDays >=
                                params.infectiousDays) {
                            throw std::invalid_argument(
                                "Invalid infectedDays counter"
                            );
                        }

                        const int newCounter =
                            person.infectedDays + 1;

                        if (newCounter ==
                            params.infectiousDays) {

                            const double deathRandom = rand01(
                                params.seed, day, id, 1
                            );

                            if (deathRandom <
                                params.mortality) {

                                updated.state = State::D;
                            }
                            else {
                                updated.state = State::R;
                            }

                            updated.infectedDays = 0;
                        }
                        else {

                            updated.state = State::I;
                            updated.infectedDays = newCounter;
                        }

                        break;
                    }

                    case State::R:
                    case State::V:
                    case State::D: {

                        updated = person;
                        break;
                    }

                    default:
                        throw std::invalid_argument(
                            "Invalid cell state"
                        );
                }
            }
        }

        // Return counts of the completed next grid.
        return countPopulation(next);
    }

    double calculateBetaEff(
        const Parameters& params,
        bool lockdownActive
    ) {

        if (!std::isfinite(params.beta) ||
            params.beta < 0.0 || params.beta > 1.0 ||
            !std::isfinite(params.maskFactor) ||
            params.maskFactor < 0.0 ||
            params.maskFactor > 1.0 ||
            !std::isfinite(params.lockdownFactor) ||
            params.lockdownFactor < 0.0 ||
            params.lockdownFactor > 1.0) {

            throw std::invalid_argument(
                "Invalid transmission intervention parameters"
            );
        }

        double result = params.beta * params.maskFactor;

        if (lockdownActive) {
            result *= params.lockdownFactor;
        }

        return result;
    }

    bool updateLockdown(
        bool lockdownActive,
        const Counts& counts,
        std::size_t totalPopulation,
        const Parameters& params
    ) {

        if (totalPopulation == 0 ||
            !std::isfinite(params.lockdownOn) ||
            !std::isfinite(params.lockdownOff) ||
            params.lockdownOn < 0.0 ||
            params.lockdownOn > 1.0 ||
            params.lockdownOff < 0.0 ||
            params.lockdownOff > 1.0 ||
            params.lockdownOff >= params.lockdownOn) {

            throw std::invalid_argument(
                "Invalid lockdown configuration"
            );
        }

        const double infectedFraction =
            static_cast<double>(counts.I) /
            static_cast<double>(totalPopulation);

        if (!lockdownActive &&
            infectedFraction > params.lockdownOn) {
            return true;
        }

        if (lockdownActive &&
            infectedFraction < params.lockdownOff) {
            return false;
        }

        return lockdownActive;
    }

}
