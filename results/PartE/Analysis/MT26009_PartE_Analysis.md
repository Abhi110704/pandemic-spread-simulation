# Part E — Pandemic Simulation: Experimental Analysis

**Assignment:** CSE600 — Parallel and Asynchronous Simulation of Pandemic Spread
**Student:** Abhiyanshu Anand
**Roll Number:** MT26009

---

## 1. Experimental methodology

Part E evaluates how transmission probability, vaccination, masks, and lockdown affect epidemic progression in the spatial pandemic model.

The population is represented by an N × N grid. Each cell represents one individual. Individuals can be susceptible (S), infected (I), recovered (R), vaccinated (V), or dead (D).

The experiments use stochastic transitions driven by deterministic, seed-based random values. Each experiment is repeated with ten seeds (42–51) to measure variability.

The main natural-extinction experiment uses N = 500, corresponding to a population of 250,000 individuals. Simulations continue until no infected individuals remain. The threshold experiments use the same population size and ten seeds per setting.

For each run, the analysis records:

- Maximum daily infected population and the day on which it occurs.
- Total number of individuals ever infected.
- Final deaths.
- Number of simulated days until extinction.

Results are reported using means and sample standard deviations across seeds.

## 2. Natural-extinction experiments

The first experiment contains seven settings, with ten seeds per setting, for a total of 70 runs.

### 2.1 Results

| Setting | Mean peak infected | SD peak | Mean peak day | Mean total ever infected | Mean deaths | Mean extinction days |
|---|---:|---:|---:|---:|---:|---:|
| Baseline | 6,057.2 | 932.75 | 172.9 | 247,178.8 | 2,455.5 | 666.3 |
| LowBeta | 527.3 | 172.94 | 697.0 | 75,697.9 | 753.2 | 2,615.0 |
| HighBeta | 8,327.4 | 1,204.43 | 140.4 | 249,778.0 | 2,496.5 | 485.2 |
| Vaccination | 1,593.5 | 234.81 | 489.7 | 140,967.5 | 1,412.5 | 1,538.7 |
| Masks | 527.3 | 172.94 | 697.0 | 75,697.9 | 753.2 | 2,615.0 |
| Lockdown | 5,143.1 | 220.71 | 257.1 | 236,589.0 | 2,364.7 | 761.9 |
| Combined | 32.3 | 8.17 | 12.8 | 122.4 | 2.4 | 66.7 |

### 2.2 Interpretation

The baseline experiment produces a substantial epidemic, with approximately 247,179 individuals infected over the course of the simulation.

Increasing transmission probability increases both the peak and total infections. Under HighBeta, the mean peak reaches 8,327.4 individuals, and the mean total ever infected reaches 249,778.

Reducing transmission probability to 0.04 substantially reduces the epidemic size. The mean total ever infected falls to 75,697.9. However, the lower transmission rate also produces a longer epidemic duration, averaging 2,615 days. A longer duration does not necessarily mean a more severe epidemic: in this experiment, the outbreak spreads more slowly and infects fewer individuals.

Vaccination reduces the mean total ever infected to 140,967.5. The lockdown setting produces 236,589 mean total infections, a smaller reduction than vaccination in these particular experiments.

The Combined setting produces the strongest suppression among these seven settings, with a mean peak of 32.3 and mean total infections of 122.4.

### 2.3 Masks and effective transmission

The Masks and LowBeta settings produce identical results in this implementation.

This is expected because the mask setting uses an effective transmission probability equal to the baseline transmission probability multiplied by the mask factor. The Masks experiment uses beta = 0.08 and mask factor = 0.5, giving effective beta = 0.04, matching LowBeta.

The same seed and all other identical parameters therefore reproduce the same trajectories. These results demonstrate equivalence under the implemented effective-beta model, not independent evidence that masks and lowering the base transmission probability are universally equivalent.

## 3. Transmission-rate threshold experiment

The threshold experiment evaluates six transmission probabilities:

β = 0.02, 0.04, 0.06, 0.08, 0.10, and 0.12.

Each setting uses ten seeds, giving 60 beta-sweep runs.

### 3.1 Results

| Beta | Mean peak infected | SD peak | Mean total ever infected | SD total ever infected | Mean deaths |
|---:|---:|---:|---:|---:|---:|
| 0.02 | 26.1 | 4.93 | 63.1 | 25.95 | 1.0 |
| 0.04 | 527.3 | 172.94 | 75,697.9 | 29,730.24 | 753.2 |
| 0.06 | 4,546.9 | 713.38 | 238,698.5 | 149.52 | 2,374.0 |
| 0.08 | 6,057.2 | 932.75 | 247,178.8 | 68.26 | 2,455.5 |
| 0.10 | 7,322.5 | 961.22 | 249,219.0 | 38.95 | 2,471.9 |
| 0.12 | 8,327.4 | 1,204.43 | 249,778.0 | 11.63 | 2,496.5 |

### 3.2 Interpretation

At beta = 0.02, the epidemic remains very small, with a mean of only 63.1 individuals ever infected.

At beta = 0.04, the mean total infections increase to 75,697.9. At beta = 0.06, the mean rises sharply to 238,698.5.

The tested values therefore show a substantial transition between beta = 0.04 and beta = 0.06. This is an empirical transition range for the tested model configuration, not an exact mathematical critical transmission probability.

At higher beta values, the epidemic infects nearly the entire population. The peak infected population also increases consistently across the tested settings.

**Figure references:**

- `results/PartE/Threshold_Experiment_20261031_013547/analysis/plots/MT26009_E_beta_peak.png`
- `results/PartE/Threshold_Experiment_20261031_013547/analysis/plots/MT26009_E_beta_total_infected.png`

## 4. Vaccination threshold experiment

The vaccination experiment uses beta = 0.08 and evaluates vaccination fractions of 0%, 20%, 30%, 40%, 60%, and 80%.

The 0% and 30% settings reuse the corresponding verified natural-extinction experiments. The other settings are evaluated in the threshold experiment. Each setting contains ten seeds.

### 4.1 Results

| Vaccinated fraction | Mean peak infected | SD peak | Mean total ever infected | SD total ever infected | Mean deaths |
|---:|---:|---:|---:|---:|---:|
| 0% | 6,057.2 | 932.75 | 247,178.8 | 68.26 | 2,455.5 |
| 20% | 3,386.4 | 282.68 | 189,170.7 | 275.87 | 1,916.2 |
| 30% | 1,593.5 | 234.81 | 140,967.5 | 1,743.24 | 1,412.5 |
| 40% | 100.3 | 30.42 | 1,534.1 | 775.7 | 15.9 |
| 60% | 31.9 | 7.11 | 83.8 | 21.68 | 0.8 |
| 80% | 17.3 | 1.25 | 19.9 | 2.96 | 0.0 |

### 4.2 Interpretation

Vaccination progressively reduces epidemic size.

The most substantial reduction occurs between 30% and 40% vaccination. Mean total ever infected decreases from 140,967.5 at 30% vaccination to 1,534.1 at 40%.

At 60% vaccination, mean total infections fall further to 83.8. At 80%, the mean is only 19.9.

The results indicate strong epidemic suppression around the 40% vaccination setting under the tested model parameters. However, 40% vaccination does not eliminate transmission, and the observed transition should not be presented as a universal herd-immunity threshold.

**Figure references:**

- `results/PartE/Threshold_Experiment_20261031_013547/analysis/plots/MT26009_E_vaccination_peak.png`
- `results/PartE/Threshold_Experiment_20261031_013547/analysis/plots/MT26009_E_vaccination_total_infected.png`

## 5. Epidemic progression plots

The natural-extinction experiment produces four daily population progression plots:

- `results/PartE/Verified_Natural_Extinction/plots/MT26009_E_S_over_time.png`
- `results/PartE/Verified_Natural_Extinction/plots/MT26009_E_I_over_time.png`
- `results/PartE/Verified_Natural_Extinction/plots/MT26009_E_R_over_time.png`
- `results/PartE/Verified_Natural_Extinction/plots/MT26009_E_D_over_time.png`

These plots show the mean daily susceptible, infected, recovered, and dead populations across seeds.

The aggregation carries each run's final state forward after that run reaches extinction. This allows runs with different extinction times to be compared on a common daily timeline.

## 6. Comparison with the deterministic SIR model

A standard deterministic SIR model is used as a reference:

\[
\frac{dS}{dt}=-\beta\frac{SI}{N}
\]

\[
\frac{dI}{dt}=\beta\frac{SI}{N}-\gamma I
\]

\[
\frac{dR}{dt}=\gamma I
\]

The SIR parameters are fitted against the baseline grid model's mean infected curve over days 0–881.

### 6.1 Fitted parameters

| Parameter | Value |
|---|---:|
| Population | 250,000 |
| Initial susceptible | 249,990 |
| Initial infected | 10 |
| Infectious duration used for gamma | 7 days |
| Gamma | 0.14285714 |
| Fitted beta | 0.18293887 |
| Fitted R0 | 1.28057208 |
| Calibration observations | 882 |

The numerical SIR solution uses SciPy `solve_ivp` with the RK45 method.

### 6.2 Error metrics

| Compartment | RMSE | MAE | NRMSE |
|---|---:|---:|---:|
| Susceptible | 113,080.61 | 102,704.24 | 45.23% |
| Infected | 1,718.03 | 1,208.85 | 29.62% |
| Removed | 112,331.09 | 101,543.55 | 45.45% |

For the removed comparison, the grid model uses recovered plus dead individuals.

### 6.3 Interpretation

The deterministic SIR model does not closely reproduce the final epidemic size of the spatial grid simulation.

The grid model uses local eight-neighbour interactions. Infection therefore depends on spatial proximity and the arrangement of susceptible and infected individuals. The deterministic SIR model assumes homogeneous mixing, where every susceptible individual is represented through a population-level average contact process.

The models also differ in their treatment of infectious duration and stochasticity. These structural differences help explain why fitting beta to the infected curve does not guarantee agreement in susceptible and removed populations.

The SIR comparison should therefore be treated as a reference-model comparison, not as proof that the two models are equivalent.

**Figure references:**

- `results/PartE/Verified_Natural_Extinction/SIR_comparison/MT26009_E_S_grid_vs_SIR.png`
- `results/PartE/Verified_Natural_Extinction/SIR_comparison/MT26009_E_I_grid_vs_SIR.png`
- `results/PartE/Verified_Natural_Extinction/SIR_comparison/MT26009_E_Removed_grid_vs_SIR.png`

Supporting files:

- `results/PartE/Verified_Natural_Extinction/SIR_comparison/MT26009_E_grid_vs_SIR.csv`
- `results/PartE/Verified_Natural_Extinction/SIR_comparison/MT26009_E_SIR_parameters.csv`
- `results/PartE/Verified_Natural_Extinction/SIR_comparison/MT26009_E_SIR_error_metrics.csv`

## 7. Reproducibility and validation

The natural-extinction experiment contains 70 runs: seven settings and ten seeds per setting.

The combined threshold analysis contains 110 run records across 11 summary groups, with ten seeds per group. These records comprise 70 newly simulated runs and 40 reused runs from the verified natural-extinction experiment. The newly simulated runs cover beta = 0.02, 0.06, and 0.10, and vaccination fractions of 20%, 40%, 60%, and 80%. The reused runs provide beta = 0.04, 0.08, and 0.12, and the 30% vaccination setting. The 0% vaccination result is represented by the baseline beta = 0.08 experiment.

Therefore, the threshold dataset is not 110 additional independent simulations. Across the original natural-extinction experiment and the new threshold simulations, there are 140 unique runs in total.

The threshold run manifest and summary files are retained alongside the raw experiment outputs. Population conservation and natural extinction were checked for the verified runs.

The reported standard deviations are sample standard deviations across the ten seeds.

## 8. Limitations

1. Ten seeds per setting provide a useful estimate of variability but do not establish exact theoretical thresholds.
2. The beta transition is only bracketed by the tested values 0.04 and 0.06.
3. The vaccination transition is observed between 30% and 40% for the tested beta and model configuration; it is not a universal herd-immunity percentage.
4. The masks and LowBeta results are identical because both produce the same effective beta under the implemented model.
5. The SIR model uses homogeneous mixing and cannot represent the spatial clustering and local transmission structure of the grid model.
6. Results are specific to the chosen grid size, initial conditions, random seeds, and model parameters.

## 9. Conclusion

The experiments demonstrate that transmission probability and vaccination fraction strongly influence epidemic progression in the spatial model.

Lower transmission probability reduces both peak and total infections, while potentially extending the duration of a small outbreak. Vaccination produces a particularly sharp reduction in epidemic size between 30% and 40% for the tested configuration.

Combining interventions produces the strongest suppression among the original natural-extinction settings.

The deterministic SIR comparison highlights the limitations of homogeneous population-level models when compared with spatially local stochastic simulations.

Overall, Part E demonstrates the use of controlled experiments, repeated random seeds, statistical summaries, visual analysis, and reference-model comparison to evaluate pandemic spread.
