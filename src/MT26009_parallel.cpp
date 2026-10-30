
/*
 * Author: Abhiyanshu Anand
 * Roll Number: MT26009
 * Project: CSE600 Assignment 3
 * Description: Parallel daily simulation using a thread pool
 *              and three grid distribution strategies.
 */

#include "MT26009_parallel.hpp"
#include "MT26009_simulation.hpp"
#include "MT26009_random.hpp"
#include "MT26009_thread_pool.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <future>
#include <stdexcept>
#include <thread>
#include <vector>

namespace mt26009 {
namespace {

// ---------------------------------------------------------
// Validate parallel simulation inputs.
// ---------------------------------------------------------
void validateParallelInputs(
    const Grid& current,
    const Grid& next,
    const Parameters& params,
    double betaEff,
    int threadCount,
    int chunkCount
) {
    const std::size_t total = populationSize(params.N);

    if (current.size() != total || next.size() != total) {
        throw std::invalid_argument(
            "Grid dimensions do not match N."
        );
    }

    if (&current == &next) {
        throw std::invalid_argument(
            "Current and next grids cannot alias."
        );
    }

    if (threadCount <= 0 || chunkCount <= 0) {
        throw std::invalid_argument(
            "Thread count and chunk count must be positive."
        );
    }

    if (params.infectiousDays <= 0) {
        throw std::invalid_argument(
            "Infectious duration must be positive."
        );
    }

    if (!std::isfinite(params.mortality) ||
        params.mortality < 0.0 ||
        params.mortality > 1.0 ||
        !std::isfinite(betaEff) ||
        betaEff < 0.0 ||
        betaEff > 1.0) {

        throw std::invalid_argument(
            "Invalid simulation probabilities."
        );
    }
}

// ---------------------------------------------------------
// Process one cell using the same rules as the sequential
// simulation.
// ---------------------------------------------------------
void processCell(
    const Grid& current,
    Grid& next,
    const Parameters& params,
    std::uint64_t day,
    const double infectionProbability[9],
    std::size_t row,
    std::size_t col
) {
    const std::size_t N =
        static_cast<std::size_t>(params.N);

    const std::size_t id = row * N + col;

    const Cell& person = current[id];
    Cell& updated = next[id];

    switch (person.state) {

        // Susceptible person.
        case State::S: {
            const int k = countInfectedNeighbours(
                current,
                row,
                col,
                N
            );

            const double randomValue =
                rand01(params.seed, day, id, 0);

            if (randomValue < infectionProbability[k]) {
                updated.state = State::I;
                updated.infectedDays = 0;
            } else {
                updated = person;
            }

            break;
        }

        // Infected person.
        case State::I: {
            if (person.infectedDays < 0 ||
                person.infectedDays >= params.infectiousDays) {

                throw std::invalid_argument(
                    "Invalid infectedDays counter."
                );
            }

            const int newCounter =
                person.infectedDays + 1;

            if (newCounter == params.infectiousDays) {

                const double deathRandom =
                    rand01(params.seed, day, id, 1);

                updated.state =
                    deathRandom < params.mortality
                        ? State::D
                        : State::R;

                updated.infectedDays = 0;

            } else {

                updated.state = State::I;
                updated.infectedDays = newCounter;
            }

            break;
        }

        // These states do not change.
        case State::R:
        case State::V:
        case State::D: {
            updated = person;
            break;
        }

        default:
            throw std::invalid_argument(
                "Invalid cell state."
            );
    }
}

} // namespace

// ---------------------------------------------------------
// Create square-like rectangular blocks.
//
// The algorithm starts with the entire grid as one block.
// It repeatedly splits the largest available block along
// its longer dimension until the requested number of blocks
// is reached.
// ---------------------------------------------------------
std::vector<GridBlock> createSquareBlocks(
    int gridSize,
    int chunkCount
) {
    if (gridSize <= 0 || chunkCount <= 0) {
        throw std::invalid_argument(
            "Grid size and chunk count must be positive."
        );
    }

    const std::size_t N =
        static_cast<std::size_t>(gridSize);

    // Also validates grid-size multiplication.
    const std::size_t total = populationSize(gridSize);

    const std::size_t requestedBlocks =
        std::min(
            static_cast<std::size_t>(chunkCount),
            total
        );

    // Initially, the entire grid is one block.
    std::vector<GridBlock> blocks = {
        {0, N, 0, N}
    };

    while (blocks.size() < requestedBlocks) {

        std::size_t selectedIndex = blocks.size();
        std::size_t largestArea = 0;

        // Find the largest block that can still be split.
        for (std::size_t i = 0; i < blocks.size(); ++i) {

            const GridBlock& block = blocks[i];

            const std::size_t height =
                block.rowEnd - block.rowStart;

            const std::size_t width =
                block.colEnd - block.colStart;

            if (height <= 1 && width <= 1) {
                continue;
            }

            const std::size_t area = height * width;

            if (selectedIndex == blocks.size() ||
                area > largestArea) {

                largestArea = area;
                selectedIndex = i;
            }
        }

        if (selectedIndex == blocks.size()) {
            throw std::logic_error(
                "Unable to create requested grid blocks."
            );
        }

        const GridBlock original =
            blocks[selectedIndex];

        const std::size_t height =
            original.rowEnd - original.rowStart;

        const std::size_t width =
            original.colEnd - original.colStart;

        GridBlock first = original;
        GridBlock second = original;

        // Split along the longer dimension.
        if (height >= width && height > 1) {

            const std::size_t middle =
                original.rowStart + height / 2;

            first.rowEnd = middle;
            second.rowStart = middle;

        } else {

            const std::size_t middle =
                original.colStart + width / 2;

            first.colEnd = middle;
            second.colStart = middle;
        }

        // Replace the original block with two smaller blocks.
        blocks[selectedIndex] = first;
        blocks.push_back(second);
    }

    return blocks;
}


// ---------------------------------------------------------
// Thread-per-day implementation required by Part B.
// Creates one fresh std::thread for each non-empty row strip.
// All threads are joined before the caller can swap grids.
// ---------------------------------------------------------
Counts simulateDayThreadPerDay(
    const Grid& current,
    Grid& next,
    const Parameters& params,
    std::uint64_t day,
    double betaEff,
    int chunkCount
) {
    validateParallelInputs(current, next, params, betaEff, 1, chunkCount);
    const std::size_t N = static_cast<std::size_t>(params.N);
    const std::size_t stripCount =
        std::min(static_cast<std::size_t>(chunkCount), N);

    double infectionProbability[9];
    for (int k = 0; k <= 8; ++k) {
        infectionProbability[k] = 1.0 - std::pow(1.0 - betaEff, k);
    }

    std::vector<std::thread> workers;
    workers.reserve(stripCount);
    const std::size_t baseRows = N / stripCount;
    const std::size_t extraRows = N % stripCount;
    std::size_t firstRow = 0;

    try {
        for (std::size_t strip = 0; strip < stripCount; ++strip) {
            const std::size_t rowCount = baseRows + (strip < extraRows ? 1 : 0);
            const std::size_t begin = firstRow;
            const std::size_t end = begin + rowCount;
            firstRow = end;

            workers.emplace_back([&, begin, end]() {
                for (std::size_t row = begin; row < end; ++row) {
                    for (std::size_t col = 0; col < N; ++col) {
                        processCell(current, next, params, day,
                                    infectionProbability, row, col);
                    }
                }
            });
        }
    } catch (...) {
        for (auto& worker : workers) {
            if (worker.joinable()) worker.join();
        }
        throw;
    }

    for (auto& worker : workers) {
        worker.join();
    }
    return countPopulation(next);
}

// ---------------------------------------------------------
// Run one parallel simulation day.
// ---------------------------------------------------------
Counts simulateDayParallel(
    const Grid& current,
    Grid& next,
    const Parameters& params,
    std::uint64_t day,
    double betaEff,
    ThreadPool& pool,
    int chunkCount,
    DistributionStrategy strategy
) {
    validateParallelInputs(
        current,
        next,
        params,
        betaEff,
        static_cast<int>(pool.size()),
        chunkCount
    );

    const std::size_t N =
        static_cast<std::size_t>(params.N);

    // Precompute infection probabilities once per day.
    double infectionProbability[9];

    for (int k = 0; k <= 8; ++k) {
        infectionProbability[k] =
            1.0 - std::pow(1.0 - betaEff, k);
    }

    // Process a group of rows.
    // The stride supports interleaved row distribution.
    auto processRows = [&](
        std::size_t start,
        std::size_t end,
        std::size_t stride
    ) {
        for (std::size_t row = start;
             row < end;
             row += stride) {

            for (std::size_t col = 0;
                 col < N;
                 ++col) {

                processCell(
                    current,
                    next,
                    params,
                    day,
                    infectionProbability,
                    row,
                    col
                );
            }
        }
    };

    std::vector<std::future<void>> tasks;

    // -----------------------------------------------------
    // Strategy 1: Row strips
    // -----------------------------------------------------
    if (strategy == DistributionStrategy::RowStrips) {

        const std::size_t chunks =
            std::min(
                static_cast<std::size_t>(chunkCount),
                N
            );

        const std::size_t rowsPerChunk =
            (N + chunks - 1) / chunks;

        const std::size_t taskCount =
            (N + rowsPerChunk - 1) / rowsPerChunk;

        tasks.reserve(taskCount);

        for (std::size_t chunk = 0;
             chunk < taskCount;
             ++chunk) {

            const std::size_t start =
                chunk * rowsPerChunk;

            const std::size_t end =
                std::min(N, start + rowsPerChunk);

            tasks.push_back(
                pool.submit(
                    [&, start, end]() {
                        processRows(start, end, 1);
                    }
                )
            );
        }

        // Wait for all row-strip tasks.
        for (auto& task : tasks) {
            task.get();
        }
    }

    // -----------------------------------------------------
    // Strategy 2: Interleaved rows
    // -----------------------------------------------------
    else if (
        strategy == DistributionStrategy::InterleavedRows
    ) {

        const std::size_t chunks =
            std::min(
                static_cast<std::size_t>(chunkCount),
                N
            );

        tasks.reserve(chunks);

        for (std::size_t chunk = 0;
             chunk < chunks;
             ++chunk) {

            tasks.push_back(
                pool.submit(
                    [&, chunk, chunks]() {
                        processRows(chunk, N, chunks);
                    }
                )
            );
        }

        // Wait for all interleaved-row tasks.
        for (auto& task : tasks) {
            task.get();
        }
    }

    // -----------------------------------------------------
    // Strategy 3: Square blocks
    // -----------------------------------------------------
    else if (
        strategy == DistributionStrategy::SquareBlocks
    ) {

        // Use the standalone partition generator.
        const std::vector<GridBlock> blocks =
            createSquareBlocks(params.N, chunkCount);

        tasks.reserve(blocks.size());

        // Submit one task for each block.
        for (const GridBlock& block : blocks) {

            tasks.push_back(
                pool.submit(
                    [&, block]() {

                        for (std::size_t row = block.rowStart;
                             row < block.rowEnd;
                             ++row) {

                            for (std::size_t col = block.colStart;
                                 col < block.colEnd;
                                 ++col) {

                                processCell(
                                    current,
                                    next,
                                    params,
                                    day,
                                    infectionProbability,
                                    row,
                                    col
                                );
                            }
                        }
                    }
                )
            );
        }

        // Wait for all square-block tasks.
        for (auto& task : tasks) {
            task.get();
        }
    }

    else {
        throw std::invalid_argument(
            "Unknown distribution strategy."
        );
    }

    // All cells have been processed.
    return countPopulation(next);
}

// Compatibility wrapper: creates a temporary pool for one-day callers.
// Multi-day simulations should use the overload that accepts ThreadPool&.
Counts simulateDayParallel(
    const Grid& current,
    Grid& next,
    const Parameters& params,
    std::uint64_t day,
    double betaEff,
    int threadCount,
    int chunkCount,
    DistributionStrategy strategy
) {
    if (threadCount <= 0) {
        throw std::invalid_argument("Thread count must be positive.");
    }

    ThreadPool pool(static_cast<std::size_t>(threadCount));
    return simulateDayParallel(
        current, next, params, day, betaEff,
        pool, chunkCount, strategy
    );
}

} // namespace mt26009
