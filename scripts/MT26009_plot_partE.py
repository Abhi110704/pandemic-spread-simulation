from pathlib import Path
import pandas as pd
import matplotlib.pyplot as plt

ROOT = Path(__file__).resolve().parents[1]
FOLDER = ROOT / "results" / "PartE" / "Verified_Natural_Extinction"
INPUT = FOLDER / "MT26009_E_daily_aggregate.csv"
OUTPUT = FOLDER / "plots"

OUTPUT.mkdir(parents=True, exist_ok=True)

df = pd.read_csv(INPUT)

settings = [
    "Baseline",
    "LowBeta",
    "HighBeta",
    "Vaccination",
    "Masks",
    "Lockdown",
    "Combined",
]

metrics = {
    "S": ("Susceptible Population", "Individuals"),
    "I": ("Infected Population", "Individuals"),
    "R": ("Recovered Population", "Individuals"),
    "D": ("Deaths", "Individuals"),
}

colors = {
    "Baseline": "#333333",
    "LowBeta": "#1f77b4",
    "HighBeta": "#d62728",
    "Vaccination": "#2ca02c",
    "Masks": "#9467bd",
    "Lockdown": "#ff7f0e",
    "Combined": "#17becf",
}

for setting in settings:
    if len(df[df["Setting"] == setting]) == 0:
        raise ValueError(f"Missing setting: {setting}")

for metric, (title, ylabel) in metrics.items():

    fig, ax = plt.subplots(figsize=(13, 7))

    for setting in settings:
        subset = (
            df[df["Setting"] == setting]
            .sort_values("Day")
        )

        day = subset["Day"].to_numpy(dtype=float)
        mean = subset[f"{metric}_Mean"].to_numpy(dtype=float)
        sd = subset[f"{metric}_SD"].to_numpy(dtype=float)

        ax.plot(
            day,
            mean,
            label=setting,
            color=colors[setting],
            linewidth=2,
        )

        lower = (mean - sd).clip(min=0)
        upper = mean + sd

        ax.fill_between(
            day,
            lower,
            upper,
            color=colors[setting],
            alpha=0.12,
        )

    ax.set_title(
        f"{title} Over Time — Part E",
        fontsize=16,
        fontweight="bold",
    )
    ax.set_xlabel("Simulation Day", fontsize=12)
    ax.set_ylabel(ylabel, fontsize=12)
    ax.grid(True, alpha=0.25)
    ax.legend(loc="best", fontsize=9, ncol=2)
    fig.tight_layout()

    filename = OUTPUT / f"MT26009_E_{metric}_over_time.png"
    fig.savefig(filename, dpi=300, bbox_inches="tight")
    plt.close(fig)

    print(f"Saved: {filename}")

print("\nAll four natural-extinction plots generated successfully.")
