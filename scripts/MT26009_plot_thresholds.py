from pathlib import Path
import pandas as pd
import matplotlib.pyplot as plt

base = Path("results/PartE/Threshold_Experiment_20261031_013547/analysis")
csv_path = base / "MT26009_E_combined_threshold_summary.csv"
plot_dir = base / "plots"
plot_dir.mkdir(parents=True, exist_ok=True)

df = pd.read_csv(csv_path)

required = {
    "Type", "Beta", "Vaccinated", "Seeds",
    "MeanPeak", "SDPeak", "MeanTotalInfected", "SDTotalInfected"
}
missing = required - set(df.columns)
if missing:
    raise ValueError(f"Missing columns: {sorted(missing)}")

beta = df[df["Type"] == "Beta"].copy().sort_values("Beta")
vaccination = df[df["Type"] == "Vaccination"].copy().sort_values("Vaccinated")

if len(beta) != 6 or len(vaccination) != 5:
    raise ValueError(
        f"Expected 6 beta and 5 vaccination groups; found "
        f"{len(beta)} and {len(vaccination)}."
    )

if not (df["Seeds"] == 10).all():
    raise ValueError("Every group must contain exactly 10 seeds.")

def make_plot(data, x, mean, sd, xlabel, ylabel, title, filename):
    fig, ax = plt.subplots(figsize=(9, 5.5))
    ax.errorbar(
        data[x], data[mean], yerr=data[sd],
        marker="o", markersize=7, capsize=5, linewidth=2
    )
    ax.set_xlabel(xlabel)
    ax.set_ylabel(ylabel)
    ax.set_title(title)
    ax.grid(True, alpha=0.3)
    ax.set_xticks(data[x].tolist())
    fig.tight_layout()
    fig.savefig(plot_dir / filename, dpi=300)
    plt.close(fig)

make_plot(
    beta, "Beta", "MeanPeak", "SDPeak",
    "Transmission probability (beta)",
    "Mean peak infected population",
    "Effect of Transmission Rate on Peak Infections",
    "MT26009_E_beta_peak.png"
)

make_plot(
    beta, "Beta", "MeanTotalInfected", "SDTotalInfected",
    "Transmission probability (beta)",
    "Mean total ever infected",
    "Effect of Transmission Rate on Total Infections",
    "MT26009_E_beta_total_infected.png"
)

make_plot(
    vaccination, "Vaccinated", "MeanPeak", "SDPeak",
    "Vaccinated population fraction",
    "Mean peak infected population",
    "Effect of Vaccination on Peak Infections",
    "MT26009_E_vaccination_peak.png"
)

make_plot(
    vaccination, "Vaccinated", "MeanTotalInfected", "SDTotalInfected",
    "Vaccinated population fraction",
    "Mean total ever infected",
    "Effect of Vaccination on Total Infections",
    "MT26009_E_vaccination_total_infected.png"
)

print("PASS: 11 groups validated (6 beta + 5 vaccination), 10 seeds each.")
for path in sorted(plot_dir.glob("MT26009_E_*.png")):
    print(f"{path} | {path.stat().st_size:,} bytes")
