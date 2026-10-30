
/*
 * Author: Abhiyanshu Anand
 * Roll Number: MT26009
 * Project: CSE600 Assignment 3
 * Description: Parallel simulation interface and grid distribution strategies.
 */

#ifndef MT26009_PARALLEL_HPP
#define MT26009_PARALLEL_HPP

#include "MT26009_model.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace mt26009 {

class ThreadPool;

// Available ways to distribute grid cells among worker tasks.
enum class DistributionStrategy {
    RowStrips,
    SquareBlocks,
    InterleavedRows
};

// Represents a rectangular section of the simulation grid.
// Start indices are inclusive; end indices are exclusive.
struct GridBlock {
    std::size_t rowStart;
    std::size_t rowEnd;
    std::size_t colStart;
    std::size_t colEnd;
};

// Runs one simulation day by creating and joining one std::thread per row strip.
Counts simulateDayThreadPerDay(
    const Grid& current, Grid& next, const Parameters& params,
    std::uint64_t day, double betaEff, int chunkCount
);

// Runs one simulation day using multiple threads.
Counts simulateDayParallel(
    const Grid& current,
    Grid& next,
    const Parameters& params,
    std::uint64_t day,
    double betaEff,
    int threadCount,
    int chunkCount,
    DistributionStrategy strategy
);

// Runs one day using an existing pool. The caller owns the pool and can
// reuse it across simulation days.
Counts simulateDayParallel(
    const Grid& current,
    Grid& next,
    const Parameters& params,
    std::uint64_t day,
    double betaEff,
    ThreadPool& pool,
    int chunkCount,
    DistributionStrategy strategy
);

// Creates exactly min(chunkCount, N*N) non-empty blocks.
// Every grid cell belongs to exactly one block.
std::vector<GridBlock> createSquareBlocks(
    int gridSize,
    int chunkCount
);

} // namespace mt26009

#endif // MT26009_PARALLEL_HPP
