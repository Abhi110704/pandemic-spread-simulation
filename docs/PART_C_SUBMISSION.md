# Part C — Asynchronous Snapshots and Parameter Sweep

**Assignment:** CSE600 — Parallel and Asynchronous Simulation of Pandemic Spread

**Student:** Abhiyanshu Anand

**Roll Number:** MT26009

## C1 — Snapshot Output

Implemented:

- Periodic PPM snapshots at the configured interval.
- Blocking snapshot writing.
- Asynchronous snapshot writing using copied grid data.
- Bounded pending-write queue controlled by `Q`.
- Waiting for the oldest pending write when the queue reaches capacity.
- Waiting for all outstanding writes before program completion.
- Snapshot write failure collection and reporting.
- Configurable simulated I/O latency.

## C2 — Parameter Sweep

Implemented:

- Independent simulations across beta, vaccination, and seed combinations.
- Bounded asynchronous execution.
- Completion-order result processing.
- Progress reporting and incremental CSV output.
- Peak infected fraction and peak day calculation.
- Total ever infected, deaths, and simulation duration metrics.
- Time-limit handling that stops dispatching new runs while allowing active runs to finish.
- Reporting of failed and not-started runs.

## Validation

The C++ test suite covers snapshot creation, asynchronous copy safety, queue limits, write failures, sweep validation, result metrics, and deadline handling.

The implementation and experiment evidence are included in the project source, tests, scripts, and results directories.

## Reproduction

Build the project using CMake. Run the relevant snapshot and sweep tests through CTest:

```powershell
ctest --test-dir build\Release --output-on-failure
Use the assignment CLI options documented in README_MT26009.md to run snapshot and parameter-sweep experiments.
