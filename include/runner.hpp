
/*
 * Author: Abhiyanshu Anand
 * Project: CSE600 Assignment 3
 * Description: Declares the sequential simulation runner.
 */

#ifndef RUNNER_HPP
#define RUNNER_HPP

#include "model.hpp"
#include "parallel.hpp"
#include <cstdint>
#include <vector>
#include <functional>
#include <chrono>

namespace mt26009 {

struct DailyResult {
    int day = 0;
    Counts counts;
    double betaEffective = 0.0;
    bool lockdownActive = false;
    std::uint64_t checksum = 0;
};

using SnapshotCallback = std::function<void(int, const Grid&)>;

struct SimulationResult {
    std::vector<DailyResult> dailyResults;
    Grid finalGrid;
    Counts finalCounts;
    int daysSimulated = 0;
    bool stoppedBecauseNoInfected = false;
    // Time spent in the day-by-day simulation loop only; excludes initialization and CSV output.
    double simulationLoopSeconds = 0.0;
};

SimulationResult runSequentialSimulation(const Parameters& params,
                                          bool fixedDays = false,
                                          const SnapshotCallback& snapshotCallback = {});

// Runs multiple days, creating fresh threads for row strips on every day.
SimulationResult runThreadPerDaySimulation(
    const Parameters& params, int chunkCount, bool fixedDays = false,
    const SnapshotCallback& snapshotCallback = {}
);

// Runs multiple days with one persistent thread pool.
SimulationResult runParallelSimulation(
    const Parameters& params,
    int threadCount,
    int chunkCount,
    DistributionStrategy strategy,
    bool fixedDays = false,
    const SnapshotCallback& snapshotCallback = {}
);

} // namespace mt26009

#endif // RUNNER_HPP
