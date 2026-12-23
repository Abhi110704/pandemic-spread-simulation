# Pandemic Spread Simulation

**Language:** C++17
**Build system:** CMake
**Tested compiler:** MSVC / Visual Studio 2022

## About

A stochastic pandemic-spread simulation written in C++17. Individuals on an N x N grid move between susceptible, infected, recovered, vaccinated, and deceased states, with configurable transmission, infectious duration, mortality, vaccination, masks, and lockdown thresholds. Results are deterministic for a given seed, so sequential and parallel runs can be compared exactly.

**Key features:**
- Sequential simulation with daily CSV output and grid checksums
- Parallel execution with thread-per-day and persistent thread-pool modes
- Three work-distribution strategies: row strips, square blocks, and interleaved rows
- Blocking and asynchronous PPM snapshots with a bounded write queue
- Concurrent parameter sweeps across transmission, vaccination, and seed values
- Performance and epidemiological analysis with automated tests

## 1. Project Overview

This project implements a stochastic pandemic-spread simulation on an N × N grid. Each cell represents one individual.

The model includes five states: S (Susceptible), I (Infected), R (Recovered), V (Vaccinated), and D (Deceased).

The implementation supports sequential and parallel simulation, blocking and asynchronous PPM snapshots, concurrent parameter sweeps, performance experiments, and epidemiological analysis. Double-buffered grid updates and deterministic random-number generation allow results to be compared across execution strategies and thread counts.

## 2. Implementation

### Part A — Sequential Simulation

- Eight-neighbour infection model without boundary wraparound.
- Configurable transmission probability, infectious duration, and mortality.
- Vaccination, mask factor, and threshold-based lockdown.
- Deterministic random decisions based on seed, day, cell, and random stream.
- Daily CSV output containing population counts, effective transmission probability, and grid checksum.
- Natural termination when no infected individuals remain, with optional fixed-duration execution.

### Part B — Parallel Simulation

Two execution modes are implemented:

1. **Thread-per-day:** creates worker threads for row-strip tasks on each simulated day and joins them before swapping grids.
2. **Persistent thread pool:** creates a fixed set of workers and reuses them across simulation days.

Three work-distribution strategies are supported: `row-strips`, `square-blocks`, and `interleaved-rows`.

Worker and chunk counts are configurable. Parallel results are validated against sequential results using daily population counts, effective transmission probability, checksums, and final grid state.

Run the Part B validation scripts:

```powershell
.\scripts\test_parallel.ps1
.\scripts\test_partB_all.ps1
```

The automated validation covers thread counts 1, 2, 3, 4, 7, 8, and 16, with all three partition strategies.

### Part C — Asynchronous Operations

#### C1: PPM Snapshots

- Blocking and asynchronous snapshot writing.
- Grid copying before asynchronous writing.
- Configurable snapshot interval.
- Bounded pending-write queue.
- Waiting for the oldest pending write when the queue reaches its limit.
- Configurable artificial I/O latency.
- Final waiting for pending writes and reporting of write failures.

#### C2: Parameter Sweeps

- Concurrent independent simulations across beta, vaccination, and seed combinations.
- Configurable concurrency and per-simulation thread settings.
- Completion-order result processing.
- CSV output containing peak infection, peak day, total infected, deaths, and simulated days.
- Dispatch deadline: already-running simulations are allowed to finish; simulations not yet started are reported as missing.

**Completion order vs. submission order:** Results are consumed as soon as each asynchronous simulation finishes. This avoids head-of-line blocking: a slow early job does not delay reporting later jobs that have already completed, so progress reflects actual completed work. In submission-order handling, completed later jobs would need to wait in a buffer until every earlier submitted job had finished, which can delay progress and CSV updates. The order in which summaries are written does not change the independent simulation results.

### Part D — Performance Analysis

The benchmark harness covers:

- D1: Strong scaling.
- D2: Weak scaling.
- D3: Chunk count, partition strategy, and execution-mode crossover.
- D4: Parallelism across independent runs versus parallelism within a run.
- D5: Blocking and asynchronous snapshot I/O.

The analysis includes repeated measurements, medians, variability, speedup, efficiency, Karp–Flatt analysis, and relevant scaling interpretations.

Detailed methodology, graphs, and verified benchmark data:

- `results/PartD/Analysis/PartD_Analysis.md`
- `results/PartD/Verified_Experiments/`

Run an experiment using:

```powershell
.\scripts\run_partD.ps1 -Experiment D1
```

Supported selections are `D1`, `D2`, `D3`, `D4`, `D5`, and `ALL`.

### Part E — Epidemiological Analysis

The experiments examine natural epidemic extinction, transmission probability, vaccination fraction, population progression, and comparison with a standard homogeneous SIR model.

The main report is:

`results/PartE/Analysis/PartE_Analysis.md`

Supporting evidence is stored in:

- `results/PartE/Verified_Natural_Extinction/`
- `results/PartE/Threshold_Experiment_20261031_013547/`

The verified natural-extinction experiment contains 70 runs across seven settings and ten seeds per setting. The combined threshold analysis contains 110 records across eleven groups. Forty records reuse runs from the natural-extinction experiment; they are not additional independent simulations. Across the two experiment sets, there are 140 unique runs.

The SIR comparison uses a fitted transmission parameter. It compares two different modelling approaches; the spatial grid and homogeneous SIR model are not expected to produce identical trajectories.

## AI Tool Usage

This project used ChatGPT as an auxiliary development and documentation aid. The disclosure, scope of assistance, representative prompts, and human verification responsibilities are documented in [`docs/AI_USAGE.md`](docs/AI_USAGE.md).

## 3. Project Structure

```text
pandemic-spread-simulation/
├── CMakeLists.txt
├── README_.md
├── .gitignore
├── docs/
│   ├── AI_USAGE.md
│   └── pandemic_simulation_Specification.pdf
├── include/
├── src/
├── tests/
├── scripts/
└── results/
    ├── PartB_Automated/
    ├── PartD/
    │   ├── Analysis/
    │   └── Verified_Experiments/
    └── PartE/
        ├── Analysis/
        ├── Verified_Natural_Extinction/
        └── Threshold_Experiment_20261031_013547/
```

All C++ source, header, test, and script files use the `` prefix.

## 4. Build and Test

### Windows — Visual Studio / MSVC

Run from the project root:

```powershell
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Main executable: `build/Release/pandemic_simulation.exe`

### Linux — GCC

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
```

## 5. Command-Line Usage

Display all available options:

```powershell
.\build\Release\pandemic_simulation.exe --help
```

### Sequential execution

```powershell
.\build\Release\pandemic_simulation.exe `
  --N 100 --days 30 --infected 20 --seed 42 `
  --fixed-days --output results\sequential.csv
```

### Persistent thread pool

```powershell
.\build\Release\pandemic_simulation.exe `
  --N 100 --days 30 --infected 20 --seed 42 `
  --parallel --threads 4 --chunks 12 `
  --strategy square-blocks --fixed-days `
  --output results\parallel.csv
```

### Thread-per-day

```powershell
.\build\Release\pandemic_simulation.exe `
  --N 50 --days 20 --infected 10 --seed 42 `
  --chunks 7 --thread-per-day --fixed-days `
  --output results\thread_per_day.csv
```

### Parameter sweep

```powershell
.\build\Release\pandemic_simulation.exe `
  --N 100 --days 200 --infected 10 --seed 42 `
  --sweep --sweep-beta 0.04,0.08,0.12 `
  --sweep-vaccinated 0,0.3 --sweep-seeds 3 `
  --sweep-concurrency 2 --sweep-output results\sweep.csv
```

### Main command-line options

| Option | Description |
|---|---|
| `--N` | Grid dimension |
| `--days` | Maximum simulation days |
| `--beta` | Transmission probability |
| `--infectious` | Infectious duration |
| `--infected` | Initial infected population |
| `--vaccinated` | Vaccinated fraction |
| `--mortality` | Mortality probability |
| `--mask` | Mask factor |
| `--lockdown` | Lockdown multiplier |
| `--lockdown-on` | Lockdown activation threshold |
| `--lockdown-off` | Lockdown deactivation threshold |
| `--seed` | Random seed |
| `--threads` | Worker thread count |
| `--chunks` | Work chunks per day |
| `--parallel` | Use persistent thread pool |
| `--thread-per-day` | Create fresh row-strip threads each day |
| `--strategy` | `row-strips`, `square-blocks`, or `interleaved-rows` |
| `--output` | Daily CSV output path |
| `--fixed-days` | Run exactly the configured maximum days |
| `--sweep` | Run parameter sweep |
| `--sweep-time-limit` | Stop dispatching new sweep jobs after the specified time |

Important constraints:

- Beta, vaccination, and mortality values must be in [0,1].
- Mask factor must be in (0,1].
- Lockdown factor must be in [0,1].
- Lockdown thresholds must satisfy:

\[
0 \leq \theta_{\mathrm{off}} < \theta_{\mathrm{on}} \leq 1
\]

- `--parallel` and `--thread-per-day` are mutually exclusive.

For the complete list of options and defaults, use `--help`.

## 6. Automated Tests

The CMake test suite contains eleven test executables covering deterministic random-number generation, model transitions and validation, sequential simulation, simulation runner, CSV output and checksums, parallel equivalence, partition coverage, multi-day parallel runner, thread-per-day execution, blocking/asynchronous snapshots including failure handling, and parameter sweep validation and metrics.

Run all tests with:

```powershell
ctest --test-dir build -C Release --output-on-failure
```

## 7. Reproducibility and Performance Methodology

The simulation uses deterministic random decisions derived from the seed, day, cell, and random stream. This makes results independent of thread scheduling and supports exact sequential/parallel comparisons.

Performance experiments use repeated measurements and report medians and variability. The Part D report documents the tested hardware, compiler, benchmark configurations, timing methodology, and limitations.

Performance measurements are machine-specific and should not be interpreted as universal hardware performance guarantees.

## 8. Limitations and Interpretation

- The simulation is a stochastic spatial grid model, not a clinical forecasting tool.
- The SIR comparison uses homogeneous mixing, while the grid model uses local eight-neighbour interactions.
- Threshold estimates depend on selected parameter values, finite grid size, and random seeds.
- Ten seeds per setting provide an experimental estimate, not proof of a universal epidemiological threshold.
- Benchmark results depend on hardware, operating-system scheduling, compiler, and background workload.
- The sweep time limit controls dispatch of new jobs; it does not forcibly terminate simulations already running.

