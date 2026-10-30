
/*
 * Author: Abhiyanshu Anand
 * Roll Number: MT26009
 * Project: CSE600 Assignment 3
 * Description: Tests the sequential simulation runner.
 */

#include "MT26009_runner.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace mt26009;

namespace {

int testsPassed = 0;
int testsFailed = 0;

void check(bool condition, const std::string& testName) {
    if (condition) {
        ++testsPassed;
        std::cout << "[PASS] " << testName << '\n';
    } else {
        ++testsFailed;
        std::cout << "[FAIL] " << testName << '\n';
    }
}

void testDayZeroPopulation() {
    Parameters params;
    params.N = 10;
    params.initialInfected = 5;
    params.vaccinatedFraction = 0.2;
    params.seed = 42;

    const auto result = runSequentialSimulation(params, true);

    const Counts& dayZero = result.dailyResults.front().counts;

    check(result.dailyResults.front().day == 0 &&
          dayZero.S + dayZero.I + dayZero.R +
          dayZero.V + dayZero.D == 100,
          "Day 0 population is recorded correctly");
}

void testFixedDayRun() {
    Parameters params;
    params.N = 10;
    params.maxDays = 10;
    params.initialInfected = 5;
    params.seed = 42;

    const auto result = runSequentialSimulation(params, true);

    check(result.daysSimulated == 10 &&
          result.dailyResults.size() == 11 &&
          result.dailyResults.back().day == 10,
          "Fixed-day mode runs exactly maxDays days");
}

void testEarlyStopping() {
    Parameters params;
    params.N = 5;
    params.maxDays = 20;
    params.initialInfected = 0;
    params.seed = 42;

    const auto result = runSequentialSimulation(params, false);

    check(result.daysSimulated == 0 &&
          result.dailyResults.size() == 1 &&
          result.stoppedBecauseNoInfected,
          "Normal mode stops immediately with zero infections");
}

void testFixedDaysWithZeroInfections() {
    Parameters params;
    params.N = 5;
    params.maxDays = 5;
    params.initialInfected = 0;
    params.seed = 42;

    const auto result = runSequentialSimulation(params, true);

    check(result.daysSimulated == 5 &&
          result.dailyResults.size() == 6 &&
          !result.stoppedBecauseNoInfected,
          "Fixed-day mode continues with zero infections");
}

void testPopulationConservation() {
    Parameters params;
    params.N = 10;
    params.maxDays = 15;
    params.initialInfected = 10;
    params.beta = 0.08;
    params.infectiousDays = 7;
    params.mortality = 0.01;
    params.seed = 42;

    const auto result = runSequentialSimulation(params, true);

    bool valid = true;

    for (const auto& daily : result.dailyResults) {
        const std::uint64_t total =
            daily.counts.S + daily.counts.I +
            daily.counts.R + daily.counts.V +
            daily.counts.D;

        if (total != 100) {
            valid = false;
            break;
        }
    }

    check(valid, "Population remains constant on every day");
}

void testFinalCountsConsistency() {
    Parameters params;
    params.N = 10;
    params.maxDays = 10;
    params.initialInfected = 5;
    params.seed = 42;

    const auto result = runSequentialSimulation(params, true);
    const Counts actual = countPopulation(result.finalGrid);

    check(actual.S == result.finalCounts.S &&
          actual.I == result.finalCounts.I &&
          actual.R == result.finalCounts.R &&
          actual.V == result.finalCounts.V &&
          actual.D == result.finalCounts.D,
          "Final counts match the final grid");
}

void testInvalidMaxDays() {
    Parameters params;
    params.N = 5;
    params.maxDays = 0;

    bool exceptionThrown = false;

    try {
        (void)runSequentialSimulation(params, true);
    } catch (const std::invalid_argument&) {
        exceptionThrown = true;
    }

    check(exceptionThrown, "Zero maxDays is rejected");
}

} // namespace

int main() {
    testDayZeroPopulation();
    testFixedDayRun();
    testEarlyStopping();
    testFixedDaysWithZeroInfections();
    testPopulationConservation();
    testFinalCountsConsistency();
    testInvalidMaxDays();

    std::cout << "\nRunner tests: "
              << testsPassed << " passed, "
              << testsFailed << " failed.\n";

    return testsFailed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
