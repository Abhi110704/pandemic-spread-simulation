/*
 * Author: Abhiyanshu Anand
 * Roll Number: MT26009
 * Project: CSE600 Assignment 3
 * Description: Verifies thread-per-day runner against sequential output.
 */
#include "MT26009_runner.hpp"
#include <cstdlib>
#include <iostream>
using namespace mt26009;

int main() {
    Parameters p;
    p.N = 23; p.maxDays = 16; p.beta = 0.21;
    p.infectiousDays = 4; p.mortality = 0.04;
    p.initialInfected = 12; p.vaccinatedFraction = 0.1;
    p.seed = 20261030; p.lockdownOn = 0.04; p.lockdownOff = 0.01;
    const auto reference = runSequentialSimulation(p, true);
    int failures = 0;
    for (int chunks : {1, 2, 3, 7, 23, 30}) {
        const auto actual = runThreadPerDaySimulation(p, chunks, true);
        bool equal = reference.daysSimulated == actual.daysSimulated &&
                     reference.dailyResults.size() == actual.dailyResults.size() &&
                     reference.finalCounts.S == actual.finalCounts.S &&
                     reference.finalCounts.I == actual.finalCounts.I &&
                     reference.finalCounts.R == actual.finalCounts.R &&
                     reference.finalCounts.V == actual.finalCounts.V &&
                     reference.finalCounts.D == actual.finalCounts.D;
        for (std::size_t i = 0; equal && i < reference.dailyResults.size(); ++i) {
            const auto& a = reference.dailyResults[i];
            const auto& b = actual.dailyResults[i];
            equal = a.day == b.day && a.counts.S == b.counts.S &&
                a.counts.I == b.counts.I && a.counts.R == b.counts.R &&
                a.counts.V == b.counts.V && a.counts.D == b.counts.D &&
                a.betaEffective == b.betaEffective && a.checksum == b.checksum;
        }
        std::cout << (equal ? "[PASS] " : "[FAIL] ")
                  << "Thread-per-day matches sequential for C=" << chunks << '\n';
        if (!equal) ++failures;
    }
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
