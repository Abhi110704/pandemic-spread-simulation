
/*
 * Author: Abhiyanshu Anand
 * Roll Number: MT26009
 * Project: CSE600 Assignment 3
 * Description: Tests deterministic checksums and CSV output.
 */

#include "MT26009_output.hpp"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

using namespace mt26009;

namespace {

int passed = 0;
int failed = 0;

void check(bool condition, const std::string& name) {
    if (condition) {
        ++passed;
        std::cout << "[PASS] " << name << '\n';
    } else {
        ++failed;
        std::cout << "[FAIL] " << name << '\n';
    }
}

void testIdenticalGridChecksum() {
    Grid first(4);
    Grid second(4);

    check(checksumGrid(first) == checksumGrid(second),
          "Identical grids produce identical checksums");
}

void testStateChangeChecksum() {
    Grid first(4);
    Grid second(4);

    second[0].state = State::I;

    check(checksumGrid(first) != checksumGrid(second),
          "Changing a cell state changes the checksum");
}

void testCounterChangeChecksum() {
    Grid first(4);
    Grid second(4);

    second[0].infectedDays = 2;

    check(checksumGrid(first) != checksumGrid(second),
          "Changing infection counter changes the checksum");
}

void testCsvOutput() {
    const std::string filename = "MT26009_test_output.csv";

    SimulationResult result;

    DailyResult day0;
    day0.day = 0;
    day0.counts = {90, 10, 0, 0, 0};
    day0.betaEffective = 0.08;
    day0.checksum = 12345;

    DailyResult day1;
    day1.day = 1;
    day1.counts = {85, 15, 0, 0, 0};
    day1.betaEffective = 0.08;
    day1.checksum = 67890;

    result.dailyResults = {day0, day1};

    writeDailyCsv(filename, result);

    std::ifstream file(filename);
    std::string header;
    std::string firstRow;
    std::string secondRow;
    std::string extraRow;

    std::getline(file, header);
    std::getline(file, firstRow);
    std::getline(file, secondRow);
    std::getline(file, extraRow);

    check(header == "day,S,I,R,V,D,beta eff,checksum",
          "CSV header matches required columns");

    check(firstRow.find("0,90,10,0,0,0,") == 0 &&
          firstRow.find(",12345") != std::string::npos,
          "CSV writes Day 0 data correctly");

    check(secondRow.find("1,85,15,0,0,0,") == 0 &&
          secondRow.find(",67890") != std::string::npos,
          "CSV writes Day 1 data correctly");

    check(extraRow.empty(),
          "CSV contains exactly one row per recorded day");

    file.close();
    std::filesystem::remove(filename);
}

void testInvalidCsvPath() {
    SimulationResult result;
    bool exceptionThrown = false;

    try {
        writeDailyCsv("", result);
    } catch (const std::exception&) {
        exceptionThrown = true;
    }

    check(exceptionThrown, "Empty CSV path is rejected");
}

} // namespace

int main() {
    testIdenticalGridChecksum();
    testStateChangeChecksum();
    testCounterChangeChecksum();
    testCsvOutput();
    testInvalidCsvPath();

    std::cout << "\nOutput tests: " << passed
              << " passed, " << failed << " failed.\n";

    return failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
