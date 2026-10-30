# Part B — Parallel Simulation

**Assignment:** CSE600 — Parallel and Asynchronous Simulation of Pandemic Spread

**Student:** Abhiyanshu Anand

**Roll Number:** MT26009

## Implemented Features

- Thread-per-day parallel execution using row-strip partitioning.
- Persistent thread-pool execution with task submission and completion waiting.
- Three partitioning strategies:
  - Row strips
  - Square blocks
  - Interleaved rows
- Configurable thread and chunk counts.
- Deterministic random-number generation independent of thread count.
- Daily state counts and grid checksums.

## Correctness Validation

Parallel outputs were compared against the sequential reference for:

- Thread counts: 1, 2, 3, 4, 7, 8, and 16.
- All three partitioning strategies.
- Multiple chunk counts.

The automated evidence is stored in `results/PartB_Automated/`.

The C++ test suite also includes partition coverage, thread-per-day, and parallel-runner correctness tests.

## Reproduction

Build the project using CMake and run:

```powershell
.\scripts\MT26009_test_partB_all.ps1
The script automates comparisons against the sequential reference.
