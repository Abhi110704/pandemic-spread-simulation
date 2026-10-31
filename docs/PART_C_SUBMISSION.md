# Part C — Asynchronous Snapshots and Parameter Sweep

**Assignment:** CSE600 — Parallel and Asynchronous Simulation of Pandemic Spread

**Student:** Abhiyanshu Anand

**Roll Number:** MT26009

## C1 — Snapshot Output

Implemented:

- Periodic PPM snapshots at the configured interval.
- Blocking and asynchronous snapshot writing, with copied grid data for asynchronous writes.
- Bounded pending-write queue controlled by `Q`; wait for the oldest write at capacity.
- Drain outstanding writes before program completion.
- Snapshot failure collection and reporting.
- Configurable simulated I/O latency.

## C2 — Parameter Sweep

Implemented:

- Independent simulations across beta, vaccination, and seed combinations.
- Bounded asynchronous execution and completion-order result processing.
- Progress reporting and incremental CSV output.
- Peak infected fraction/day, total ever infected, deaths, and simulation duration metrics.
- Time limit stops new dispatch while active runs finish.
- Failed and not-started runs are reported.

## Validation

The C++ test suite covers snapshot creation, asynchronous copy safety, queue limits, write failures, sweep validation, result metrics, and deadline handling. Implementation and experiment evidence are included in source, tests, scripts, and results.

## Reproduction

Build with CMake, then run:

```powershell
ctest --test-dir build -C Release --output-on-failure
```

Use the CLI options documented in `README_MT26009.md` to run snapshot and parameter-sweep experiments.

## Synchronization and Correctness Rationale

- **Snapshot isolation:** An asynchronous snapshot receives a grid copy, so simulation updates cannot change data being written.
- **Bounded queue:** The main thread waits for the oldest pending write when the queue reaches `Q`; all outstanding writes are drained before exit.
- **Snapshot completion:** Futures synchronize completion. Write failures are collected and reported.
- **Sweep coordination:** A mutex protects shared completion results and active-run bookkeeping. A condition variable lets the coordinator wait for completed runs. Each simulation owns its state and parameters.
- **Deadline behavior:** Reaching the time limit stops new dispatch; active runs finish, and failed or unstarted runs are reported.
