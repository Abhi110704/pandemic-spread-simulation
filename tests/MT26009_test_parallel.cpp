
/*
 * Author: Abhiyanshu Anand
 * Roll Number: MT26009
 * Project: CSE600 Assignment 3
 * Description: Tests parallel simulation correctness against sequential execution.
 */

#include "MT26009_parallel.hpp"
#include "MT26009_simulation.hpp"

#include <array>
#include <cstdlib>
#include <iostream>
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

bool gridsEqual(const Grid& first, const Grid& second) {
    if (first.size() != second.size()) {
        return false;
    }

    for (std::size_t i = 0; i < first.size(); ++i) {
        if (first[i].state != second[i].state ||
            first[i].infectedDays != second[i].infectedDays) {
            return false;
        }
    }

    return true;
}

bool countsEqual(const Counts& a, const Counts& b) {
    return a.S == b.S &&
           a.I == b.I &&
           a.R == b.R &&
           a.V == b.V &&
           a.D == b.D;
}

void testParallelConfiguration(
    int gridSize,
    int threadCount,
    int chunkCount,
    DistributionStrategy strategy
) {
    Parameters params;
    params.N = gridSize;
    params.initialInfected = 12;
    params.infectiousDays = 4;
    params.mortality = 0.08;
    params.beta = 0.12;
    params.vaccinatedFraction = 0.15;
    params.maskFactor = 0.9;
    params.lockdownFactor = 0.4;
    params.lockdownOn = 0.08;
    params.lockdownOff = 0.02;
    params.seed = 2026;

    Grid sequentialCurrent = initializePopulation(params);
    Grid parallelCurrent = initializePopulation(params);

    Grid sequentialNext(populationSize(gridSize));
    Grid parallelNext(populationSize(gridSize));

    bool equivalent = gridsEqual(
        sequentialCurrent, parallelCurrent);

    // Compare six consecutive simulation days.
    for (std::uint64_t day = 1; day <= 6; ++day) {
        const double betaEffective =
            calculateBetaEff(params, false);

        const Counts sequentialCounts = simulateDay(
            sequentialCurrent,
            sequentialNext,
            params,
            day,
            betaEffective
        );

        const Counts parallelCounts = simulateDayParallel(
            parallelCurrent,
            parallelNext,
            params,
            day,
            betaEffective,
            threadCount,
            chunkCount,
            strategy
        );

        if (!gridsEqual(sequentialNext, parallelNext) ||
            !countsEqual(sequentialCounts, parallelCounts)) {
            equivalent = false;
            break;
        }

        sequentialCurrent.swap(sequentialNext);
        parallelCurrent.swap(parallelNext);
    }

    const std::string strategyName =
        strategy == DistributionStrategy::RowStrips
            ? "RowStrips"
            : strategy == DistributionStrategy::SquareBlocks
                ? "SquareBlocks"
                : "InterleavedRows";

    check(
        equivalent,
        strategyName +
        " | N=" + std::to_string(gridSize) +
        " | T=" + std::to_string(threadCount) +
        " | C=" + std::to_string(chunkCount)
    );
}

void testAllConfigurations() {
    const std::array<int, 7> threadCounts = {
        1, 2, 3, 4, 7, 8, 16
    };

    const std::array<int, 4> chunkCounts = {
        1, 3, 7, 23
    };

    const std::array<DistributionStrategy, 3> strategies = {
        DistributionStrategy::RowStrips,
        DistributionStrategy::SquareBlocks,
        DistributionStrategy::InterleavedRows
    };

    const std::array<int, 2> gridSizes = {13, 17};

    for (int gridSize : gridSizes) {
        for (int threadCount : threadCounts) {
            for (int chunkCount : chunkCounts) {
                for (DistributionStrategy strategy : strategies) {
                    testParallelConfiguration(
                        gridSize,
                        threadCount,
                        chunkCount,
                        strategy
                    );
                }
            }
        }
    }
}

void testInvalidThreadCount() {
    Parameters params;
    params.N = 5;
    params.initialInfected = 2;

    Grid current = initializePopulation(params);
    Grid next(populationSize(params.N));

    bool exceptionThrown = false;

    try {
        (void)simulateDayParallel(
            current,
            next,
            params,
            1,
            0.08,
            0,
            2,
            DistributionStrategy::RowStrips
        );
    } catch (const std::invalid_argument&) {
        exceptionThrown = true;
    }

    check(exceptionThrown, "Zero thread count is rejected");
}

void testInvalidChunkCount() {
    Parameters params;
    params.N = 5;
    params.initialInfected = 2;

    Grid current = initializePopulation(params);
    Grid next(populationSize(params.N));

    bool exceptionThrown = false;

    try {
        (void)simulateDayParallel(
            current,
            next,
            params,
            1,
            0.08,
            2,
            0,
            DistributionStrategy::RowStrips
        );
    } catch (const std::invalid_argument&) {
        exceptionThrown = true;
    }

    check(exceptionThrown, "Zero chunk count is rejected");
}

} // namespace

int main() {
    testAllConfigurations();
    testInvalidThreadCount();
    testInvalidChunkCount();

    std::cout << "\nParallel tests: "
              << passed << " passed, "
              << failed << " failed.\n";

    return failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
