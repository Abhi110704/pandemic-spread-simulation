
/*
 * Author: Abhiyanshu Anand
 * Roll Number: MT26009
 * Project: CSE600 Assignment 3
 * Description: Implements deterministic grid checksums and daily CSV output.
 */

#include "MT26009_output.hpp"
#include <filesystem>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <limits>
#include <stdexcept>

namespace mt26009 {
namespace {

constexpr std::uint64_t FNV_OFFSET_BASIS = 14695981039346656037ULL;
constexpr std::uint64_t FNV_PRIME = 1099511628211ULL;

void hashByte(std::uint64_t& hash, std::uint8_t byte) {
    hash ^= byte;
    hash *= FNV_PRIME;
}

void hashUint32(std::uint64_t& hash, std::uint32_t value) {
    for (unsigned int shift = 0; shift < 32; shift += 8) {
        hashByte(hash, static_cast<std::uint8_t>(value >> shift));
    }
}

void hashUint64(std::uint64_t& hash, std::uint64_t value) {
    for (unsigned int shift = 0; shift < 64; shift += 8) {
        hashByte(hash, static_cast<std::uint8_t>(value >> shift));
    }
}

} // namespace

std::uint64_t checksumGrid(const Grid& grid) {
    static_assert(sizeof(int) == sizeof(std::int32_t),
                  "Checksum requires a 32-bit int.");

    std::uint64_t hash = FNV_OFFSET_BASIS;

    hashUint64(hash, static_cast<std::uint64_t>(grid.size()));

    for (const Cell& cell : grid) {
        hashByte(hash, static_cast<std::uint8_t>(cell.state));

        // Preserve the bit pattern of the signed infection counter.
        hashUint32(hash, static_cast<std::uint32_t>(
                             static_cast<std::int32_t>(cell.infectedDays)));
    }

    return hash;
}

void writeDailyCsv(const std::string& filename,
                   const SimulationResult& result) {
    if (filename.empty()) {
        throw std::invalid_argument("CSV filename cannot be empty.");
    }

    const std::filesystem::path outputPath(filename);
    const std::filesystem::path parent = outputPath.parent_path();

    if (!parent.empty()) {
        std::filesystem::create_directories(parent);
    }

    std::ofstream file(filename, std::ios::out | std::ios::trunc);

    if (!file.is_open()) {
        throw std::runtime_error("Could not open CSV file: " + filename);
    }

    file << "day,S,I,R,V,D,beta eff,checksum\n";
    file << std::setprecision(17);

    for (const DailyResult& daily : result.dailyResults) {
        file << daily.day << ','
             << daily.counts.S << ','
             << daily.counts.I << ','
             << daily.counts.R << ','
             << daily.counts.V << ','
             << daily.counts.D << ','
             << daily.betaEffective << ','
             << daily.checksum << '\n';

        if (!file) {
            throw std::runtime_error("Failed while writing CSV file: " +
                                     filename);
        }
    }

    file.flush();

    if (!file) {
        throw std::runtime_error("Failed to finish CSV file: " + filename);
    }
}

} // namespace mt26009
