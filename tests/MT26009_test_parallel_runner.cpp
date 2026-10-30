/*
 * Author: Abhiyanshu Anand
 * Roll Number: MT26009
 * Project: CSE600 Assignment 3
 * Description: Verifies multi-day parallel runner equivalence.
 */

#include "MT26009_runner.hpp"

#include <cstdlib>
#include <iostream>
#include <string>

using namespace mt26009;

namespace {

int passed = 0;
int failed = 0;

void check(bool condition, const std::string& label) {
    if (condition) {
        ++passed;
        std::cout << "[PASS] " << label << '\n';
    } else {
        ++failed;
        std::cout << "[FAIL] " << label << '\n';
    }
}

bool sameCounts(const Counts& a, const Counts& b) {
    return a.S == b.S && a.I == b.I && a.R == b.R &&
           a.V == b.V && a.D == b.D;
}

bool sameGrid(const Grid& a, const Grid& b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (a[i].state != b[i].state ||
            a[i].infectedDays != b[i].infectedDays) return false;
    }
    return true;
}

bool sameResults(const SimulationResult& a, const SimulationResult& b) {
    if (a.daysSimulated != b.daysSimulated ||
        a.stoppedBecauseNoInfected != b.stoppedBecauseNoInfected ||
        a.dailyResults.size() != b.dailyResults.size() ||
        !sameCounts(a.finalCounts, b.finalCounts) ||
        !sameGrid(a.finalGrid, b.finalGrid)) return false;

    for (std::size_t i = 0; i < a.dailyResults.size(); ++i) {
        const auto& x = a.dailyResults[i];
        const auto& y = b.dailyResults[i];
        if (x.day != y.day || !sameCounts(x.counts, y.counts) ||
            x.betaEffective != y.betaEffective ||
            x.lockdownActive != y.lockdownActive ||
            x.checksum != y.checksum) return false;
    }
    return true;
}

void testRunnerEquivalence(
    DistributionStrategy strategy,
    int threads,
    int chunks,
    bool fixedDays
) {
    Parameters params;
    params.N = 19;
    params.maxDays = 18;
    params.beta = 0.22;
    params.infectiousDays = 4;
    params.mortality = 0.03;
    params.initialInfected = 15;
    params.vaccinatedFraction = 0.12;
    params.maskFactor = 0.95;
    params.lockdownFactor = 0.35;
    params.lockdownOn = 0.04;
    params.lockdownOff = 0.015;
    params.seed = 71023;

    const auto sequential = runSequentialSimulation(params, fixedDays);
    const auto parallel = runParallelSimulation(
        params, threads, chunks, strategy, fixedDays
    );

    const std::string name =
        "Parallel runner matches sequential: T=" +
        std::to_string(threads) + ", C=" + std::to_string(chunks) +
        (strategy == DistributionStrategy::RowStrips ? ", rows" :
         strategy == DistributionStrategy::SquareBlocks ? ", blocks" :
         ", interleaved") + (fixedDays ? ", fixed" : ", early-stop");

    check(sameResults(sequential, parallel), name);
}

void testInvalidRunnerArguments() {
    Parameters params;
    params.N = 5;
    params.maxDays = 2;
    params.initialInfected = 1;

    bool zeroThreadsRejected = false;
    bool zeroChunksRejected = false;

    try {
        (void)runParallelSimulation(
            params, 0, 1, DistributionStrategy::RowStrips, true
        );
    } catch (const std::invalid_argument&) {
        zeroThreadsRejected = true;
    }

    try {
        (void)runParallelSimulation(
            params, 2, 0, DistributionStrategy::RowStrips, true
        );
    } catch (const std::invalid_argument&) {
        zeroChunksRejected = true;
    }

    check(zeroThreadsRejected, "Parallel runner rejects zero threads");
    check(zeroChunksRejected, "Parallel runner rejects zero chunks");
}

} // namespace

int main() {
    for (const auto strategy : {
             DistributionStrategy::RowStrips,
             DistributionStrategy::SquareBlocks,
             DistributionStrategy::InterleavedRows}) {
        testRunnerEquivalence(strategy, 1, 1, true);
        testRunnerEquivalence(strategy, 3, 7, true);
        testRunnerEquivalence(strategy, 7, 23, false);
    }

    testInvalidRunnerArguments();

    std::cout << "\nParallel runner tests: " << passed
              << " passed, " << failed << " failed.\n";
    return failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
