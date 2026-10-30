/*
 * Author: Abhiyanshu Anand
 * Roll Number: MT26009
 * Project: CSE600 Assignment 3
 * Description: Asynchronous parameter-sweep interface.
 */
#ifndef MT26009_SWEEP_HPP
#define MT26009_SWEEP_HPP

#include "MT26009_model.hpp"
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace mt26009 {
struct SweepConfig {
    Parameters base;
    std::vector<double> betaValues;
    std::vector<double> vaccinatedValues;
    int seedCount = 3;
    std::size_t concurrency = 2;
    int threadsPerRun = 1;
    int chunksPerRun = 1;
    double timeLimitSeconds = 0.0; // zero means unlimited
    std::string outputFile = "results/MT26009_sweep.csv";
};

struct SweepSummary {
    std::size_t runId = 0;
    double beta = 0.0;
    double vaccinatedFraction = 0.0;
    std::uint64_t seed = 0;
    double peakInfectedFraction = 0.0;
    int peakDay = 0;
    std::uint64_t totalInfected = 0;
    std::uint64_t totalDeaths = 0;
    int daysSimulated = 0;
};

// Describes a simulation that started but failed during execution.
struct SweepFailure {
    std::size_t runId = 0;
    std::string message;
};

struct SweepReport {
    std::size_t totalRuns = 0;

    // Runs that completed successfully.
    std::size_t completedRuns = 0;

    // Runs that were never started before the time limit.
    std::vector<std::size_t> missingRunIds;

    // Runs that started but encountered an exception.
    std::vector<SweepFailure> failedRuns;
};

SweepReport runParameterSweep(const SweepConfig& config);
}
#endif
