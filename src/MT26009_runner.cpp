
/*
 * Author: Abhiyanshu Anand
 * Roll Number: MT26009
 * Project: CSE600 Assignment 3
 * Description: Runs the pandemic simulation sequentially, one day at a time.
 */

#include "MT26009_runner.hpp"
#include "MT26009_simulation.hpp"
#include "MT26009_output.hpp"
#include "MT26009_parallel.hpp"
#include "MT26009_thread_pool.hpp"
#include <stdexcept>
#include <chrono>

namespace mt26009 {

SimulationResult runSequentialSimulation(const Parameters& params,
                                          bool fixedDays,
                                          const SnapshotCallback& snapshotCallback) {
    if (params.maxDays <= 0) {
        throw std::invalid_argument("maxDays must be positive.");
    }

    const std::size_t totalPopulation = populationSize(params.N);

    Grid current = initializePopulation(params);
    Grid next(totalPopulation);

    SimulationResult result;

    Counts currentCounts = countPopulation(current);
    bool lockdownActive = false;

    // Day 0 represents the initialized population.
result.dailyResults.push_back({
    0,
    currentCounts,
    calculateBetaEff(params, lockdownActive),
    lockdownActive,
    checksumGrid(current)
});

    if (!fixedDays && currentCounts.I == 0) {
        result.finalGrid = current;
        result.finalCounts = currentCounts;
        result.daysSimulated = 0;
        result.stoppedBecauseNoInfected = true;
        return result;
    }

    const auto simulationStart = std::chrono::steady_clock::now();
    for (int day = 1; day <= params.maxDays; ++day) {
        // Lockdown status for this day was determined from the
        // previous day's infected population.
        const double betaEffective =
            calculateBetaEff(params, lockdownActive);

        currentCounts =
            simulateDay(current, next, params, day, betaEffective);

        current.swap(next);

result.dailyResults.push_back({
    day,
    currentCounts,
    betaEffective,
    lockdownActive,
    checksumGrid(current)
});
        if (snapshotCallback) snapshotCallback(day, current);

        result.daysSimulated = day;

        // Determine lockdown status for the next day.
        lockdownActive = updateLockdown(
            lockdownActive,
            currentCounts,
            totalPopulation,
            params
        );

        if (!fixedDays && currentCounts.I == 0) {
            result.stoppedBecauseNoInfected = true;
            break;
        }
    }

    result.simulationLoopSeconds = std::chrono::duration<double>(
        std::chrono::steady_clock::now() - simulationStart).count();
    result.finalGrid = current;
    result.finalCounts = countPopulation(current);

    return result;
}


// ---------------------------------------------------------
// Part B: thread-per-day runner. Each day creates fresh
// threads for row strips; the day function joins all of them
// before the grids are swapped.
// ---------------------------------------------------------
SimulationResult runThreadPerDaySimulation(
    const Parameters& params,
    int chunkCount,
    bool fixedDays,
    const SnapshotCallback& snapshotCallback
) {
    if (params.maxDays <= 0) throw std::invalid_argument("maxDays must be positive.");
    if (chunkCount <= 0) throw std::invalid_argument("chunkCount must be positive.");

    const std::size_t totalPopulation = populationSize(params.N);
    Grid current = initializePopulation(params);
    Grid next(totalPopulation);
    SimulationResult result;
    Counts currentCounts = countPopulation(current);
    bool lockdownActive = false;

    result.dailyResults.push_back({
        0, currentCounts, calculateBetaEff(params, lockdownActive),
        lockdownActive, checksumGrid(current)
    });

    if (!fixedDays && currentCounts.I == 0) {
        result.finalGrid = current;
        result.finalCounts = currentCounts;
        result.stoppedBecauseNoInfected = true;
        return result;
    }

    const auto simulationStart = std::chrono::steady_clock::now();
    for (int day = 1; day <= params.maxDays; ++day) {
        const double betaEffective = calculateBetaEff(params, lockdownActive);
        currentCounts = simulateDayThreadPerDay(
            current, next, params, static_cast<std::uint64_t>(day),
            betaEffective, chunkCount
        );
        current.swap(next);
        result.dailyResults.push_back({
            day, currentCounts, betaEffective, lockdownActive, checksumGrid(current)
        });
        if (snapshotCallback) snapshotCallback(day, current);
        result.daysSimulated = day;
        lockdownActive = updateLockdown(
            lockdownActive, currentCounts, totalPopulation, params
        );
        if (!fixedDays && currentCounts.I == 0) {
            result.stoppedBecauseNoInfected = true;
            break;
        }
    }
    result.simulationLoopSeconds = std::chrono::duration<double>(
        std::chrono::steady_clock::now() - simulationStart).count();
    result.finalGrid = current;
    result.finalCounts = countPopulation(current);
    return result;
}

// ---------------------------------------------------------
// Parallel runner with one thread pool reused for all days.
// ---------------------------------------------------------
SimulationResult runParallelSimulation(
    const Parameters& params,
    int threadCount,
    int chunkCount,
    DistributionStrategy strategy,
    bool fixedDays,
    const SnapshotCallback& snapshotCallback
) {
    if (params.maxDays <= 0) {
        throw std::invalid_argument("maxDays must be positive.");
    }

    if (threadCount <= 0 || chunkCount <= 0) {
        throw std::invalid_argument(
            "Thread count and chunk count must be positive."
        );
    }

    const std::size_t totalPopulation = populationSize(params.N);

    Grid current = initializePopulation(params);
    Grid next(totalPopulation);

    SimulationResult result;
    Counts currentCounts = countPopulation(current);
    bool lockdownActive = false;

    result.dailyResults.push_back({
        0,
        currentCounts,
        calculateBetaEff(params, lockdownActive),
        lockdownActive,
        checksumGrid(current)
    });

    if (!fixedDays && currentCounts.I == 0) {
        result.finalGrid = current;
        result.finalCounts = currentCounts;
        result.daysSimulated = 0;
        result.stoppedBecauseNoInfected = true;
        return result;
    }

    // The pool is constructed once and reused for every day.
    ThreadPool pool(static_cast<std::size_t>(threadCount));

    const auto simulationStart = std::chrono::steady_clock::now();
    for (int day = 1; day <= params.maxDays; ++day) {
        const double betaEffective =
            calculateBetaEff(params, lockdownActive);

        currentCounts = simulateDayParallel(
            current,
            next,
            params,
            static_cast<std::uint64_t>(day),
            betaEffective,
            pool,
            chunkCount,
            strategy
        );

        // Safe only after all submitted tasks have completed.
        current.swap(next);

        result.dailyResults.push_back({
            day,
            currentCounts,
            betaEffective,
            lockdownActive,
            checksumGrid(current)
        });
        if (snapshotCallback) snapshotCallback(day, current);

        result.daysSimulated = day;

        // Today's totals determine the intervention for tomorrow.
        lockdownActive = updateLockdown(
            lockdownActive,
            currentCounts,
            totalPopulation,
            params
        );

        if (!fixedDays && currentCounts.I == 0) {
            result.stoppedBecauseNoInfected = true;
            break;
        }
    }

    result.simulationLoopSeconds = std::chrono::duration<double>(
        std::chrono::steady_clock::now() - simulationStart).count();
    result.finalGrid = current;
    result.finalCounts = countPopulation(current);

    return result;
}

} // namespace mt26009
