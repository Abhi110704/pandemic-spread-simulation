
/*
 * Author: Abhiyanshu Anand
 * Roll Number: MT26009
 * Project: CSE600 Assignment 3
 * Description: Sequential simulation and boundary tests.
 */

#include "MT26009_simulation.hpp"

#include <iostream>
#include <stdexcept>
#include <limits>
#include <cmath>

using namespace mt26009;

int passed = 0;
int failed = 0;

void check(bool condition, const char* name) {
    if (condition) {
        ++passed;
        std::cout << "[PASS] " << name << '\n';
    } else {
        ++failed;
        std::cerr << "[FAIL] " << name << '\n';
    }
}

template <typename F>
void checkThrows(F function, const char* name) {
    try {
        function();
        check(false, name);
    } catch (const std::exception&) {
        check(true, name);
    }
}

Grid makeGrid(int N, State state = State::S) {
    return Grid(
        static_cast<std::size_t>(N) *
        static_cast<std::size_t>(N),
        Cell{state, 0}
    );
}

int main() {

    // 1. Corner cell has only three neighbours.
    {
        Grid g = makeGrid(3);
        g[1].state = State::I;
        g[3].state = State::I;
        g[4].state = State::I;

        check(
            countInfectedNeighbours(g, 0, 0, 3) == 3,
            "Top-left corner has three neighbours"
        );
    }


// 2. Top edge has five neighbours.
{
    Grid g = makeGrid(3);

    // Cell being checked: (0,1), index 1.
    // Its valid neighbours are:
    // (0,0), (0,2), (1,0), (1,1), (1,2).

    g[0].state = State::I;
    g[2].state = State::I;
    g[3].state = State::I;
    g[4].state = State::I;
    g[5].state = State::I;

    check(
        countInfectedNeighbours(g, 0, 1, 3) == 5,
        "Top-edge cell has five neighbours"
    );
}


    // 3. Centre cell has eight neighbours.
    {
        Grid g = makeGrid(3);

        for (std::size_t i = 0; i < 9; ++i) {
            if (i != 4) {
                g[i].state = State::I;
            }
        }

        check(
            countInfectedNeighbours(g, 1, 1, 3) == 8,
            "Centre cell has eight infected neighbours"
        );
    }

    // 4. No infected neighbours.
    {
        Grid g = makeGrid(3);

        check(
            countInfectedNeighbours(g, 1, 1, 3) == 0,
            "Zero infected neighbours"
        );
    }

    // 5. Single-cell grid.
    {
        Grid g = makeGrid(1);
        g[0].state = State::I;

        check(
            countInfectedNeighbours(g, 0, 0, 1) == 0,
            "Single-cell grid has no neighbours"
        );
    }

    // 6. Invalid coordinates.
    {
        Grid g = makeGrid(3);

        checkThrows(
            [&]() {
                countInfectedNeighbours(g, 3, 0, 3);
            },
            "Out-of-range coordinates rejected"
        );
    }

    // 7. Incorrect grid size.
    {
        Grid g = makeGrid(2);

        checkThrows(
            [&]() {
                countInfectedNeighbours(g, 0, 0, 3);
            },
            "Mismatched grid dimensions rejected"
        );
    }

    // 8. Zero transmission probability.
    {
        Parameters p;
        p.N = 3;
        p.beta = 0.0;

        Grid current = makeGrid(3);
        Grid next = makeGrid(3);

        current[4].state = State::I;

        Counts c = simulateDay(
            current, next, p, 0, 0.0
        );

        check(
            c.I == 1 && c.S == 8,
            "Zero transmission prevents infection"
        );
    }

    // 9. Certain infection with eight infected neighbours.
    {
        Parameters p;
        p.N = 3;
        p.beta = 1.0;

        Grid current = makeGrid(3, State::I);
        Grid next = makeGrid(3);

        current[4].state = State::S;

        Counts c = simulateDay(
            current, next, p, 0, 1.0
        );

        check(
            next[4].state == State::I &&
            next[4].infectedDays == 0 &&
            c.I == 9,
            "Certain infection with eight infected neighbours"
        );
    }

    // 10. One infected neighbour with beta = 1.
    {
        Parameters p;
        p.N = 3;
        p.beta = 1.0;

        Grid current = makeGrid(3);
        Grid next = makeGrid(3);

        current[0].state = State::I;

        Counts c = simulateDay(
            current, next, p, 0, 1.0
        );

        check(
            next[1].state == State::I &&
            c.I >= 2,
            "One infected neighbour can infect"
        );
    }

    // 11. New infection starts with counter zero.
    {
        Parameters p;
        p.N = 3;

        Grid current = makeGrid(3);
        Grid next = makeGrid(3);

        current[0].state = State::I;

        simulateDay(current, next, p, 0, 1.0);

        check(
            next[1].state == State::I &&
            next[1].infectedDays == 0,
            "New infection counter starts at zero"
        );
    }

    // 12. Infected counter increments.
    {
        Parameters p;
        p.N = 3;
        p.infectiousDays = 7;

        Grid current = makeGrid(3);
        Grid next = makeGrid(3);

        current[4] = {State::I, 2};

        simulateDay(current, next, p, 0, 0.0);

        check(
            next[4].state == State::I &&
            next[4].infectedDays == 3,
            "Infection counter increments"
        );
    }

    // 13. Recovery when mortality is zero.
    {
        Parameters p;
        p.N = 3;
        p.infectiousDays = 1;
        p.mortality = 0.0;

        Grid current = makeGrid(3);
        Grid next = makeGrid(3);

        current[4] = {State::I, 0};

        Counts c = simulateDay(
            current, next, p, 0, 0.0
        );

        check(
            next[4].state == State::R &&
            c.R == 1,
            "Infected person recovers at mortality zero"
        );
    }

    // 14. Death when mortality is one.
    {
        Parameters p;
        p.N = 3;
        p.infectiousDays = 1;
        p.mortality = 1.0;

        Grid current = makeGrid(3);
        Grid next = makeGrid(3);

        current[4] = {State::I, 0};

        Counts c = simulateDay(
            current, next, p, 0, 0.0
        );

        check(
            next[4].state == State::D &&
            c.D == 1,
            "Infected person dies at mortality one"
        );
    }

    // 15. Dead people remain dead.
    {
        Parameters p;
        p.N = 2;

        Grid current = makeGrid(2);
        Grid next = makeGrid(2);

        current[0].state = State::D;

        simulateDay(current, next, p, 0, 0.0);

        check(
            next[0].state == State::D,
            "Dead state remains unchanged"
        );
    }

    // 16. Vaccinated people remain vaccinated.
    {
        Parameters p;
        p.N = 2;

        Grid current = makeGrid(2);
        Grid next = makeGrid(2);

        current[0].state = State::V;

        simulateDay(current, next, p, 0, 0.0);

        check(
            next[0].state == State::V,
            "Vaccinated state remains unchanged"
        );
    }

    // 17. Recovered people remain recovered.
    {
        Parameters p;
        p.N = 2;

        Grid current = makeGrid(2);
        Grid next = makeGrid(2);

        current[0].state = State::R;

        simulateDay(current, next, p, 0, 0.0);

        check(
            next[0].state == State::R,
            "Recovered state remains unchanged"
        );
    }

    // 18. Population conservation.
    {
        Parameters p;
        p.N = 10;
        p.initialInfected = 10;

        Grid current = initializePopulation(p);
        Grid next(current.size());

        Counts c = simulateDay(
            current, next, p, 0, 0.08
        );

        check(
            validPopulationCounts(c, 100),
            "Population remains conserved after one day"
        );
    }

    // 19. Current grid is not modified.
    {
        Parameters p;
        p.N = 3;

        Grid current = makeGrid(3);
        Grid next = makeGrid(3);

        current[0].state = State::I;

        simulateDay(current, next, p, 0, 1.0);

        check(
            current[0].state == State::I &&
            current[1].state == State::S,
            "Current grid remains unchanged"
        );
    }

    // 20. Effective beta with masks.
    {
        Parameters p;
        p.beta = 0.08;
        p.maskFactor = 0.5;

        check(
            std::abs(calculateBetaEff(p, false) - 0.04)
                < 1e-12,
            "Mask intervention"
        );
    }

    // 21. Effective beta with lockdown.
    {
        Parameters p;
        p.beta = 0.08;
        p.maskFactor = 1.0;
        p.lockdownFactor = 0.3;

        check(
            std::abs(calculateBetaEff(p, true) - 0.024)
                < 1e-12,
            "Lockdown intervention"
        );
    }

    // 22. Both masks and lockdown.
    {
        Parameters p;
        p.beta = 0.08;
        p.maskFactor = 0.5;
        p.lockdownFactor = 0.3;

        check(
            std::abs(calculateBetaEff(p, true) - 0.012)
                < 1e-12,
            "Combined masks and lockdown"
        );
    }

    // 23. Lockdown activates strictly above threshold.
    {
        Parameters p;
        p.lockdownOn = 0.2;
        p.lockdownOff = 0.05;

        Counts c;
        c.I = 21;

        check(
            updateLockdown(false, c, 100, p),
            "Lockdown activates above threshold"
        );
    }

    // 24. Equality does not activate lockdown.
    {
        Parameters p;
        p.lockdownOn = 0.2;
        p.lockdownOff = 0.05;

        Counts c;
        c.I = 20;

        check(
            !updateLockdown(false, c, 100, p),
            "Lockdown does not activate at exact threshold"
        );
    }

    // 25. Lockdown lifts strictly below threshold.
    {
        Parameters p;
        p.lockdownOn = 0.2;
        p.lockdownOff = 0.05;

        Counts c;
        c.I = 4;

        check(
            !updateLockdown(true, c, 100, p),
            "Lockdown lifts below threshold"
        );
    }

    // 26. Equality does not lift lockdown.
    {
        Parameters p;
        p.lockdownOn = 0.2;
        p.lockdownOff = 0.05;

        Counts c;
        c.I = 5;

        check(
            updateLockdown(true, c, 100, p),
            "Lockdown remains active at exact off threshold"
        );
    }

    // 27. Invalid mortality.
    {
        Parameters p;
        p.N = 2;
        p.mortality = 1.5;

        Grid a = makeGrid(2);
        Grid b = makeGrid(2);

        checkThrows(
            [&]() { simulateDay(a, b, p, 0, 0.1); },
            "Invalid mortality rejected"
        );
    }

    // 28. Invalid beta.
    {
        Parameters p;
        p.N = 2;

        Grid a = makeGrid(2);
        Grid b = makeGrid(2);

        checkThrows(
            [&]() { simulateDay(a, b, p, 0, 1.5); },
            "Invalid effective beta rejected"
        );
    }

    // 29. Invalid infectious period.
    {
        Parameters p;
        p.N = 2;
        p.infectiousDays = 0;

        Grid a = makeGrid(2);
        Grid b = makeGrid(2);

        checkThrows(
            [&]() { simulateDay(a, b, p, 0, 0.1); },
            "Zero infectious period rejected"
        );
    }

    // 30. Invalid infection counter.
    {
        Parameters p;
        p.N = 2;
        p.infectiousDays = 7;

        Grid a = makeGrid(2);
        Grid b = makeGrid(2);

        a[0] = {State::I, 7};

        checkThrows(
            [&]() { simulateDay(a, b, p, 0, 0.1); },
            "Invalid infection counter rejected"
        );
    }

    // 31. Invalid lockdown configuration.
    {
        Parameters p;
        p.lockdownOn = 0.05;
        p.lockdownOff = 0.05;

        Counts c;

        checkThrows(
            [&]() { updateLockdown(false, c, 100, p); },
            "Invalid lockdown thresholds rejected"
        );
    }

    // 32. Zero total population for lockdown.
    {
        Parameters p;
        Counts c;

        checkThrows(
            [&]() { updateLockdown(false, c, 0, p); },
            "Zero population lockdown rejected"
        );
    }

    std::cout << "\n========== SIMULATION TEST SUMMARY ==========\n";
    std::cout << "Passed: " << passed << '\n';
    std::cout << "Failed: " << failed << '\n';

    return failed == 0 ? 0 : 1;
}
