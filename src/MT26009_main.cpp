
/*
 * Author: Abhiyanshu Anand
 * Roll Number: MT26009
 * Project: CSE600 Assignment 3
 * Description: Command-line interface and main simulation entry point.
 */

#include "MT26009_model.hpp"
#include "MT26009_runner.hpp"
#include "MT26009_output.hpp"
#include "MT26009_snapshot.hpp"
#include "MT26009_sweep.hpp"

#include <iostream>
#include <string>
#include <stdexcept>
#include <limits>
#include <cmath>
#include <cstdint>
#include <memory>
#include <sstream>
using namespace mt26009;
namespace {

void printHelp() {
    std::cout
        << "\nCSE600 Pandemic Simulation - MT26009\n\n"
        << "Usage:\n"
        << "  MT26009_Assignment3 [options]\n\n"
        << "Options:\n"
        << "  --N VALUE           Grid dimension (default: 1000)\n"
        << "  --days VALUE        Maximum simulation days (default: 200)\n"
        << "  --beta VALUE        Transmission probability (default: 0.08)\n"
        << "  --infectious VALUE  Infectious duration (default: 7)\n"
        << "  --infected VALUE    Initial infected population (default: 10)\n"
        << "  --vaccinated VALUE  Vaccinated fraction [0,1] (default: 0)\n"
        << "  --mortality VALUE   Mortality probability [0,1] (default: 0.01)\n"
        << "  --mask VALUE        Mask factor [0,1] (default: 1)\n"
        << "  --lockdown VALUE    Lockdown factor [0,1] (default: 0.3)\n"
        << "  --lockdown-on VALUE  Lockdown activation threshold\n"
        << "  --lockdown-off VALUE Lockdown deactivation threshold\n"
        << "  --seed VALUE       Random seed (default: 42)\n"
        << "  --threads VALUE    Worker threads (default: 1)\n"
        << "  --chunks VALUE     Work chunks per day (default: 1)\n"
        << "  --parallel         Use the persistent thread-pool runner\n"
        << "  --thread-per-day   Create and join C fresh row-strip threads each day\n"
        << "  --strategy VALUE   row-strips|square-blocks|interleaved-rows\n"
        << "  --output FILE      CSV output path\n"
        << "  --fixed-days       Run exactly maxDays days\n"
        << "  --sweep            Run asynchronous beta/vaccination/seed parameter sweep\n"
        << "  --sweep-beta LIST  Comma-separated beta values (default: 0.04,0.08,0.12)\n"
        << "  --sweep-vaccinated LIST Comma-separated vaccination fractions (default: 0,0.3)\n"
        << "  --sweep-seeds N    Number of seeds per parameter pair (default: 3)\n"
        << "  --sweep-concurrency N Maximum simultaneous simulations (default: 2)\n"
        << "  --sweep-run-threads N Worker threads inside each sweep simulation (default: 1)\n"
        << "  --sweep-run-chunks N Chunks per sweep simulation (default: 1)\n"
        << "  --sweep-time-limit SEC Stop dispatching after this many seconds (0 = unlimited)\n"
        << "  --sweep-output FILE Sweep summary CSV\n"
        << "  --help             Display this help\n\n"
        << "Example:\n"
        << "  MT26009_Assignment3 --N 100 --days 50 --beta 0.08 "
        << "--infected 10 --seed 42 --output results/daily.csv\n\n";
}

std::string getValue(int& index, int argc, char* argv[]) {
    if (index + 1 >= argc) {
        throw std::invalid_argument(
            "Missing value after " + std::string(argv[index]));
    }

    ++index;
    return argv[index];
}

int parseInt(const std::string& value, const std::string& option) {
    std::size_t position = 0;
    int parsed = 0;

    try {
        parsed = std::stoi(value, &position);
    } catch (...) {
        throw std::invalid_argument("Invalid integer for " + option);
    }

    if (position != value.size()) {
        throw std::invalid_argument("Invalid integer for " + option);
    }

    return parsed;
}

std::uint64_t parseSeed(const std::string& value) {
    if (value.empty() || value.front() == '-') {
        throw std::invalid_argument("Seed must be a non-negative integer.");
    }

    std::size_t position = 0;
    unsigned long long parsed = 0;

    try {
        parsed = std::stoull(value, &position);
    } catch (...) {
        throw std::invalid_argument("Invalid seed value.");
    }

    if (position != value.size()) {
        throw std::invalid_argument("Invalid seed value.");
    }

    return static_cast<std::uint64_t>(parsed);
}

double parseDouble(const std::string& value,
                   const std::string& option) {
    std::size_t position = 0;
    double parsed = 0.0;

    try {
        parsed = std::stod(value, &position);
    } catch (...) {
        throw std::invalid_argument("Invalid number for " + option);
    }

    if (position != value.size() || !std::isfinite(parsed)) {
        throw std::invalid_argument("Invalid number for " + option);
    }

    return parsed;
}

std::vector<double> parseDoubleList(const std::string& value, const std::string& option) {
    std::vector<double> values;
    std::stringstream stream(value);
    std::string item;
    while (std::getline(stream, item, ',')) {
        if (item.empty()) throw std::invalid_argument("Empty value in " + option);
        values.push_back(parseDouble(item, option));
    }
    if (values.empty()) throw std::invalid_argument("Empty list for " + option);
    return values;
}

void validateParameters(const Parameters& params) {
    if (params.N <= 0) {
        throw std::invalid_argument("N must be positive.");
    }

    if (params.maxDays <= 0) {
        throw std::invalid_argument("days must be positive.");
    }

    if (params.threads <= 0 || params.chunks <= 0) {
        throw std::invalid_argument(
            "threads and chunks must be positive."
        );
    }

    if (params.infectiousDays <= 0) {
        throw std::invalid_argument("infectious duration must be positive.");
    }

    if (params.beta < 0.0 || params.beta > 1.0) {
        throw std::invalid_argument("beta must be between 0 and 1.");
    }

    if (params.mortality < 0.0 || params.mortality > 1.0) {
        throw std::invalid_argument("mortality must be between 0 and 1.");
    }

    if (params.vaccinatedFraction < 0.0 ||
        params.vaccinatedFraction > 1.0) {
        throw std::invalid_argument("vaccinated must be between 0 and 1.");
    }

    if (!std::isfinite(params.maskFactor) ||
        params.maskFactor <= 0.0 ||
        params.maskFactor > 1.0) {
        throw std::invalid_argument("mask must satisfy 0 < mask <= 1.");
    }

    if (params.lockdownFactor < 0.0 ||
        params.lockdownFactor > 1.0) {
        throw std::invalid_argument("lockdown must be between 0 and 1.");
    }

    if (params.lockdownOn < 0.0 || params.lockdownOn > 1.0 ||
        params.lockdownOff < 0.0 || params.lockdownOff > 1.0 ||
        params.lockdownOff >= params.lockdownOn) {
        throw std::invalid_argument(
            "Lockdown thresholds must satisfy 0 <= off < on <= 1.");
    }

    // Also validates population size and initial population constraints.
(void)mt26009::initializePopulation(params);
}

} // namespace

int main(int argc, char* argv[]) {
    try {
        Parameters params;
        std::string outputFile = "results/MT26009_daily.csv";
        bool fixedDays = false;
        bool parallelMode = false;
        bool threadPerDayMode = false;
        int snapshotEvery = 0;
        std::string snapshotPrefix = "results/MT26009_snapshot";
        SnapshotMode snapshotMode = SnapshotMode::Async;
        std::size_t maxPendingSnapshots = 2;
        unsigned int ioLatencyMs = 0;
        bool sweepMode = false;
        mt26009::SweepConfig sweepConfig;
        sweepConfig.base = params;
        DistributionStrategy strategy = DistributionStrategy::RowStrips;

        for (int i = 1; i < argc; ++i) {
            const std::string option = argv[i];

            if (option == "--help") {
                printHelp();
                return 0;
            } else if (option == "--fixed-days") {
                fixedDays = true;
            } else if (option == "--sweep") {
                sweepMode = true;
            } else if (option == "--sweep-beta") {
                sweepConfig.betaValues = parseDoubleList(getValue(i, argc, argv), option);
            } else if (option == "--sweep-vaccinated") {
                sweepConfig.vaccinatedValues = parseDoubleList(getValue(i, argc, argv), option);
            } else if (option == "--sweep-seeds") {
                sweepConfig.seedCount = parseInt(getValue(i, argc, argv), option);
            } else if (option == "--sweep-concurrency") {
                const int n = parseInt(getValue(i, argc, argv), option);
                if (n <= 0) throw std::invalid_argument("sweep-concurrency must be positive.");
                sweepConfig.concurrency = static_cast<std::size_t>(n);
            } else if (option == "--sweep-run-threads") {
                sweepConfig.threadsPerRun = parseInt(getValue(i, argc, argv), option);
            } else if (option == "--sweep-run-chunks") {
                sweepConfig.chunksPerRun = parseInt(getValue(i, argc, argv), option);
            } else if (option == "--sweep-time-limit") {
                sweepConfig.timeLimitSeconds = parseDouble(getValue(i, argc, argv), option);
            } else if (option == "--sweep-output") {
                sweepConfig.outputFile = getValue(i, argc, argv);
            } else if (option == "--parallel") {
                parallelMode = true;
            } else if (option == "--thread-per-day") {
                threadPerDayMode = true;
            } else if (option == "--snapshot-every") {
                snapshotEvery = parseInt(getValue(i, argc, argv), option);
            } else if (option == "--snapshot-prefix") {
                snapshotPrefix = getValue(i, argc, argv);
            } else if (option == "--snapshot-mode") {
                const std::string value = getValue(i, argc, argv);
                if (value == "blocking") snapshotMode = SnapshotMode::Blocking;
                else if (value == "async") snapshotMode = SnapshotMode::Async;
                else throw std::invalid_argument("snapshot-mode must be blocking or async.");
            } else if (option == "--max-pending") {
                const int value = parseInt(getValue(i, argc, argv), option);
                if (value <= 0) throw std::invalid_argument("max-pending must be positive.");
                maxPendingSnapshots = static_cast<std::size_t>(value);
            } else if (option == "--io-latency") {
                const int value = parseInt(getValue(i, argc, argv), option);
                if (value < 0) throw std::invalid_argument("io-latency cannot be negative.");
                ioLatencyMs = static_cast<unsigned int>(value);
            } else if (option == "--threads") {
                params.threads = parseInt(getValue(i, argc, argv), option);
            } else if (option == "--chunks") {
                params.chunks = parseInt(getValue(i, argc, argv), option);
            } else if (option == "--strategy") {
                const std::string value = getValue(i, argc, argv);
                if (value == "row-strips") {
                    strategy = DistributionStrategy::RowStrips;
                } else if (value == "square-blocks") {
                    strategy = DistributionStrategy::SquareBlocks;
                } else if (value == "interleaved-rows") {
                    strategy = DistributionStrategy::InterleavedRows;
                } else {
                    throw std::invalid_argument(
                        "Unknown strategy: " + value
                    );
                }
            } else if (option == "--N") {
                params.N = parseInt(getValue(i, argc, argv), option);
            } else if (option == "--days") {
                params.maxDays = parseInt(getValue(i, argc, argv), option);
            } else if (option == "--beta") {
                params.beta = parseDouble(getValue(i, argc, argv), option);
            } else if (option == "--infectious") {
                params.infectiousDays =
                    parseInt(getValue(i, argc, argv), option);
            } else if (option == "--infected") {
                params.initialInfected =
                    parseInt(getValue(i, argc, argv), option);
            } else if (option == "--vaccinated") {
                params.vaccinatedFraction =
                    parseDouble(getValue(i, argc, argv), option);
            } else if (option == "--mortality") {
                params.mortality =
                    parseDouble(getValue(i, argc, argv), option);
            } else if (option == "--mask") {
                params.maskFactor =
                    parseDouble(getValue(i, argc, argv), option);
            } else if (option == "--lockdown") {
                params.lockdownFactor =
                    parseDouble(getValue(i, argc, argv), option);
            } else if (option == "--lockdown-on") {
                params.lockdownOn =
                    parseDouble(getValue(i, argc, argv), option);
            } else if (option == "--lockdown-off") {
                params.lockdownOff =
                    parseDouble(getValue(i, argc, argv), option);
            } else if (option == "--seed") {
                params.seed = parseSeed(getValue(i, argc, argv));
            } else if (option == "--output") {
                outputFile = getValue(i, argc, argv);
            } else {
                throw std::invalid_argument("Unknown option: " + option);
            }
        }

        if (sweepMode) {
            if (parallelMode || threadPerDayMode || snapshotEvery > 0)
                throw std::invalid_argument("Sweep mode runs independent sequential simulations; do not combine it with --parallel, --thread-per-day, or snapshots.");
            validateParameters(params);
            sweepConfig.base = params;
            if (sweepConfig.betaValues.empty()) sweepConfig.betaValues = {0.04, 0.08, 0.12};
            if (sweepConfig.vaccinatedValues.empty()) sweepConfig.vaccinatedValues = {0.0, 0.3};
            std::cout << "\nCSE600 Assignment 3 - Asynchronous Parameter Sweep\n"
                      << "Author: Abhiyanshu Anand\nRoll Number: MT26009\n"
                      << "Grid: " << params.N << " x " << params.N << " | Days: " << params.maxDays
                      << " | Concurrent runs: " << sweepConfig.concurrency
                      << " | Threads per run: " << sweepConfig.threadsPerRun << "\n";
            const auto report = mt26009::runParameterSweep(sweepConfig);
            return report.completedRuns == report.totalRuns ? 0 : 2;
        }

        if (parallelMode && threadPerDayMode) {
            throw std::invalid_argument("Choose either --parallel or --thread-per-day, not both.");
        }

        validateParameters(params);
        if (snapshotEvery < 0) throw std::invalid_argument("snapshot-every cannot be negative.");

        std::cout << "\nCSE600 Assignment 3\n"
                  << "Author: Abhiyanshu Anand\n"
                  << "Roll Number: MT26009\n\n";

        std::cout << "Grid: " << params.N << " x " << params.N << '\n'
                  << "Population: " << mt26009::populationSize(params.N) << '\n'
                  << "Maximum days: " << params.maxDays << '\n'
                  << "Initial infected: " << params.initialInfected << '\n'
                  << "Seed: " << params.seed << '\n'
                  << "Execution mode: "
                  << (threadPerDayMode ? "Thread per day" : parallelMode ? "Parallel thread pool" : "Sequential")
                  << "\n"
                  << "Thread count: " << params.threads << '\n'
                  << "Chunk count: " << params.chunks << '\n'
                  << "Execution duration: "
                  << (fixedDays ? "Fixed days" : "Early stopping")
                  << "\n\n";

        std::unique_ptr<mt26009::SnapshotWriter> snapshotWriter;
        mt26009::SnapshotCallback snapshotCallback;
        if (snapshotEvery > 0) {
            snapshotWriter = std::make_unique<mt26009::SnapshotWriter>(
                snapshotPrefix, snapshotMode, maxPendingSnapshots, ioLatencyMs);
            snapshotCallback = [&](int day, const Grid& grid) {
                if (day % snapshotEvery == 0) snapshotWriter->submit(day, grid);
            };
        }

        const mt26009::SimulationResult result = threadPerDayMode
            ? mt26009::runThreadPerDaySimulation(params, params.chunks, fixedDays, snapshotCallback)
            : parallelMode
            ? mt26009::runParallelSimulation(
                params, params.threads, params.chunks, strategy, fixedDays, snapshotCallback)
            : mt26009::runSequentialSimulation(params, fixedDays, snapshotCallback);

        if (snapshotWriter) snapshotWriter->finish();
        mt26009::writeDailyCsv(outputFile, result);
        if (snapshotWriter) {
            std::cout << "Snapshots written: " << snapshotWriter->snapshotsSubmitted() << '\n';
            for (const std::string& failure : snapshotWriter->failures())
                std::cerr << "Snapshot error: " << failure << '\n';
            if (!snapshotWriter->failures().empty())
                std::cerr << "One or more snapshot writes failed.\n";
        }

        std::cout << "Simulation completed.\n"
                  << "Simulation loop duration (seconds): " << result.simulationLoopSeconds << '\n'
                  << "Days simulated: " << result.daysSimulated << '\n'
                  << "Final S: " << result.finalCounts.S << '\n'
                  << "Final I: " << result.finalCounts.I << '\n'
                  << "Final R: " << result.finalCounts.R << '\n'
                  << "Final V: " << result.finalCounts.V << '\n'
                  << "Final D: " << result.finalCounts.D << '\n'
                  << "CSV saved to: " << outputFile << '\n';

        return 0;
    } catch (const std::exception& error) {
        std::cerr << "\nError: " << error.what() << '\n';
        std::cerr << "Use --help to see available options.\n";
        return 1;
    }
}
