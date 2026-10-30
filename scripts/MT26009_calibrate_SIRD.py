from pathlib import Path
import numpy as np
import pandas as pd
import matplotlib.pyplot as plt

from scipy.integrate import solve_ivp
from scipy.optimize import minimize_scalar

ROOT = Path(__file__).resolve().parents[1]
FOLDER = ROOT / "results" / "PartE" / "Experiment_20261030_221050"
AGGREGATE = FOLDER / "MT26009_E_daily_aggregate.csv"
OUTPUT = FOLDER / "SIRD_calibrated"
OUTPUT.mkdir(parents=True, exist_ok=True)

# Fixed parameters from the spatial simulation.
N = 250_000
I0 = 10.0
S0 = N - I0
R0 = 0.0
D0 = 0.0
DAYS = 120

INFECTIOUS_DAYS = 7
GAMMA = 1.0 / INFECTIOUS_DAYS
MORTALITY = 0.01

# Load corrected baseline mean curves.
df = pd.read_csv(AGGREGATE)
baseline = (
    df[df["Setting"] == "Baseline"]
    .sort_values("Day")
    .reset_index(drop=True)
)

if len(baseline) != DAYS + 1:
    raise ValueError("Expected 121 baseline daily records.")

days = baseline["Day"].to_numpy(dtype=float)
observed_I = baseline["I_Mean"].to_numpy(dtype=float)

def simulate_sird(beta):
    """Solve deterministic SIRD equations for a candidate beta."""

    def equations(t, y):
        S, I, R, D = y

        infection = beta * S * I / N
        exits = GAMMA * I

        return [
            -infection,
            infection - exits,
            (1.0 - MORTALITY) * exits,
            MORTALITY * exits,
        ]

    solution = solve_ivp(
        equations,
        (0, DAYS),
        [S0, I0, R0, D0],
        t_eval=days,
        method="RK45",
        rtol=1e-8,
        atol=1e-8,
    )

    if not solution.success:
        raise RuntimeError(solution.message)

    return solution.y.T

# Fit beta to the entire baseline mean infected curve.
# Normalize the squared error by the observed curve's maximum.
scale = max(float(np.max(observed_I)), 1.0)

def objective(beta):
    prediction = simulate_sird(beta)
    predicted_I = prediction[:, 1]

    normalized_error = (predicted_I - observed_I) / scale
    return float(np.mean(normalized_error ** 2))

# Search a broad, physically meaningful positive beta interval.
fit = minimize_scalar(
    objective,
    bounds=(0.001, 1.0),
    method="bounded",
    options={"xatol": 1e-10},
)

if not fit.success:
    raise RuntimeError("SIRD beta calibration did not converge.")

BETA_FITTED = float(fit.x)
sird_values = simulate_sird(BETA_FITTED)

sird = pd.DataFrame(
    sird_values,
    columns=["S", "I", "R", "D"],
)
sird.insert(0, "Day", days.astype(int))

# Save calibrated SIRD trajectory.
sird_path = OUTPUT / "MT26009_E_SIRD_calibrated.csv"
sird.to_csv(sird_path, index=False)

# Calculate fit metrics for infected population.
predicted_I = sird["I"].to_numpy()
residuals = predicted_I - observed_I

rmse = float(np.sqrt(np.mean(residuals ** 2)))
mae = float(np.mean(np.abs(residuals)))
nrmse = rmse / scale

# Save parameters and calibration diagnostics.
parameters = pd.DataFrame([{
    "Population": N,
    "InitialInfected": I0,
    "InfectiousDays": INFECTIOUS_DAYS,
    "Gamma": GAMMA,
    "Mortality": MORTALITY,
    "FittedBeta": BETA_FITTED,
    "FittedR0": BETA_FITTED / GAMMA,
    "ObservationDays": DAYS,
    "CalibrationTarget": "Baseline mean infected curve",
    "Objective": "Mean normalized squared error over days 0-120",
    "RMSE_Infected": rmse,
    "MAE_Infected": mae,
    "NRMSE_Infected": nrmse,
    "Solver": "SciPy solve_ivp RK45",
}])

parameters.to_csv(
    OUTPUT / "MT26009_E_SIRD_calibration_metrics.csv",
    index=False,
)

# Plot each compartment.
metrics = {
    "S": "Susceptible Population",
    "I": "Infected Population",
    "R": "Recovered Population",
    "D": "Deaths",
}

for metric, title in metrics.items():
    fig, ax = plt.subplots(figsize=(11, 6))

    mean = baseline[f"{metric}_Mean"].to_numpy(dtype=float)
    sd = baseline[f"{metric}_SD"].to_numpy(dtype=float)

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
        label="Calibrated deterministic SIRD",
    )

    ax.set_title(f"{title}: Grid Model vs Calibrated SIRD")
    ax.set_xlabel("Simulation Day")
    ax.set_ylabel("Individuals")
    ax.grid(True, alpha=0.25)
    ax.legend()
    fig.tight_layout()

    path = OUTPUT / f"MT26009_E_{metric}_calibrated_SIRD.png"
    fig.savefig(path, dpi=300, bbox_inches="tight")
    plt.close(fig)

    print(f"Saved: {path}")

print("\nCALIBRATION COMPLETE")
print(f"Fitted beta: {BETA_FITTED:.8f}")
print(f"Fitted R0: {BETA_FITTED / GAMMA:.6f}")
print(f"Gamma: {GAMMA:.8f}")
print(f"Infected RMSE: {rmse:.3f}")
print(f"Infected MAE: {mae:.3f}")
print(f"Normalized RMSE: {nrmse:.6f}")
print("\nSIRD day-120 values:")
print(sird.iloc[-1].to_string())
print(f"\nOutput folder: {OUTPUT}")
