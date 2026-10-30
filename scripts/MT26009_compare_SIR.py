from pathlib import Path
import numpy as np
import pandas as pd
import matplotlib.pyplot as plt
from scipy.integrate import solve_ivp
from scipy.optimize import minimize_scalar

# ------------------------------------------------------------
# Paths and model parameters
# ------------------------------------------------------------

ROOT = Path(__file__).resolve().parents[1]

FOLDER = ROOT / "results" / "PartE" / "Verified_Natural_Extinction"
AGGREGATE = FOLDER / "MT26009_E_daily_aggregate.csv"
OUTPUT = FOLDER / "SIR_comparison"

OUTPUT.mkdir(parents=True, exist_ok=True)

POPULATION = 250_000
INITIAL_INFECTED = 10.0
INITIAL_SUSCEPTIBLE = POPULATION - INITIAL_INFECTED

INFECTIOUS_DAYS = 7.0
GAMMA = 1.0 / INFECTIOUS_DAYS

# ------------------------------------------------------------
# Load verified baseline aggregate
# ------------------------------------------------------------

if not AGGREGATE.exists():
    raise FileNotFoundError(f"Aggregate not found: {AGGREGATE}")

df = pd.read_csv(AGGREGATE)

baseline = (
    df[df["Setting"] == "Baseline"]
    .sort_values("Day")
    .reset_index(drop=True)
)

if len(baseline) < 2:
    raise ValueError("Insufficient baseline observations.")

days = baseline["Day"].to_numpy(dtype=int)

if not np.array_equal(days, np.arange(days[-1] + 1)):
    raise ValueError("Baseline days are missing or unordered.")

if int(baseline.iloc[0]["I_Mean"]) != int(INITIAL_INFECTED):
    raise ValueError("Initial infected count does not match SIR setup.")

grid_S = baseline["S_Mean"].to_numpy(dtype=float)
grid_I = baseline["I_Mean"].to_numpy(dtype=float)
grid_R = baseline["R_Mean"].to_numpy(dtype=float)
grid_D = baseline["D_Mean"].to_numpy(dtype=float)

# In standard SIR, R represents everyone removed from infection.
# Therefore compare it with grid-model recoveries plus deaths.
grid_removed = grid_R + grid_D

# ------------------------------------------------------------
# Standard deterministic SIR equations
# ------------------------------------------------------------

def simulate_sir(beta):
    def equations(t, y):
        susceptible, infected, recovered = y

        infection_rate = beta * susceptible * infected / POPULATION
        recovery_rate = GAMMA * infected

        return [
            -infection_rate,
            infection_rate - recovery_rate,
            recovery_rate,
        ]

    solution = solve_ivp(
        equations,
        (float(days[0]), float(days[-1])),
        [
            INITIAL_SUSCEPTIBLE,
            INITIAL_INFECTED,
            0.0,
        ],
        t_eval=days.astype(float),
        method="RK45",
        rtol=1e-8,
        atol=1e-8,
    )

    if not solution.success:
        raise RuntimeError(solution.message)

    if solution.y.shape[1] != len(days):
        raise RuntimeError("SIR solver returned incomplete results.")

    return solution.y.T


# ------------------------------------------------------------
# Fit beta against the full infected-population curve
# ------------------------------------------------------------

scale = max(float(np.max(grid_I)), 1.0)

def objective(beta):
    prediction = simulate_sir(beta)
    predicted_infected = prediction[:, 1]

    normalized_error = (predicted_infected - grid_I) / scale

    return float(np.mean(normalized_error ** 2))


fit = minimize_scalar(
    objective,
    bounds=(0.0001, 1.0),
    method="bounded",
    options={"xatol": 1e-10},
)

if not fit.success:
    raise RuntimeError("SIR beta calibration did not converge.")

fitted_beta = float(fit.x)
sir_values = simulate_sir(fitted_beta)

sir = pd.DataFrame(
    sir_values,
    columns=["S_SIR", "I_SIR", "R_SIR"],
)

sir.insert(0, "Day", days)

# ------------------------------------------------------------
# Save comparison dataset
# ------------------------------------------------------------

comparison = pd.DataFrame({
    "Day": days,

    "Grid_S_Mean": grid_S,
    "Grid_I_Mean": grid_I,
    "Grid_R_Mean": grid_R,
    "Grid_D_Mean": grid_D,
    "Grid_Removed_Mean": grid_removed,

    "Grid_S_SD": baseline["S_SD"].to_numpy(dtype=float),
    "Grid_I_SD": baseline["I_SD"].to_numpy(dtype=float),
    "Grid_R_SD": baseline["R_SD"].to_numpy(dtype=float),
    "Grid_D_SD": baseline["D_SD"].to_numpy(dtype=float),

    "S_SIR": sir["S_SIR"].to_numpy(),
    "I_SIR": sir["I_SIR"].to_numpy(),
    "R_SIR": sir["R_SIR"].to_numpy(),
})

comparison_path = OUTPUT / "MT26009_E_grid_vs_SIR.csv"
comparison.to_csv(comparison_path, index=False)

# ------------------------------------------------------------
# Error metrics
# ------------------------------------------------------------

def calculate_metrics(observed, predicted):
    residuals = predicted - observed

    rmse = float(np.sqrt(np.mean(residuals ** 2)))
    mae = float(np.mean(np.abs(residuals)))

    nrmse = rmse / max(float(np.max(observed)), 1.0)

    return {
        "RMSE": rmse,
        "MAE": mae,
        "NRMSE": nrmse,
    }


metrics = {
    "Susceptible": calculate_metrics(grid_S, sir["S_SIR"].to_numpy()),
    "Infected": calculate_metrics(grid_I, sir["I_SIR"].to_numpy()),
    "Removed": calculate_metrics(grid_removed, sir["R_SIR"].to_numpy()),
}

metric_rows = []

for compartment, values in metrics.items():
    metric_rows.append({
        "Compartment": compartment,
        **values,
    })

metrics_path = OUTPUT / "MT26009_E_SIR_error_metrics.csv"
pd.DataFrame(metric_rows).to_csv(metrics_path, index=False)

# ------------------------------------------------------------
# Save model parameters and assumptions
# ------------------------------------------------------------

parameters = pd.DataFrame([{
    "Model": "Standard deterministic SIR",
    "Population": POPULATION,
    "InitialSusceptible": INITIAL_SUSCEPTIBLE,
    "InitialInfected": INITIAL_INFECTED,
    "InitialRecovered": 0,
    "InfectiousDays": INFECTIOUS_DAYS,
    "Gamma": GAMMA,
    "FittedBeta": fitted_beta,
    "FittedR0": fitted_beta / GAMMA,
    "ObservationStartDay": int(days[0]),
    "ObservationEndDay": int(days[-1]),
    "ObservationCount": len(days),
    "CalibrationTarget": "Full baseline mean infected curve",
    "CalibrationObjective": "Mean normalized squared error",
    "GridComparisonRemoved": "Grid recovered + grid deaths",
    "Solver": "SciPy solve_ivp RK45",
}])

parameters_path = OUTPUT / "MT26009_E_SIR_parameters.csv"
parameters.to_csv(parameters_path, index=False)

# ------------------------------------------------------------
# Generate three compartment comparison plots
# ------------------------------------------------------------

plot_data = {
    "S": {
        "grid": grid_S,
        "sir": sir["S_SIR"].to_numpy(),
        "sd": baseline["S_SD"].to_numpy(dtype=float),
        "title": "Susceptible Population",
        "ylabel": "Susceptible Individuals",
    },
    "I": {
        "grid": grid_I,
        "sir": sir["I_SIR"].to_numpy(),
        "sd": baseline["I_SD"].to_numpy(dtype=float),
        "title": "Infected Population",
        "ylabel": "Infected Individuals",
    },
    "Removed": {
        "grid": grid_removed,
        "sir": sir["R_SIR"].to_numpy(),
        # The aggregate stores separate R and D standard deviations but
        # not their covariance. Do not combine them as if independent.
        "sd": None,
        "title": "Removed Population",
        "ylabel": "Recovered + Dead Individuals",
    },
}

for name, data in plot_data.items():

    fig, ax = plt.subplots(figsize=(12, 7))

    ax.plot(
        days,
        data["grid"],
        linewidth=2.2,
        label="Spatial grid model (10-seed mean)",
    )

    if data["sd"] is not None:
        ax.fill_between(
            days,
            np.maximum(data["grid"] - data["sd"], 0),
            data["grid"] + data["sd"],
            alpha=0.15,
            label="Grid model ±1 SD",
        )

    ax.plot(
        days,
        data["sir"],
        linestyle="--",
        linewidth=2.2,
        label="Calibrated deterministic SIR",
    )

    ax.set_title(f"{data['title']}: Grid Model vs SIR")
    ax.set_xlabel("Simulation Day")
    ax.set_ylabel(data["ylabel"])
    ax.grid(True, alpha=0.25)
    ax.legend()

    fig.tight_layout()

    path = OUTPUT / f"MT26009_E_{name}_grid_vs_SIR.png"
    fig.savefig(path, dpi=300, bbox_inches="tight")
    plt.close(fig)

    print(f"Saved: {path}")

# ------------------------------------------------------------
# Print results
# ------------------------------------------------------------

print("\nSTANDARD SIR COMPARISON COMPLETE")
print("--------------------------------")
print(f"Observation days: {days[0]} to {days[-1]}")
print(f"Number of observations: {len(days)}")
print(f"Fitted beta: {fitted_beta:.8f}")
print(f"Gamma: {GAMMA:.8f}")
print(f"Fitted R0: {fitted_beta / GAMMA:.6f}")

print("\nSIR error metrics against grid-model means:")

for compartment, values in metrics.items():
    print(f"\n{compartment}")
    for key, value in values.items():
        print(f"  {key}: {value:.4f}")

print("\nFinal-day comparison:")
print(comparison.iloc[-1].to_string())

print("\nOutput files:")
print(comparison_path)
print(metrics_path)
print(parameters_path)
print(OUTPUT)