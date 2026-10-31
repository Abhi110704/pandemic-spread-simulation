# Part B — Parallel Simulation

**Assignment:** CSE600 — Parallel and Asynchronous Simulation of Pandemic Spread

**Student:** Abhiyanshu Anand

**Roll Number:** MT26009

## Implemented Features

- Thread-per-day parallel execution using row-strip partitioning.
- Persistent thread-pool execution with task submission and completion waiting.
- Three partitioning strategies: row strips, square blocks, and interleaved rows.
- Configurable thread and chunk counts.
- Deterministic random-number generation independent of thread count.
- Daily state counts and grid checksums.

## Correctness Validation

Parallel outputs were compared against the sequential reference for thread counts 1, 2, 3, 4, 7, 8, and 16; all three partitioning strategies; and multiple chunk counts.

Automated evidence is stored in `results/PartB_Automated/`. The C++ test suite also covers partition coverage, thread-per-day, and parallel-runner correctness.

## Reproduction

Build with CMake, then run:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\scripts\MT26009_test_partB_all.ps1
```

## Synchronization and Correctness Rationale

- **Disjoint writes:** Each parallel task owns a distinct region of the next grid. Tasks read only from the current grid and never write to another task's region.
- **Thread-per-day:** The main thread joins all workers before reducing counts or swapping grids. Joining acts as a completion barrier.
- **Persistent thread pool:** A mutex protects the task queue and shutdown state. Workers wait on a condition variable. Futures are awaited before swapping grids, ensuring all writes are complete.
- **Determinism:** Random values depend on seed, day, cell, and random stream—not worker identity or execution order. Thread count and partition strategy therefore do not alter results.
- **No per-cell locks:** Exclusive region ownership prevents conflicting cell writes. Counts are accumulated locally and combined after tasks finish.
