
from pathlib import Path
import json
import re

import pandas as pd
import matplotlib.pyplot as plt


# ============================================================
# PATHS AND CONFIGURATION
# ============================================================

ROOT = Path(__file__).resolve().parents[1]

ARCHIVE = ROOT / "results" / "PartD" / "Verified_Experiments"
OUT = ROOT / "results" / "PartD" / "Analysis"

OUT.mkdir(parents=True, exist_ok=True)

FILES = {
    "D1": "D1_StrongScaling_verified_backup",
    "D2": "D2_WeakScaling_verified_backup",
    "D3": "D3_ChunkAndPool_verified_backup",
    "D4": "D4_WithinVsAcrossRuns_verified_backup",
    "D5": "D5_IO_verified_backup",
}


# ============================================================
# GENERAL HELPERS
# ============================================================

def load_data(part):
    prefix = FILES[part]

    summary_path = ARCHIVE / f"{prefix}_summary.csv"
    raw_path = ARCHIVE / f"{prefix}_raw.csv"

    if not summary_path.exists() or not raw_path.exists():
        raise FileNotFoundError(
            f"Missing verified CSV archive for {part}: {ARCHIVE}"
        )

    summary = pd.read_csv(summary_path)
    raw = pd.read_csv(raw_path)

    required_summary = {
        "Experiment",
        "Configuration",
        "Repetitions",
        "MedianSeconds",
        "MinSeconds",
        "MaxSeconds",
        "StdDevSeconds",
        "SpreadSeconds",
    }

    required_raw = {
        "Experiment",
        "Configuration",
        "Repetition",
        "Seconds",
        "Metric",
    }

    if not required_summary.issubset(summary.columns):
        raise ValueError(
            f"Unexpected summary schema in {summary_path.name}"
        )

    if not required_raw.issubset(raw.columns):
        raise ValueError(
            f"Unexpected raw schema in {raw_path.name}"
        )

    numeric_summary = [
        "Repetitions",
        "MedianSeconds",
        "MinSeconds",
        "MaxSeconds",
        "StdDevSeconds",
        "SpreadSeconds",
    ]

    for column in numeric_summary:
        summary[column] = pd.to_numeric(
            summary[column], errors="raise"
        )

    raw["Seconds"] = pd.to_numeric(
        raw["Seconds"], errors="raise"
    )

    return summary, raw


def write_csv(df, filename):
    path = OUT / filename
    df.to_csv(path, index=False)
    print(f"[CSV] {path.name}")


def save_plot(filename):
    plt.tight_layout()
    plt.savefig(
        OUT / filename,
        dpi=180,
        bbox_inches="tight"
    )
    plt.close()
    print(f"[GRAPH] {filename}")


def markdown_table(df, columns=None, digits=4):
    """
    Create Markdown tables without using tabulate.
    """

    if columns is not None:
        data = df[columns].copy()
    else:
        data = df.copy()

    headers = [str(c) for c in data.columns]

    def format_value(value):
        if pd.isna(value):
            return "—"

        if isinstance(value, float):
            return f"{value:.{digits}f}"

        return str(value)

    rows = []

    for _, row in data.iterrows():
        rows.append([
            format_value(value)
            for value in row.tolist()
        ])

    widths = []

    for i, header in enumerate(headers):
        maximum = len(header)

        for row in rows:
            maximum = max(maximum, len(row[i]))

        widths.append(maximum)

    def make_row(values):
        return (
            "| "
            + " | ".join(
                str(value).ljust(widths[i])
                for i, value in enumerate(values)
            )
            + " |"
        )

    output = [
        make_row(headers),
        "| " + " | ".join("-" * width for width in widths) + " |",
    ]

    for row in rows:
        output.append(make_row(row))

    return "\n".join(output)


def save_report(lines):
    path = OUT / "PartD_Analysis.md"

    path.write_text(
        "\n".join(lines) + "\n",
        encoding="utf-8"
    )

    print(f"\n[REPORT] {path}")


# ============================================================
# D1: STRONG SCALING
# ============================================================

def analyze_d1():

    print("\n========== D1: STRONG SCALING ==========")

    df, raw = load_data("D1")

    df["Threads"] = (
        df["Configuration"]
        .str.extract(r"_T(\d+)")
        .astype(int)
    )

    df = df.sort_values("Threads").reset_index(drop=True)

    baseline_rows = df[df["Threads"] == 1]

    if len(baseline_rows) != 1:
        raise ValueError("D1 must contain exactly one T=1 baseline.")

    baseline = float(
        baseline_rows["MedianSeconds"].iloc[0]
    )

    df["Speedup"] = baseline / df["MedianSeconds"]

    df["Efficiency"] = (
        df["Speedup"] / df["Threads"]
    )

    df["EfficiencyPercent"] = (
        100 * df["Efficiency"]
    )

    def calculate_karp_flatt(row):

        p = int(row["Threads"])

        if p == 1:
            return float("nan")

        speedup = float(row["Speedup"])

        return (
            (1 / speedup - 1 / p)
            / (1 - 1 / p)
        )

    df["KarpFlattSerialFraction"] = df.apply(
        calculate_karp_flatt,
        axis=1
    )

    # Use the median measured Karp-Flatt estimate
    # as one effective serial fraction for an
    # illustrative Amdahl prediction curve.

    valid_kf = df[
        df["KarpFlattSerialFraction"].notna()
    ]["KarpFlattSerialFraction"]

    alpha = float(valid_kf.median())

    df["AmdahlPredictedSpeedup"] = (
        1 / (
            alpha
            + (1 - alpha) / df["Threads"]
        )
    )

    write_csv(
        df,
        "D1_strong_scaling_analysis.csv"
    )

    # Speedup graph
    plt.figure()

    plt.plot(
        df["Threads"],
        df["Speedup"],
        marker="o",
        label="Measured speedup"
    )

    plt.plot(
        df["Threads"],
        df["Threads"],
        linestyle="--",
        label="Ideal speedup"
    )

    plt.plot(
        df["Threads"],
        df["AmdahlPredictedSpeedup"],
        marker="s",
        linestyle=":",
        label=f"Amdahl model (alpha={alpha:.4f})"
    )

    plt.xlabel("Threads")
    plt.ylabel("Speedup")
    plt.title("D1: Strong Scaling Speedup")
    plt.legend()
    plt.grid(True)

    save_plot("D1_speedup.png")

    # Efficiency graph
    plt.figure()

    plt.plot(
        df["Threads"],
        df["EfficiencyPercent"],
        marker="o"
    )

    plt.axhline(
        100,
        linestyle="--",
        label="Ideal efficiency"
    )

    plt.xlabel("Threads")
    plt.ylabel("Parallel efficiency (%)")
    plt.title("D1: Parallel Efficiency")
    plt.legend()
    plt.grid(True)

    save_plot("D1_efficiency.png")

    # Karp-Flatt graph
    plt.figure()

    plt.plot(
        df["Threads"],
        df["KarpFlattSerialFraction"],
        marker="o"
    )

    plt.xlabel("Threads")
    plt.ylabel("Effective serial fraction")
    plt.title("D1: Karp-Flatt Metric")
    plt.grid(True)

    save_plot("D1_karp_flatt.png")

    return df, raw, alpha


# ============================================================
# D2: WEAK SCALING
# ============================================================

def analyze_d2():

    print("\n========== D2: WEAK SCALING ==========")

    df, raw = load_data("D2")

    df["Threads"] = (
        df["Configuration"]
        .str.extract(r"_T(\d+)_")
        .astype(int)
    )

    df["GridN"] = (
        df["Configuration"]
        .str.extract(r"N(\d+)_")
        .astype(int)
    )

    df["CellsPerThread"] = (
        df["Configuration"]
        .str.extract(r"cellsPerThread_(\d+)")
        .astype(float)
    )

    df = df.sort_values("Threads").reset_index(drop=True)

    baseline = float(
        df.loc[
            df["Threads"] == 1,
            "MedianSeconds"
        ].iloc[0]
    )

    df["WeakScalingEfficiency"] = (
        baseline / df["MedianSeconds"]
    )

    df["EfficiencyPercent"] = (
        100 * df["WeakScalingEfficiency"]
    )

    # Gustafson scaled speedup from measured efficiency
    df["GustafsonScaledSpeedup"] = (
        df["Threads"] * df["WeakScalingEfficiency"]
    )

    # Effective serial fraction inferred from
    # measured weak-scaling efficiency.
    df["EffectiveSerialFraction"] = (
        (
            df["Threads"]
            - df["GustafsonScaledSpeedup"]
        )
        / (df["Threads"] - 1)
    ).where(df["Threads"] > 1, 0.0)

    write_csv(
        df,
        "D2_weak_scaling_analysis.csv"
    )

    # Execution time
    plt.figure()

    plt.plot(
        df["Threads"],
        df["MedianSeconds"],
        marker="o"
    )

    plt.xlabel("Threads")
    plt.ylabel("Median simulation-loop time (s)")
    plt.title("D2: Weak Scaling Execution Time")
    plt.grid(True)

    save_plot("D2_execution_time.png")

    # Efficiency
    plt.figure()

    plt.plot(
        df["Threads"],
        df["EfficiencyPercent"],
        marker="o",
        label="Measured efficiency"
    )

    plt.axhline(
        100,
        linestyle="--",
        label="Ideal efficiency"
    )

    plt.xlabel("Threads")
    plt.ylabel("Weak-scaling efficiency (%)")
    plt.title("D2: Weak Scaling Efficiency")
    plt.legend()
    plt.grid(True)

    save_plot("D2_efficiency.png")

    return df, raw


# ============================================================
# D3: CHUNKING, PARTITIONS AND EXECUTION MODES
# ============================================================

def analyze_d3():

    print("\n========== D3: CHUNKING AND POOL ==========")

    df, raw = load_data("D3")

    df["N"] = (
        df["Configuration"]
        .str.extract(r"N(\d+)_")
        .astype(int)
    )

    # --------------------------------------------------------
    # Chunk and partition analysis
    # --------------------------------------------------------

    chunk = df[
        df["Configuration"].str.contains(r"_C\d+_")
    ].copy()

    chunk["Chunks"] = (
        chunk["Configuration"]
        .str.extract(r"_C(\d+)_")
        .astype(int)
    )

    chunk["Partition"] = (
        chunk["Configuration"]
        .str.extract(
            r"_(row-strips|square-blocks|interleaved-rows)$"
        )
    )

    chunk = chunk.sort_values(
        ["Chunks", "Partition"]
    ).reset_index(drop=True)

    write_csv(
        chunk,
        "D3_chunk_partition_analysis.csv"
    )

    plt.figure()

    for method, group in chunk.groupby("Partition"):

        group = group.sort_values("Chunks")

        plt.plot(
            group["Chunks"],
            group["MedianSeconds"],
            marker="o",
            label=method
        )

    plt.xlabel("Chunk count")
    plt.ylabel("Median simulation-loop time (s)")
    plt.title("D3: Chunk Count and Partition Strategy")
    plt.legend()
    plt.grid(True)

    save_plot("D3_chunk_partition.png")

    # --------------------------------------------------------
    # Execution mode crossover
    # --------------------------------------------------------

    crossover = df[
        ~df["Configuration"].str.contains(r"_C\d+_")
    ].copy()

    crossover["Mode"] = (
        crossover["Configuration"]
        .str.extract(
            r"N\d+_(sequential|thread-per-day|thread-pool)_"
        )
    )

    if crossover["Mode"].isna().any():
        raise ValueError(
            "Could not parse one or more D3 execution modes."
        )

    crossover = crossover.sort_values(
        ["N", "Mode"]
    ).reset_index(drop=True)

    write_csv(
        crossover,
        "D3_execution_mode_crossover.csv"
    )

    plt.figure()

    for mode, group in crossover.groupby("Mode"):

        group = group.sort_values("N")

        plt.plot(
            group["N"],
            group["MedianSeconds"],
            marker="o",
            label=mode
        )

    plt.xlabel("Grid dimension N")
    plt.ylabel("Median simulation-loop time (s)")
    plt.title("D3: Execution Mode Crossover")
    plt.legend()
    plt.grid(True)

    save_plot("D3_execution_mode_crossover.png")

    return chunk, crossover, raw


# ============================================================
# D4: PARALLELISM ACROSS INDEPENDENT SIMULATIONS
# ============================================================

def analyze_d4():

    print("\n========== D4: INDEPENDENT RUNS ==========")

    df, raw = load_data("D4")

    df["Runs"] = (
        df["Configuration"]
        .str.extract(r"R(\d+)_")
        .astype(int)
    )

    df["ThreadsPerRun"] = (
        df["Configuration"]
        .str.extract(r"_T(\d+)_")
        .astype(int)
    )

    df["TotalWorkers"] = (
        df["Runs"] * df["ThreadsPerRun"]
    )

    df["RunsPerSecond"] = (
        32 / df["MedianSeconds"]
    )

    maximum_throughput = float(
        df["RunsPerSecond"].max()
    )

    df["RelativeThroughputPercent"] = (
        100 * df["RunsPerSecond"] / maximum_throughput
    )

    df = df.sort_values("Runs").reset_index(drop=True)

    write_csv(
        df,
        "D4_run_parallelism_analysis.csv"
    )

    # Batch wall-clock time
    plt.figure()

    plt.plot(
        df["Runs"],
        df["MedianSeconds"],
        marker="o"
    )

    plt.xlabel("Concurrent independent runs (R)")
    plt.ylabel("Batch wall-clock time (s)")
    plt.title("D4: Within-run vs Across-run Parallelism")
    plt.grid(True)

    save_plot("D4_batch_time.png")

    # Throughput
    plt.figure()

    plt.plot(
        df["Runs"],
        df["RunsPerSecond"],
        marker="o"
    )

    plt.xlabel("Concurrent independent runs (R)")
    plt.ylabel("Completed simulations per second")
    plt.title("D4: Simulation Throughput")
    plt.grid(True)

    save_plot("D4_throughput.png")

    return df, raw


# ============================================================
# D5: SNAPSHOT I/O
# ============================================================

def analyze_d5():

    print("\n========== D5: SNAPSHOT I/O ==========")

    df, raw = load_data("D5")

    df["Mode"] = (
        df["Configuration"]
        .str.extract(r"^(blocking|async)")
    )

    df["K"] = pd.to_numeric(
        df["Configuration"].str.extract(r"K(\d+)")[0],
        errors="coerce"
    )

    df["LatencyMs"] = pd.to_numeric(
        df["Configuration"].str.extract(r"lat(\d+)")[0],
        errors="coerce"
    )

    df["QueueDepth"] = pd.to_numeric(
        df["Configuration"].str.extract(r"_Q(\d+)")[0],
        errors="coerce"
    )

    baseline_rows = df[
        df["Configuration"] == "NoSnapshots"
    ]

    if len(baseline_rows) != 1:
        raise ValueError(
            "D5 must contain exactly one NoSnapshots baseline."
        )

    baseline = float(
        baseline_rows["MedianSeconds"].iloc[0]
    )

    df["OverNoSnapshotSeconds"] = (
        df["MedianSeconds"] - baseline
    )

    df["SlowdownVsNoSnapshots"] = (
        df["MedianSeconds"] / baseline
    )

    write_csv(
        df,
        "D5_snapshot_io_analysis.csv"
    )

    measured = df[
        df["Configuration"] != "NoSnapshots"
    ].copy()

    # All configurations
    plt.figure(figsize=(15, 7))

    plt.bar(
        measured["Configuration"],
        measured["MedianSeconds"]
    )

    plt.xticks(rotation=75, ha="right")
    plt.ylabel("Median wall-clock time (s)")
    plt.title("D5: Blocking and Asynchronous Snapshot Configurations")

    save_plot("D5_all_configurations.png")

    # Latency comparisons for K=5 and K=20
    for k in (5, 20):

        subset = measured[
            measured["K"] == k
        ]

        plt.figure()

        blocking = subset[
            subset["Mode"] == "blocking"
        ].sort_values("LatencyMs")

        if not blocking.empty:

            plt.plot(
                blocking["LatencyMs"],
                blocking["MedianSeconds"],
                marker="o",
                label="Blocking"
            )

        asynchronous = subset[
            subset["Mode"] == "async"
        ]

        for queue, group in asynchronous.groupby("QueueDepth"):

            group = group.sort_values("LatencyMs")

            plt.plot(
                group["LatencyMs"],
                group["MedianSeconds"],
                marker="o",
                label=f"Async Q={int(queue)}"
            )

        plt.xlabel("Artificial I/O latency (ms)")
        plt.ylabel("Median wall-clock time (s)")
        plt.title(f"D5: Snapshot I/O (K={k})")
        plt.legend()
        plt.grid(True)

        save_plot(f"D5_latency_K{k}.png")

    # Queue depth comparison at K=5 and 250 ms
    queue_subset = measured[
        (measured["K"] == 5)
        & (measured["LatencyMs"] == 250)
        & (measured["Mode"] == "async")
    ].sort_values("QueueDepth")

    plt.figure()

    plt.plot(
        queue_subset["QueueDepth"],
        queue_subset["MedianSeconds"],
        marker="o"
    )

    plt.xlabel("Maximum pending asynchronous writes (Q)")
    plt.ylabel("Median wall-clock time (s)")
    plt.title("D5: Queue Depth Impact (K=5, latency=250 ms)")
    plt.grid(True)

    save_plot("D5_queue_depth.png")

    return df, raw


# ============================================================
# HARDWARE INFORMATION
# ============================================================

def load_hardware():

    hardware_path = ARCHIVE / (
        FILES["D1"] + "_hardware.json"
    )

    if not hardware_path.exists():
        raise FileNotFoundError(
            f"Hardware JSON missing: {hardware_path}"
        )

    # utf-8-sig handles UTF-8 files with or without BOM.
    hardware_text = hardware_path.read_text(
        encoding="utf-8-sig"
    )

    return json.loads(hardware_text)


# ============================================================
# REPORT GENERATION
# ============================================================

def generate_report(
    hardware,
    d1,
    d2,
    d3_chunk,
    d3_modes,
    d4,
    d5,
    d1_alpha
):

    lines = []

    lines.extend([
        "# Part D — Performance Analysis",
        "",
        "## 1. Experimental Environment",
        "",
        f"- CPU: {hardware['CPU']}",
        f"- Physical cores: {hardware['PhysicalCores']}",
        f"- Logical cores: {hardware['LogicalCores']}",
        f"- RAM: {hardware['RAM_GB']} GB",
        f"- Operating system: {hardware['OS']}",
        f"- Compiler: {hardware['Compiler']}",
        f"- Build configuration: {hardware['Build']}",
        "- Windows CIM reported cache: L1 512 KB, L2 4096 KB, L3 16384 KB.",
        "- Repetitions: 5 per configuration.",
        "- Primary comparison statistic: median execution time.",
        "",
        "## 2. Timing Methodology",
        "",
        "D1, D2 and D3 report SimulationLoop measurements.",
        "D4 and D5 report WallClock measurements.",
        "",
        "These two measurement types are analyzed separately. "
        "Their absolute values must not be treated as directly interchangeable.",
        "",
        "All five raw measurements per configuration are retained in the "
        "verified archives. The median is used to reduce sensitivity to "
        "individual noisy observations.",
        "",
        "## 3. D1 — Strong Scaling",
        "",
    ])

    fastest = d1.loc[
        d1["MedianSeconds"].idxmin()
    ]

    lines.extend([
        f"- Fastest measured configuration: T={int(fastest['Threads'])}.",
        f"- Median time: {fastest['MedianSeconds']:.4f} seconds.",
        f"- Effective Karp-Flatt serial fraction used for the illustrative "
        f"Amdahl curve: {d1_alpha:.6f}.",
        "",
        markdown_table(
            d1,
            [
                "Threads",
                "MedianSeconds",
                "Speedup",
                "EfficiencyPercent",
                "KarpFlattSerialFraction",
                "AmdahlPredictedSpeedup",
            ]
        ),
        "",
        "### Interpretation",
        "",
        "Speedup is calculated as the T=1 median divided by the median "
        "for the selected thread count. Parallel efficiency is speedup "
        "divided by the thread count.",
        "",
        "The Karp-Flatt metric estimates an effective serial fraction "
        "from observed speedup. It can include synchronization, scheduling, "
        "memory and other parallel overheads; it is not necessarily the "
        "literal fraction of serial source code.",
        "",
        "The Amdahl curve uses the median Karp-Flatt estimate as a fixed "
        "effective fraction. It is an illustrative model, not an independent "
        "measurement.",
        "",
        "The T=1 raw measurements include a large outlier. It is retained "
        "rather than deleted; the median is used as the baseline.",
        "",
        "## 4. D2 — Weak Scaling",
        "",
        markdown_table(
            d2,
            [
                "Threads",
                "GridN",
                "CellsPerThread",
                "MedianSeconds",
                "EfficiencyPercent",
                "GustafsonScaledSpeedup",
                "EffectiveSerialFraction",
            ]
        ),
        "",
        "### Interpretation",
        "",
        "The grid dimensions increase with thread count so that the "
        "approximate number of cells per thread remains near one million.",
        "",
        "Weak-scaling efficiency is calculated as the T=1 median time "
        "divided by the time at the selected thread count.",
        "",
        "Gustafson scaled speedup is calculated as p multiplied by the "
        "measured weak-scaling efficiency. The effective serial fraction "
        "is inferred from that scaled speedup.",
        "",
        "This inferred fraction includes all observed overheads and should "
        "not be interpreted as a pure algorithmic serial fraction.",
        "",
        "## 5. D3 — Chunking and Execution Modes",
        "",
        "### Best chunk/partition configurations",
        "",
        markdown_table(
            d3_chunk.nsmallest(
                5, "MedianSeconds"
            ),
            ["Configuration", "MedianSeconds"]
        ),
        "",
        "### Execution-mode crossover",
        "",
        markdown_table(
            d3_modes,
            ["Configuration", "MedianSeconds"]
        ),
        "",
        "### Interpretation",
        "",
        "Chunk size and partition strategy influence task scheduling and "
        "load distribution. Too few chunks can limit parallel work, while "
        "too many chunks can increase scheduling overhead.",
        "",
        "Thread creation and synchronization can dominate small grids. "
        "The measured crossover is specific to this implementation and "
        "hardware environment.",
        "",
        "## 6. D4 — Within-run vs Across-run Parallelism",
        "",
        markdown_table(
            d4,
            [
                "Configuration",
                "Runs",
                "ThreadsPerRun",
                "TotalWorkers",
                "MedianSeconds",
                "RunsPerSecond",
            ]
        ),
        "",
        "### Interpretation",
        "",
        "This experiment executes 32 independent simulations. "
        "Runs per second is calculated as 32 divided by the batch "
        "wall-clock time.",
        "",
        "A higher number of independent concurrent runs can improve "
        "batch throughput when simulations do not need to share state. "
        "The best allocation depends on the relative costs of parallelizing "
        "one simulation and scheduling multiple simulations.",
        "",
        "## 7. D5 — Snapshot I/O",
        "",
    ])

    baseline = float(
        d5.loc[
            d5["Configuration"] == "NoSnapshots",
            "MedianSeconds"
        ].iloc[0]
    )

    lines.extend([
        f"- No-snapshot baseline: {baseline:.4f} seconds.",
        "",
        markdown_table(
            d5,
            [
                "Configuration",
                "MedianSeconds",
                "OverNoSnapshotSeconds",
                "SlowdownVsNoSnapshots",
            ]
        ),
        "",
        "### Interpretation",
        "",
        "Blocking writes make the simulation wait for snapshot output. "
        "Asynchronous writes allow writing to overlap with simulation, "
        "but copying the grid and managing pending futures still have costs.",
        "",
        "Queue depth Q controls the maximum number of pending asynchronous "
        "writes. A larger Q can permit more overlap, but can also increase "
        "memory consumption and accumulated pending work.",
        "",
        "Artificial I/O latency is a controlled delay used to study the "
        "effect of slow writes. It is not a direct measurement of physical "
        "disk throughput.",
        "",
        "The K=20 zero-latency asynchronous results should be interpreted "
        "with care because some configurations show unusually high "
        "variation. Those observations have not been discarded.",
        "",
        "## 8. Memory and Cache Considerations",
        "",
        "The compiled Cell size was measured as 8 bytes using the MSVC "
        "x64 compiler. A grid of 1000 x 1000 cells therefore occupies "
        "approximately 8,000,000 bytes (8 MB decimal).",
        "",
        "One copied snapshot grid is approximately 8 MB. The snapshot "
        "copy alone can therefore occupy approximately 8 MB, 16 MB or "
        "32 MB for Q=1, Q=2 or Q=4 pending snapshots, respectively.",
        "",
        "These are theoretical payload estimates. They exclude current "
        "and next simulation grids, PPM output buffers, container overhead "
        "and other allocations.",
        "",
        "Cache and memory-bandwidth limitations are plausible explanations "
        "for weak scaling behavior, but this experiment does not independently "
        "measure memory bandwidth or cache misses.",
        "",
        "## 9. Limitations",
        "",
        "- Each configuration has five repetitions.",
        "- The median reduces sensitivity to individual outliers but does "
        "not remove all operating-system noise or thermal effects.",
        "- Cache and memory-bandwidth explanations are interpretations, "
        "not directly measured causal findings.",
        "- D4 and D5 wall-clock measurements are not directly comparable "
        "with D1-D3 simulation-loop measurements.",
        "- The inferred Karp-Flatt and Gustafson fractions include "
        "implementation and machine overheads.",
        "- Snapshot memory figures are estimates, not measured peak "
        "process memory.",
        "",
        "## 10. Generated Figures",
        "",
    ])

    for path in sorted(OUT.glob("*.png")):
        lines.append(f"- `{path.name}`")

    save_report(lines)


# ============================================================
# MAIN
# ============================================================

def main():

    print("\n==========================================")
    print("PART D PERFORMANCE ANALYSIS")
    print("==========================================")

    if not ARCHIVE.exists():
        raise FileNotFoundError(
            f"Verified archive directory not found: {ARCHIVE}"
        )

    hardware = load_hardware()

    print("\nHardware:")
    print(json.dumps(hardware, indent=4))

    d1, d1_raw, d1_alpha = analyze_d1()
    d2, d2_raw = analyze_d2()
    d3_chunk, d3_modes, d3_raw = analyze_d3()
    d4, d4_raw = analyze_d4()
    d5, d5_raw = analyze_d5()

    generate_report(
        hardware,
        d1,
        d2,
        d3_chunk,
        d3_modes,
        d4,
        d5,
        d1_alpha
    )

    print("\n==========================================")
    print("ANALYSIS COMPLETED SUCCESSFULLY")
    print("==========================================")

    print(f"\nOutput directory: {OUT}")

    print(
        "\nGraphs generated:",
        len(list(OUT.glob("*.png")))
    )

    print(
        "CSV analysis files:",
        len(list(OUT.glob("*.csv")))
    )

    print("\nGenerated files:")

    for path in sorted(OUT.iterdir()):
        print(f"  {path.name}")


if __name__ == "__main__":
    main()
