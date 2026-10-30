
/*
 * Author: Abhiyanshu Anand
 * Roll Number: MT26009
 * Project: CSE600 Assignment 3
 * Description: Declares grid checksum and CSV output functions.
 */

#ifndef MT26009_OUTPUT_HPP
#define MT26009_OUTPUT_HPP

#include "MT26009_runner.hpp"

#include <cstdint>
#include <string>

namespace mt26009 {

// Computes a deterministic checksum of every cell in the grid.
std::uint64_t checksumGrid(const Grid& grid);

// Writes all recorded daily results to a CSV file.
void writeDailyCsv(const std::string& filename,
                   const SimulationResult& result);

} // namespace mt26009

#endif // MT26009_OUTPUT_HPP
