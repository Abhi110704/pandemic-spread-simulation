
/*
 * Author: Abhiyanshu Anand
 * Roll Number: MT26009
 * Project: CSE600 Assignment 3
 * Description: Tests asynchronous sweep execution, validation and reporting.
 */

#include "MT26009_sweep.hpp"
#include "MT26009_runner.hpp"

#include <cmath>
#include <cstdio>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#define CHECK(condition)                                      \
    do {                                                      \
        if (!(condition)) {                                   \
            throw std::runtime_error(                         \
                std::string("Check failed: ") + #condition +  \
                " at line " + std::to_string(__LINE__)        \
            );                                                \
        }                                                     \
    } while (false)

namespace {

void expectInvalidConfiguration(
    const mt26009::SweepConfig& config,
    const std::string& testName
) {
    bool rejected = false;

    try {
        (void)mt26009::runParameterSweep(config);
    }
    catch (const std::invalid_argument&) {
        rejected = true;
    }
    catch (const std::exception& error) {
        throw std::runtime_error(
            testName +
            " threw an unexpected exception: " +
            error.what()
        );
    }

    CHECK(rejected);

    std::cout << "[PASS] " << testName << '\n';
}

mt26009::SweepConfig validConfig() {
    mt26009::SweepConfig config;

    config.base.N = 30;
    config.base.maxDays = 8;
    config.base.initialInfected = 5;
    config.base.seed = 100;

    config.betaValues = {0.05, 0.1};
    config.vaccinatedValues = {0.0};

    config.seedCount = 2;
    config.concurrency = 2;
    config.threadsPerRun = 2;
    config.chunksPerRun = 4;

    config.outputFile = "MT26009_test_sweep_output.csv";

    return config;
}

// Parses one CSV data row.
std::vector<std::string> parseCsvRow(const std::string& line) {
    std::vector<std::string> fields;
    std::stringstream stream(line);
    std::string field;

    while (std::getline(stream, field, ',')) {
        fields.push_back(field);
    }

    return fields;
}

// Compares floating-point CSV values with a tolerance.
bool approximatelyEqual(
    double actual,
    double expected,
    double tolerance = 1e-9
) {
    return std::isfinite(actual) &&
           std::abs(actual - expected) <= tolerance;
}

// Test the sweep's reported metrics against an independent
// sequential simulation with identical parameters and seed.
void verifySweepNumericalResults() {
    auto config = validConfig();

    config.base.N = 35;
    config.base.maxDays = 15;
    config.base.initialInfected = 8;
    config.base.infectiousDays = 5;
    config.base.mortality = 0.08;
    config.base.maskFactor = 0.9;
    config.base.lockdownFactor = 0.4;
    config.base.lockdownOn = 0.03;
    config.base.lockdownOff = 0.01;
    config.base.seed = 98765;

    config.betaValues = {0.12};
    config.vaccinatedValues = {0.10};

    config.seedCount = 1;
    config.concurrency = 1;
    config.threadsPerRun = 1;
    config.chunksPerRun = 1;

    config.outputFile =
        "MT26009_test_sweep_numerical_output.csv";

    // ---------------------------------------------------------
    // 1. Run the parameter sweep.
    // ---------------------------------------------------------

    const auto report =
        mt26009::runParameterSweep(config);

    CHECK(report.totalRuns == 1);
    CHECK(report.completedRuns == 1);
    CHECK(report.failedRuns.empty());
    CHECK(report.missingRunIds.empty());

    // ---------------------------------------------------------
    // 2. Independently execute the same sequential simulation.
    // ---------------------------------------------------------

    Parameters expectedParams = config.base;

    expectedParams.beta = config.betaValues[0];
    expectedParams.vaccinatedFraction =
        config.vaccinatedValues[0];

    expectedParams.seed = config.base.seed;

    const mt26009::SimulationResult expected =
        mt26009::runSequentialSimulation(
            expectedParams,
            false
        );

    const std::size_t population =
        mt26009::populationSize(expectedParams.N);

    double expectedPeakFraction = 0.0;
    int expectedPeakDay = 0;

    for (const auto& day : expected.dailyResults) {
        const double fraction =
            static_cast<double>(day.counts.I) /
            static_cast<double>(population);

        if (fraction > expectedPeakFraction) {
            expectedPeakFraction = fraction;
            expectedPeakDay = day.day;
        }
    }

    const std::uint64_t expectedTotalInfected =
        expected.finalCounts.I +
        expected.finalCounts.R +
        expected.finalCounts.D;

    const std::uint64_t expectedDeaths =
        expected.finalCounts.D;

    const int expectedDays =
        expected.daysSimulated;

    // ---------------------------------------------------------
    // 3. Read the sweep CSV.
    // ---------------------------------------------------------

    std::ifstream input(config.outputFile);

    CHECK(input.good());

    std::string header;
    std::string dataRow;
    std::string extraRow;

    CHECK(static_cast<bool>(std::getline(input, header)));
    CHECK(static_cast<bool>(std::getline(input, dataRow)));

    // Exactly one successful job should produce one data row.
    CHECK(!static_cast<bool>(std::getline(input, extraRow)));

    input.close();

    const auto fields = parseCsvRow(dataRow);

    CHECK(fields.size() == 9);

    // ---------------------------------------------------------
    // 4. Compare every reported metric.
    // ---------------------------------------------------------

    CHECK(std::stoull(fields[0]) == 1);

    CHECK(approximatelyEqual(
        std::stod(fields[1]),
        expectedParams.beta
    ));

    CHECK(approximatelyEqual(
        std::stod(fields[2]),
        expectedParams.vaccinatedFraction
    ));

    CHECK(std::stoull(fields[3]) == expectedParams.seed);

    CHECK(approximatelyEqual(
        std::stod(fields[4]),
        expectedPeakFraction
    ));

    CHECK(std::stoi(fields[5]) == expectedPeakDay);

    CHECK(std::stoull(fields[6]) == expectedTotalInfected);

    CHECK(std::stoull(fields[7]) == expectedDeaths);

    CHECK(std::stoi(fields[8]) == expectedDays);

    std::remove(config.outputFile.c_str());

    std::cout
        << "[PASS] Sweep metrics match independent sequential simulation\n";
}

} // namespace

int main() {
    try {
        // -----------------------------------------------------
        // Test 1: Valid asynchronous sweep execution.
        // -----------------------------------------------------

        {
            auto config = validConfig();

            const auto report =
                mt26009::runParameterSweep(config);

            CHECK(report.totalRuns == 4);
            CHECK(report.completedRuns == 4);
            CHECK(report.missingRunIds.empty());
            CHECK(report.failedRuns.empty());

            std::ifstream input(config.outputFile);

            CHECK(input.good());

            std::string line;
            int lines = 0;

            while (std::getline(input, line)) {
                ++lines;
            }

            CHECK(lines == 5);

            input.close();

            std::remove(config.outputFile.c_str());

            std::cout
                << "[PASS] Valid asynchronous sweep and CSV output\n";
        }

        // Test 2: NaN beta.
        {
            auto config = validConfig();

            config.betaValues = {
                std::numeric_limits<double>::quiet_NaN()
            };

            expectInvalidConfiguration(config, "NaN beta");
        }

        // Test 3: Infinite vaccination fraction.
        {
            auto config = validConfig();

            config.vaccinatedValues = {
                std::numeric_limits<double>::infinity()
            };

            expectInvalidConfiguration(
                config,
                "Infinite vaccination fraction"
            );
        }

        // Test 4: Insufficient susceptible population.
        {
            auto config = validConfig();

            config.base.N = 30;
            config.base.initialInfected = 5;

            config.vaccinatedValues = {0.99999};

            expectInvalidConfiguration(
                config,
                "Insufficient susceptible population"
            );
        }

        // Test 5: NaN time limit.
        {
            auto config = validConfig();

            config.timeLimitSeconds =
                std::numeric_limits<double>::quiet_NaN();

            expectInvalidConfiguration(
                config,
                "NaN time limit"
            );
        }

        // Test 6: Negative seed count.
        {
            auto config = validConfig();

            config.seedCount = -1;

            expectInvalidConfiguration(
                config,
                "Negative seed count"
            );
        }

        // Test 7: Negative lockdown-off threshold.
        {
            auto config = validConfig();

            config.base.lockdownOff = -0.1;
            config.base.lockdownOn = 0.2;

            expectInvalidConfiguration(
                config,
                "Negative lockdown-off threshold"
            );
        }

        // Test 8: Lockdown-on threshold above 1.
        {
            auto config = validConfig();

            config.base.lockdownOff = 0.1;
            config.base.lockdownOn = 1.1;

            expectInvalidConfiguration(
                config,
                "Lockdown-on threshold above 1"
            );
        }

        // Test 9: Lockdown-off threshold above 1.
        {
            auto config = validConfig();

            config.base.lockdownOff = 1.1;
            config.base.lockdownOn = 1.2;

            expectInvalidConfiguration(
                config,
                "Lockdown-off threshold above 1"
            );
        }

        // Test 10: Negative lockdown-on threshold.
        {
            auto config = validConfig();

            config.base.lockdownOff = -0.2;
            config.base.lockdownOn = -0.1;

            expectInvalidConfiguration(
                config,
                "Negative lockdown-on threshold"
            );
        }

        // Test 11: Equal lockdown thresholds.
        {
            auto config = validConfig();

            config.base.lockdownOff = 0.2;
            config.base.lockdownOn = 0.2;

            expectInvalidConfiguration(
                config,
                "Equal lockdown thresholds"
            );
        }

        // Test 12: Valid boundary thresholds.
        {
            auto config = validConfig();

            config.base.lockdownOff = 0.0;
            config.base.lockdownOn = 1.0;

            const auto report =
                mt26009::runParameterSweep(config);

            CHECK(report.totalRuns == 4);
            CHECK(report.completedRuns == 4);
            CHECK(report.missingRunIds.empty());
            CHECK(report.failedRuns.empty());

            std::remove(config.outputFile.c_str());

            std::cout
                << "[PASS] Valid lockdown boundary thresholds\n";
        }

        // Test 13: Numerical result verification.
        verifySweepNumericalResults();

        std::cout
            << "\nAll sweep regression tests passed.\n";

        return 0;
    }
    catch (const std::exception& error) {
        std::cerr
            << "\n[TEST FAILED] "
            << error.what()
            << '\n';

        return 1;
    }
}
