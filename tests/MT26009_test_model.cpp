
/*
 * Author: Abhiyanshu Anand
 * Roll Number: MT26009
 * Project: CSE600 Assignment 3
 * Description: Population initialization unit tests.
 */

#include "MT26009_model.hpp"

#include <iostream>
#include <stdexcept>
#include <limits>

using namespace mt26009;

int passed = 0;
int failed = 0;

void check(bool condition, const char* description) {

    if (condition) {
        ++passed;
        std::cout << "[PASS] " << description << '\n';
    }
    else {
        ++failed;
        std::cerr << "[FAIL] " << description << '\n';
    }
}

template <typename Function>
void checkThrows(
    Function function,
    const char* description
) {

    try {
        function();
        check(false, description);
    }
    catch (const std::exception&) {
        check(true, description);
    }
}

int main() {

    // Test 1: Default parameters.
    {
        Parameters p;
        p.N = 10;

        Grid grid = initializePopulation(p);
        Counts c = countPopulation(grid);

        check(
            grid.size() == 100 &&
            c.S == 90 &&
            c.I == 10 &&
            c.V == 0,
            "Default initialization"
        );
    }

    // Test 2: Vaccination.
    {
        Parameters p;
        p.N = 10;
        p.vaccinatedFraction = 0.20;
        p.initialInfected = 10;

        Grid grid = initializePopulation(p);
        Counts c = countPopulation(grid);

        check(
            c.V == 20 &&
            c.I == 10 &&
            c.S == 70,
            "Twenty percent vaccination"
        );
    }

    // Test 3: Complete vaccination.
    {
        Parameters p;
        p.N = 10;
        p.vaccinatedFraction = 1.0;
        p.initialInfected = 0;

        Grid grid = initializePopulation(p);
        Counts c = countPopulation(grid);

        check(
            c.V == 100 &&
            c.S == 0 &&
            c.I == 0,
            "One hundred percent vaccination"
        );
    }

    // Test 4: No vaccination.
    {
        Parameters p;
        p.N = 10;
        p.vaccinatedFraction = 0.0;
        p.initialInfected = 10;

        Grid grid = initializePopulation(p);
        Counts c = countPopulation(grid);

        check(
            c.V == 0 && c.I == 10 && c.S == 90,
            "Zero percent vaccination"
        );
    }

    // Test 5: Single-cell population.
    {
        Parameters p;
        p.N = 1;
        p.initialInfected = 1;

        Grid grid = initializePopulation(p);

        check(
            grid.size() == 1 &&
            grid[0].state == State::I &&
            grid[0].infectedDays == 0,
            "Single-cell population"
        );
    }

    // Test 6: No initial infections.
    {
        Parameters p;
        p.N = 5;
        p.initialInfected = 0;

        Grid grid = initializePopulation(p);
        Counts c = countPopulation(grid);

        check(
            c.I == 0 && c.S == 25,
            "Zero initial infections"
        );
    }

    // Test 7: All remaining susceptible people infected.
    {
        Parameters p;
        p.N = 5;
        p.vaccinatedFraction = 0.2;
        p.initialInfected = 20;

        Grid grid = initializePopulation(p);
        Counts c = countPopulation(grid);

        check(
            c.V == 5 && c.I == 20 && c.S == 0,
            "All non-vaccinated people infected"
        );
    }

    // Test 8: Same seed, same initial grid.
    {
        Parameters p;
        p.N = 20;
        p.seed = 42;

        Grid first = initializePopulation(p);
        Grid second = initializePopulation(p);

        bool identical = true;

        for (std::size_t i = 0; i < first.size(); ++i) {
            if (first[i].state != second[i].state ||
                first[i].infectedDays != second[i].infectedDays) {
                identical = false;
                break;
            }
        }

        check(identical, "Same seed gives identical initialization");
    }

    // Test 9: Different seeds produce different selected layouts
    // for this specific test configuration.
    {
        Parameters p;
        p.N = 20;
        p.seed = 42;

        Grid first = initializePopulation(p);

        p.seed = 99;

        Grid second = initializePopulation(p);

        bool identical = true;

        for (std::size_t i = 0; i < first.size(); ++i) {
            if (first[i].state != second[i].state) {
                identical = false;
                break;
            }
        }

        check(!identical, "Different seeds change selected layout");
    }

    // Test 10: Invalid grid size.
    {
        Parameters p;
        p.N = 0;

        checkThrows(
            [&]() { initializePopulation(p); },
            "Zero grid size rejected"
        );
    }

    // Test 11: Negative grid size.
    {
        Parameters p;
        p.N = -5;

        checkThrows(
            [&]() { initializePopulation(p); },
            "Negative grid size rejected"
        );
    }

    // Test 12: Negative vaccination fraction.
    {
        Parameters p;
        p.N = 10;
        p.vaccinatedFraction = -0.1;

        checkThrows(
            [&]() { initializePopulation(p); },
            "Negative vaccination fraction rejected"
        );
    }

    // Test 13: Vaccination greater than one.
    {
        Parameters p;
        p.N = 10;
        p.vaccinatedFraction = 1.1;

        checkThrows(
            [&]() { initializePopulation(p); },
            "Vaccination above one rejected"
        );
    }

    // Test 14: NaN vaccination fraction.
    {
        Parameters p;
        p.N = 10;
        p.vaccinatedFraction =
            std::numeric_limits<double>::quiet_NaN();

        checkThrows(
            [&]() { initializePopulation(p); },
            "NaN vaccination fraction rejected"
        );
    }

    // Test 15: Infinite vaccination fraction.
    {
        Parameters p;
        p.N = 10;
        p.vaccinatedFraction =
            std::numeric_limits<double>::infinity();

        checkThrows(
            [&]() { initializePopulation(p); },
            "Infinite vaccination fraction rejected"
        );
    }

    // Test 16: Negative initial infections.
    {
        Parameters p;
        p.N = 10;
        p.initialInfected = -1;

        checkThrows(
            [&]() { initializePopulation(p); },
            "Negative initial infection count rejected"
        );
    }

    // Test 17: More initial infections than available people.
    {
        Parameters p;
        p.N = 5;
        p.initialInfected = 26;

        checkThrows(
            [&]() { initializePopulation(p); },
            "Initial infections exceeding population rejected"
        );
    }

    // Test 18: Vaccination leaves insufficient susceptible people.
    {
        Parameters p;
        p.N = 5;
        p.vaccinatedFraction = 0.8;
        p.initialInfected = 6;

        checkThrows(
            [&]() { initializePopulation(p); },
            "Infections exceeding remaining susceptible population rejected"
        );
    }

    // Test 19: Fractional vaccination count uses floor.
    {
        Parameters p;
        p.N = 3;
        p.vaccinatedFraction = 0.5;
        p.initialInfected = 0;

        Grid grid = initializePopulation(p);
        Counts c = countPopulation(grid);

        check(
            c.V == 4 && c.S == 5,
            "Fractional vaccination count rounded down"
        );
    }

    // Test 20: Grid coordinate conversion.
    {
        check(
            cellIndex(2, 3, 5) == 13,
            "Correct 2D to 1D index conversion"
        );
    }

    // Test 21: Out-of-range coordinate.
    {
        checkThrows(
            []() { cellIndex(5, 0, 5); },
            "Out-of-range row rejected"
        );
    }

    // Test 22: Population count consistency.
    {
        Parameters p;
        p.N = 10;
        p.initialInfected = 10;

        Grid grid = initializePopulation(p);
        Counts c = countPopulation(grid);

        check(
            validPopulationCounts(c, 100),
            "Population counts sum to total population"
        );
    }

    // Test 23: Large but manageable initialization.
    {
        Parameters p;
        p.N = 500;
        p.initialInfected = 10;

        Grid grid = initializePopulation(p);
        Counts c = countPopulation(grid);

        check(
            grid.size() == 250000 &&
            validPopulationCounts(c, 250000),
            "Large population initialization"
        );
    }

    std::cout << "\n========== MODEL TEST SUMMARY ==========\n";
    std::cout << "Passed: " << passed << '\n';
    std::cout << "Failed: " << failed << '\n';

    return failed == 0 ? 0 : 1;
}
