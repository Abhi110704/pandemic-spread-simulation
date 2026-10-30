from pathlib import Path
from collections import deque

import numpy as np
import pandas as pd
import matplotlib.pyplot as plt
from scipy.optimize import minimize_scalar

ROOT = Path(__file__).resolve().parents[1]
FOLDER = ROOT / "results" / "PartE" / "Experiment_20261030_221050"
AGGREGATE = FOLDER / "MT26009_E_daily_aggregate.csv"
OUTPUT = FOLDER / "SIRD_fixed_duration"
OUTPUT.mkdir(parents=True, exist_ok=True)

# Parameters matching the spatial simulation.
N = 250_000
I0 = 10
DAYS = 120
INFECTIOUS_DAYS = 7
MORTALITY = 0.01
CALIBRATION_END_DAY = 40

df = pd.read_csv(AGGREGATE)
baseline = (
    df[df["Setting"] == "Baseline"]
    .sort_values("Day")
    .reset_index(drop=True)
)

if len(baseline) != DAYS + 1:
    raise ValueError("Expected 121 baseline records.")

days = baseline["Day"].to_numpy(dtype=int)
observed_I = baseline["I_Mean"].to_numpy(dtype=float)

def simulate_fixed_sird(beta):
    """
    Discrete-time SIRD model with a fixed infectious period.

    Each infection cohort remains infectious for exactly seven days.
    At the end of that period, 1% die and 99% recover.
    """

    S = float(N - I0)
    R = 0.0
    D = 0.0

    # Each entry is [infection_day, cohort_size].
    cohorts = deque([(0, float(I0))])

    records = [{
        "Day": 0,
        "S": S,
        "I": float(I0),
        "R": R,
        "D": D,
    }]

    for day in range(1, DAYS + 1):

        # Infected individuals present at the beginning of this day.
        I_current = sum(size for _, size in cohorts)

        # New infections under homogeneous mixing.
        new_infections = beta * S * I_current / N
        new_infections = min(max(new_infections, 0.0), S)

        S -= new_infections

        # Add the newly infected cohort.
        if new_infections > 0:
            cohorts.append((day, new_infections))

        # Remove cohorts that have completed seven infectious days.
        while cohorts and day - cohorts[0][0] >= INFECTIOUS_DAYS:
            _, exited = cohorts.popleft()

            D += MORTALITY * exited
            R += (1.0 - MORTALITY) * exited

        I = sum(size for _, size in cohorts)

        records.append({
            "Day": day,
            "S": S,
            "I": I,
            "R": R,
            "D": D,
        })

    return pd.DataFrame(records)

# Calibrate beta using only the early growth window.
mask = days <= CALIBRATION_END_DAY
fit_days = days[mask]
fit_observed = observed_I[mask]

scale = max(float(np.max(fit_observed)), 1.0)

def objective(beta):
    prediction = simulate_fixed_sird(beta)
    predicted = prediction.loc[mask, "I"].to_numpy()

    error = (predicted - fit_observed) / scale
    return float(np.mean(error ** 2))

fit = minimize_scalar(
    objective,
    bounds=(0.00001, 0.5),
    method="bounded",
    options={"xatol": 1e-10},
)

if not fit.success:
    raise RuntimeError("Fixed-duration SIRD calibration failed.")

beta_fitted = float(fit.x)
sird = simulate_fixed_sird(beta_fitted)

# Save the trajectory.
sird.to_csv(
    OUTPUT / "MT26009_E_SIRD_fixed_duration.csv",
    index=False,
)

# Evaluate fit separately for calibration and validation periods.
predicted_I = sird["I"].to_numpy()
residuals = predicted_I - observed_I

def calculate_metrics(indices):
    errors = residuals[indices]
    actual = observed_I[indices]
    rmse = float(np.sqrt(np.mean(errors ** 2)))
    mae = float(np.mean(np.abs(errors)))
    nrmse = rmse / max(float(np.max(actual)), 1.0)

    return {
        "RMSE": rmse,
        "MAE": mae,
        "NRMSE": nrmse,
    }

calibration_indices = days <= CALIBRATION_END_DAY
validation_indices = days > CALIBRATION_END_DAY

calibration_metrics = calculate_metrics(calibration_indices)
validation_metrics = calculate_metrics(validation_indices)
overall_metrics = calculate_metrics(np.ones(len(days), dtype=bool))

parameters = pd.DataFrame([{
    "Population": N,
    "InitialInfected": I0,
    "InfectiousDays": INFECTIOUS_DAYS,
    "Mortality": MORTALITY,
    "FittedBeta": beta_fitted,
    "CalibrationEndDay": CALIBRATION_END_DAY,
    "FittedR0_Approx": beta_fitted * INFECTIOUS_DAYS,
    "Calibration_RMSE": calibration_metrics["RMSE"],
    "Calibration_MAE": calibration_metrics["MAE"],
    "Calibration_NRMSE": calibration_metrics["NRMSE"],
    "Validation_RMSE": validation_metrics["RMSE"],
    "Validation_MAE": validation_metrics["MAE"],
    "Validation_NRMSE": validation_metrics["NRMSE"],
    "Overall_RMSE": overall_metrics["RMSE"],
    "Overall_MAE": overall_metrics["MAE"],
    "Overall_NRMSE": overall_metrics["NRMSE"],
    "Method": "Fixed-duration discrete SIRD, early-window calibration",
}])

parameters.to_csv(
    OUTPUT / "MT26009_E_SIRD_fixed_duration_metrics.csv",
    index=False,
)

# Generate four compartment comparison plots.
titles = {
    "S": "Susceptible Population",
    "I": "Infected Population",
    "R": "Recovered Population",
    "D": "Deaths",
}

for metric, title in titles.items():

    mean = baseline[f"{metric}_Mean"].to_numpy(dtype=float)
    sd = baseline[f"{metric}_SD"].to_numpy(dtype=float)

    fig, ax = plt.subplots(figsize=(11, 6))

    ax.plot(
        days,
        mean,
        linewidth=2.3,
        label="Spatial grid model (10-seed mean)",
    )

    ax.fill_between(
        days,
        np.maximum(mean - sd, 0),
        mean + sd,
        alpha=0.15,
        label="Grid model ±1 SD",
    )

    ax.plot(
        days,
        sird[metric],
        linestyle="--",
        linewidth=2.3,
        label="Fixed-duration SIRD",
    )

    if metric == "I":
        ax.axvline(
            CALIBRATION_END_DAY,
            linestyle=":",
            linewidth=1.5,
            label="End of calibration window",
        )

    ax.set_title(f"{title}: Grid Model vs Fixed-Duration SIRD")
    ax.set_xlabel("Simulation Day")
    ax.set_ylabel("Individuals")
    ax.grid(True, alpha=0.25)
    ax.legend()
    fig.tight_layout()

    path = OUTPUT / f"MT26009_E_{metric}_fixed_SIRD.png"
    fig.savefig(path, dpi=300, bbox_inches="tight")
    plt.close(fig)

    print(f"Saved: {path}")

print("\nFIXED-DURATION SIRD CALIBRATION COMPLETE")
print(f"Fitted beta: {beta_fitted:.8f}")
print(f"Approximate R0: {beta_fitted * INFECTIOUS_DAYS:.6f}")

print("\nCalibration metrics (days 0-40):")
for key, value in calibration_metrics.items():
    print(f"{key}: {value:.4f}")

print("\nValidation metrics (days 41-120):")
for key, value in validation_metrics.items():
    print(f"{key}: {value:.4f}")

print("\nDay-120 compartment values:")
print(sird.iloc[-1].to_string())

print(f"\nOutput folder: {OUTPUT}")
