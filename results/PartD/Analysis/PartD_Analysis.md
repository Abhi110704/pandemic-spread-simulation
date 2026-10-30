# Part D — Performance Analysis

## 1. Experimental Environment

- CPU: AMD Ryzen 7 5800H with Radeon Graphics
- Physical cores: 8
- Logical cores: 16
- RAM: 23.34 GB
- Operating system: Microsoft Windows 11 Home Single Language
- Compiler: MSVC (CMake / Visual Studio)
- Build configuration: Release
- Windows CIM reported cache: L1 512 KB, L2 4096 KB, L3 16384 KB.
- Repetitions: 5 per configuration.
- Primary comparison statistic: median execution time.

## 2. Timing Methodology

D1, D2 and D3 report SimulationLoop measurements.
D4 and D5 report WallClock measurements.

These two measurement types are analyzed separately. Their absolute values must not be treated as directly interchangeable.

All five raw measurements per configuration are retained in the verified archives. The median is used to reduce sensitivity to individual noisy observations.

## 3. D1 — Strong Scaling

- Fastest measured configuration: T=16.
- Median time: 25.3161 seconds.
- Effective Karp-Flatt serial fraction used for the illustrative Amdahl curve: 0.310117.

| Threads | MedianSeconds | Speedup | EfficiencyPercent | KarpFlattSerialFraction | AmdahlPredictedSpeedup |
| ------- | ------------- | ------- | ----------------- | ----------------------- | ---------------------- |
| 1.0000  | 70.6192       | 1.0000  | 100.0000          | —                       | 1.0000                 |
| 2.0000  | 46.2166       | 1.5280  | 76.4003           | 0.3089                  | 1.5266                 |
| 4.0000  | 32.9115       | 2.1457  | 53.6433           | 0.2881                  | 2.0722                 |
| 8.0000  | 27.9901       | 2.5230  | 31.5376           | 0.3101                  | 2.5230                 |
| 16.0000 | 25.3161       | 2.7895  | 17.4344           | 0.3157                  | 2.8310                 |
| 32.0000 | 25.4315       | 2.7768  | 8.6776            | 0.3395                  | 3.0150                 |

### Interpretation

Speedup is calculated as the T=1 median divided by the median for the selected thread count. Parallel efficiency is speedup divided by the thread count.

The Karp-Flatt metric estimates an effective serial fraction from observed speedup. It can include synchronization, scheduling, memory and other parallel overheads; it is not necessarily the literal fraction of serial source code.

The Amdahl curve uses the median Karp-Flatt estimate as a fixed effective fraction. It is an illustrative model, not an independent measurement.

The T=1 raw measurements include a large outlier. It is retained rather than deleted; the median is used as the baseline.

## 4. D2 — Weak Scaling

| Threads | GridN     | CellsPerThread | MedianSeconds | EfficiencyPercent | GustafsonScaledSpeedup | EffectiveSerialFraction |
| ------- | --------- | -------------- | ------------- | ----------------- | ---------------------- | ----------------------- |
| 1.0000  | 1000.0000 | 1000000.0000   | 4.4221        | 100.0000          | 1.0000                 | 0.0000                  |
| 2.0000  | 1414.0000 | 999698.0000    | 6.1346        | 72.0848           | 1.4417                 | 0.5583                  |
| 4.0000  | 2000.0000 | 1000000.0000   | 8.2307        | 53.7276           | 2.1491                 | 0.6170                  |
| 8.0000  | 2828.0000 | 999698.0000    | 14.1140       | 31.3316           | 2.5065                 | 0.7848                  |

### Interpretation

The grid dimensions increase with thread count so that the approximate number of cells per thread remains near one million.

Weak-scaling efficiency is calculated as the T=1 median time divided by the time at the selected thread count.

Gustafson scaled speedup is calculated as p multiplied by the measured weak-scaling efficiency. The effective serial fraction is inferred from that scaled speedup.

This inferred fraction includes all observed overheads and should not be interpreted as a pure algorithmic serial fraction.

## 5. D3 — Chunking and Execution Modes

### Best chunk/partition configurations

| Configuration                  | MedianSeconds |
| ------------------------------ | ------------- |
| N1000_T8_C64_row-strips        | 1.7629        |
| N1000_T8_C128_row-strips       | 1.7717        |
| N1000_T8_C128_interleaved-rows | 1.7759        |
| N1000_T8_C128_square-blocks    | 1.7798        |
| N1000_T8_C64_interleaved-rows  | 1.7808        |

### Execution-mode crossover

| Configuration           | MedianSeconds |
| ----------------------- | ------------- |
| N50_sequential_T8       | 0.0102        |
| N50_thread-per-day_T8   | 0.3024        |
| N50_thread-pool_T8      | 0.0148        |
| N100_sequential_T8      | 0.0415        |
| N100_thread-per-day_T8  | 0.3130        |
| N100_thread-pool_T8     | 0.0253        |
| N250_sequential_T8      | 0.2642        |
| N250_thread-per-day_T8  | 0.3776        |
| N250_thread-pool_T8     | 0.1228        |
| N500_sequential_T8      | 1.0395        |
| N500_thread-per-day_T8  | 0.6515        |
| N500_thread-pool_T8     | 0.4651        |
| N1000_sequential_T8     | 4.3935        |
| N1000_thread-per-day_T8 | 1.8541        |
| N1000_thread-pool_T8    | 1.8099        |

### Interpretation

Chunk size and partition strategy influence task scheduling and load distribution. Too few chunks can limit parallel work, while too many chunks can increase scheduling overhead.

Thread creation and synchronization can dominate small grids. The measured crossover is specific to this implementation and hardware environment.

## 6. D4 — Within-run vs Across-run Parallelism

| Configuration | Runs | ThreadsPerRun | TotalWorkers | MedianSeconds | RunsPerSecond |
| ------------- | ---- | ------------- | ------------ | ------------- | ------------- |
| R1_T8_P8      | 1    | 8             | 8            | 58.0544       | 0.5512        |
| R2_T4_P8      | 2    | 4             | 8            | 37.8612       | 0.8452        |
| R4_T2_P8      | 4    | 2             | 8            | 29.8173       | 1.0732        |
| R8_T1_P8      | 8    | 1             | 8            | 25.2104       | 1.2693        |

### Interpretation

This experiment executes 32 independent simulations. Runs per second is calculated as 32 divided by the batch wall-clock time.

A higher number of independent concurrent runs can improve batch throughput when simulations do not need to share state. The best allocation depends on the relative costs of parallelizing one simulation and scheduling multiple simulations.

## 7. D5 — Snapshot I/O

- No-snapshot baseline: 4.4235 seconds.

| Configuration       | MedianSeconds | OverNoSnapshotSeconds | SlowdownVsNoSnapshots |
| ------------------- | ------------- | --------------------- | --------------------- |
| NoSnapshots         | 4.4235        | 0.0000                | 1.0000                |
| blocking_K5_lat0    | 5.8688        | 1.4453                | 1.3267                |
| async_K5_lat0_Q1    | 4.5370        | 0.1135                | 1.0257                |
| async_K5_lat0_Q2    | 4.5280        | 0.1045                | 1.0236                |
| async_K5_lat0_Q4    | 4.5150        | 0.0915                | 1.0207                |
| blocking_K5_lat50   | 8.1721        | 3.7486                | 1.8474                |
| async_K5_lat50_Q1   | 4.5833        | 0.1598                | 1.0361                |
| async_K5_lat50_Q2   | 4.5922        | 0.1687                | 1.0381                |
| async_K5_lat50_Q4   | 4.5824        | 0.1590                | 1.0359                |
| blocking_K5_lat100  | 10.1255       | 5.7020                | 2.2890                |
| async_K5_lat100_Q1  | 5.7704        | 1.3469                | 1.3045                |
| async_K5_lat100_Q2  | 4.6315        | 0.2080                | 1.0470                |
| async_K5_lat100_Q4  | 4.6360        | 0.2125                | 1.0480                |
| blocking_K5_lat250  | 16.2166       | 11.7931               | 3.6660                |
| async_K5_lat250_Q1  | 12.0001       | 7.5766                | 2.7128                |
| async_K5_lat250_Q2  | 6.1838        | 1.7603                | 1.3980                |
| async_K5_lat250_Q4  | 4.7389        | 0.3154                | 1.0713                |
| blocking_K20_lat0   | 4.7243        | 0.3008                | 1.0680                |
| async_K20_lat0_Q1   | 4.4213        | -0.0022               | 0.9995                |
| async_K20_lat0_Q2   | 4.4228        | -0.0007               | 0.9998                |
| async_K20_lat0_Q4   | 10.8528       | 6.4293                | 2.4534                |
| blocking_K20_lat50  | 12.6865       | 8.2630                | 2.8680                |
| async_K20_lat50_Q1  | 10.7791       | 6.3556                | 2.4368                |
| async_K20_lat50_Q2  | 10.7069       | 6.2834                | 2.4205                |
| async_K20_lat50_Q4  | 10.6883       | 6.2648                | 2.4163                |
| blocking_K20_lat100 | 12.4870       | 8.0635                | 2.8229                |
| async_K20_lat100_Q1 | 10.7866       | 6.3632                | 2.4385                |
| async_K20_lat100_Q2 | 10.7815       | 6.3580                | 2.4373                |
| async_K20_lat100_Q4 | 10.8024       | 6.3789                | 2.4420                |
| blocking_K20_lat250 | 14.0280       | 9.6045                | 3.1712                |
| async_K20_lat250_Q1 | 11.0472       | 6.6237                | 2.4974                |
| async_K20_lat250_Q2 | 11.0965       | 6.6731                | 2.5085                |
| async_K20_lat250_Q4 | 11.0255       | 6.6020                | 2.4925                |

### D5 Timing Methodology and Variability

**Timing boundaries:** The D5 benchmark uses end-to-end wall-clock time measured externally by the PowerShell benchmark script. The timer starts before the executable launches and stops after it exits. The executable calls `SnapshotWriter::finish()` before exiting, so the measurement includes the completion of all pending asynchronous snapshot writes.

The internal `simulationLoopSeconds` measurement has a different boundary:
- Blocking snapshot writes are performed inside the simulation loop and are included.
- Asynchronous snapshot submission and any queue-pressure waiting are included.
- Asynchronous writes still pending when the simulation loop ends are excluded from this internal timing. They are completed by `SnapshotWriter::finish()` afterward.

Consequently, **D5 comparisons use WallClock measurements**, not `simulationLoopSeconds`. These measurements represent end-to-end execution time, including process startup, initialization, simulation, snapshot output, and final asynchronous draining. They are not a pure measurement of snapshot-writing time.

**Run-to-run variability:** At K=20 and zero artificial I/O latency, asynchronous Q2 had a median of 4.422807 seconds, standard deviation of 2.115012 seconds, and range of 4.419810–9.109127 seconds. Asynchronous Q4 had a median of 10.852772 seconds, standard deviation of 2.010553 seconds, and range of 7.801539–12.877250 seconds. These measurements show substantial variability. The slow repetitions are retained rather than discarded. Possible contributors include operating-system scheduling and filesystem contention; these causes have not been independently measured.

### Interpretation

Blocking writes make the simulation wait for snapshot output. Asynchronous writes allow writing to overlap with simulation, but copying the grid and managing pending futures still have costs.

Queue depth Q controls the maximum number of pending asynchronous writes. A larger Q can permit more overlap, but can also increase memory consumption and accumulated pending work.

Artificial I/O latency is a controlled delay used to study the effect of slow writes. It is not a direct measurement of physical disk throughput.

The K=20 zero-latency asynchronous results should be interpreted with care because some configurations show unusually high variation. Those observations have not been discarded.

## 8. Memory and Cache Considerations

The compiled Cell size was measured as 8 bytes using the MSVC x64 compiler. A grid of 1000 x 1000 cells therefore occupies approximately 8,000,000 bytes (8 MB decimal).

One copied snapshot grid is approximately 8 MB. The snapshot copy alone can therefore occupy approximately 8 MB, 16 MB or 32 MB for Q=1, Q=2 or Q=4 pending snapshots, respectively.

These are theoretical payload estimates. They exclude current and next simulation grids, PPM output buffers, container overhead and other allocations.

Cache and memory-bandwidth limitations are plausible explanations for weak scaling behavior, but this experiment does not independently measure memory bandwidth or cache misses.

## 9. Limitations

- Each configuration has five repetitions.
- The median reduces sensitivity to individual outliers but does not remove all operating-system noise or thermal effects.
- Cache and memory-bandwidth explanations are interpretations, not directly measured causal findings.
- D4 and D5 wall-clock measurements are not directly comparable with D1-D3 simulation-loop measurements.
- The inferred Karp-Flatt and Gustafson fractions include implementation and machine overheads.
- Snapshot memory figures are estimates, not measured peak process memory.

## 10. Generated Figures

- `D1_efficiency.png`
- `D1_karp_flatt.png`
- `D1_speedup.png`
- `D2_efficiency.png`
- `D2_execution_time.png`
- `D3_chunk_partition.png`
- `D3_execution_mode_crossover.png`
- `D4_batch_time.png`
- `D4_throughput.png`
- `D5_all_configurations.png`
- `D5_latency_K20.png`
- `D5_latency_K5.png`
- `D5_queue_depth.png`
