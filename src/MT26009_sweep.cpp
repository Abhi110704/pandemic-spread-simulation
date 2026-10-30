
/*
 * Author: Abhiyanshu Anand
 * Roll Number: MT26009
 * Project: CSE600 Assignment 3
 * Description: Bounded asynchronous parameter sweep with completion-order
 *              results, input validation and exception-safe workers.
 */

#include "MT26009_sweep.hpp"
#include "MT26009_runner.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <deque>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <mutex>
#include <stdexcept>
#include <thread>
#include <utility>
#include <vector>

namespace mt26009 {
namespace {

struct Job {
    std::size_t id = 0;
    Parameters params;
    double beta = 0.0;
    double vaccinated = 0.0;
};

struct Completed {
    bool succeeded = false;
    SweepSummary summary;
    SweepFailure failure;
};

// Validates one complete simulation configuration.
void validateJobParameters(const Parameters& p) {
    if (p.N <= 0)
        throw std::invalid_argument("N must be positive.");

    if (p.maxDays <= 0)
        throw std::invalid_argument("days must be positive.");

    if (p.infectiousDays <= 0)
        throw std::invalid_argument("infectious duration must be positive.");

    if (p.threads <= 0 || p.chunks <= 0)
        throw std::invalid_argument(
            "threads and chunks must be positive."
        );

    if (!std::isfinite(p.beta) ||
        p.beta < 0.0 || p.beta > 1.0) {
        throw std::invalid_argument(
            "beta must be finite and in [0,1]."
        );
    }

    if (!std::isfinite(p.mortality) ||
        p.mortality < 0.0 || p.mortality > 1.0) {
        throw std::invalid_argument(
            "mortality must be finite and in [0,1]."
        );
    }

    if (!std::isfinite(p.vaccinatedFraction) ||
        p.vaccinatedFraction < 0.0 ||
        p.vaccinatedFraction > 1.0) {
        throw std::invalid_argument(
            "vaccinated fraction must be finite and in [0,1]."
        );
    }

    if (!std::isfinite(p.maskFactor) ||
        p.maskFactor <= 0.0 || p.maskFactor > 1.0) {
        throw std::invalid_argument(
            "mask must satisfy 0 < mask <= 1."
        );
    }

    if (!std::isfinite(p.lockdownFactor) ||
        p.lockdownFactor < 0.0 ||
        p.lockdownFactor > 1.0) {
        throw std::invalid_argument(
            "lockdown factor must be finite and in [0,1]."
        );
    }

    // Both thresholds must independently lie in [0,1].
    if (!std::isfinite(p.lockdownOn) ||
        !std::isfinite(p.lockdownOff) ||
        p.lockdownOff < 0.0 ||
        p.lockdownOff > 1.0 ||
        p.lockdownOn < 0.0 ||
        p.lockdownOn > 1.0 ||
        p.lockdownOff >= p.lockdownOn) {
        throw std::invalid_argument(
            "Lockdown thresholds must satisfy 0 <= off < on <= 1."
        );
    }

    if (p.initialInfected < 0) {
        throw std::invalid_argument(
            "Initial infected count cannot be negative."
        );
    }

    const std::size_t total = populationSize(p.N);

    const long double vaccinatedExact =
        static_cast<long double>(p.vaccinatedFraction) *
        static_cast<long double>(total);

    const std::size_t vaccinatedCount =
        static_cast<std::size_t>(std::floor(vaccinatedExact));

    const std::size_t infectedCount =
        static_cast<std::size_t>(p.initialInfected);

    if (vaccinatedCount > total ||
        infectedCount > total - vaccinatedCount) {
        throw std::invalid_argument(
            "Vaccination and initial infections exceed population."
        );
    }
}

// Executes one independent simulation.
SweepSummary execute(const Job& job) {
    const SimulationResult sim = job.params.threads > 1
        ? runParallelSimulation(
              job.params,
              job.params.threads,
              job.params.chunks,
              DistributionStrategy::RowStrips,
              false
          )
        : runSequentialSimulation(job.params, false);

    const std::size_t population = populationSize(job.params.N);

    SweepSummary result;

    result.runId = job.id;
    result.beta = job.beta;
    result.vaccinatedFraction = job.vaccinated;
    result.seed = job.params.seed;
    result.daysSimulated = sim.daysSimulated;
    result.totalDeaths = sim.finalCounts.D;

    result.totalInfected =
        sim.finalCounts.I +
        sim.finalCounts.R +
        sim.finalCounts.D;

    for (const DailyResult& day : sim.dailyResults) {
        const double fraction =
            static_cast<double>(day.counts.I) /
            static_cast<double>(population);

        if (fraction > result.peakInfectedFraction) {
            result.peakInfectedFraction = fraction;
            result.peakDay = day.day;
        }
    }

    return result;
}

// Ensures all created worker threads are joined.
//
// During stack unwinding, dispatch is stopped and running jobs
// are allowed to finish before the threads are joined.
class WorkerJoinGuard {
public:
    WorkerJoinGuard(
        std::vector<std::thread>& workers,
        std::mutex& mutex,
        std::condition_variable& cv,
        bool& stopDispatch
    )
        : workers_(workers),
          mutex_(mutex),
          cv_(cv),
          stopDispatch_(stopDispatch) {
    }

    WorkerJoinGuard(const WorkerJoinGuard&) = delete;
    WorkerJoinGuard& operator=(const WorkerJoinGuard&) = delete;

    void joinAll() noexcept {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            stopDispatch_ = true;
        }

        cv_.notify_all();

        for (auto& worker : workers_) {
            if (worker.joinable()) {
                try {
                    worker.join();
                }
                catch (...) {
                    // A joinable thread must never be destroyed.
                    std::terminate();
                }
            }
        }
    }

    ~WorkerJoinGuard() {
        joinAll();
    }

private:
    std::vector<std::thread>& workers_;
    std::mutex& mutex_;
    std::condition_variable& cv_;
    bool& stopDispatch_;
};

} // namespace

SweepReport runParameterSweep(const SweepConfig& cfg) {
    // ---------------------------------------------------------
    // 1. Validate sweep configuration.
    // ---------------------------------------------------------

    if (cfg.betaValues.empty() ||
        cfg.vaccinatedValues.empty()) {
        throw std::invalid_argument(
            "Sweep requires at least one beta and vaccinated value."
        );
    }

    if (cfg.seedCount <= 0 ||
        cfg.concurrency == 0 ||
        cfg.threadsPerRun <= 0 ||
        cfg.chunksPerRun <= 0) {
        throw std::invalid_argument(
            "Sweep seed count, concurrency, per-run threads "
            "and chunks must be positive."
        );
    }

    if (!std::isfinite(cfg.timeLimitSeconds) ||
        cfg.timeLimitSeconds < 0.0) {
        throw std::invalid_argument(
            "Sweep time limit must be finite and non-negative."
        );
    }

    if (cfg.outputFile.empty()) {
        throw std::invalid_argument(
            "Sweep output path cannot be empty."
        );
    }

    const double maximumSeconds =
        std::chrono::duration<double>(
            std::chrono::steady_clock::duration::max()
        ).count();

    if (cfg.timeLimitSeconds > maximumSeconds) {
        throw std::invalid_argument(
            "Sweep time limit is too large."
        );
    }

    Parameters base = cfg.base;

    base.threads = cfg.threadsPerRun;
    base.chunks = cfg.chunksPerRun;

    validateJobParameters(base);

    // ---------------------------------------------------------
    // 2. Calculate total job count safely.
    // ---------------------------------------------------------

    const std::size_t betaCount = cfg.betaValues.size();
    const std::size_t vaccinationCount =
        cfg.vaccinatedValues.size();

    const std::size_t seedCount =
        static_cast<std::size_t>(cfg.seedCount);

    const std::size_t maximumSize =
        std::numeric_limits<std::size_t>::max();

    if (betaCount > maximumSize / vaccinationCount ||
        betaCount * vaccinationCount > maximumSize / seedCount) {
        throw std::length_error(
            "Sweep contains too many jobs."
        );
    }

    const std::size_t totalJobs =
        betaCount * vaccinationCount * seedCount;

    // Prevent seed overflow.
    if (cfg.base.seed >
        std::numeric_limits<std::uint64_t>::max() -
            static_cast<std::uint64_t>(cfg.seedCount - 1)) {
        throw std::overflow_error(
            "Sweep seed range overflows uint64_t."
        );
    }

    // ---------------------------------------------------------
    // 3. Construct and validate every job before starting workers.
    // ---------------------------------------------------------

    std::vector<Job> jobs;
    jobs.reserve(totalJobs);

    std::size_t id = 1;

    for (double beta : cfg.betaValues) {
        if (!std::isfinite(beta) ||
            beta < 0.0 || beta > 1.0) {
            throw std::invalid_argument(
                "Sweep beta values must be finite and in [0,1]."
            );
        }

        for (double vaccinated : cfg.vaccinatedValues) {
            if (!std::isfinite(vaccinated) ||
                vaccinated < 0.0 || vaccinated > 1.0) {
                throw std::invalid_argument(
                    "Sweep vaccinated values must be finite and in [0,1]."
                );
            }

            for (int seedIndex = 0;
                 seedIndex < cfg.seedCount;
                 ++seedIndex) {

                Parameters p = base;

                p.beta = beta;
                p.vaccinatedFraction = vaccinated;

                p.seed = cfg.base.seed +
                    static_cast<std::uint64_t>(seedIndex);

                validateJobParameters(p);

                jobs.push_back({
                    id++,
                    p,
                    beta,
                    vaccinated
                });
            }
        }
    }

    // ---------------------------------------------------------
    // 4. Set up deadline and shared worker state.
    // ---------------------------------------------------------

    const auto start = std::chrono::steady_clock::now();

    const auto deadline = cfg.timeLimitSeconds > 0.0
        ? start + std::chrono::duration_cast<
              std::chrono::steady_clock::duration>(
                  std::chrono::duration<double>(
                      cfg.timeLimitSeconds
                  )
              )
        : std::chrono::steady_clock::time_point::max();

    std::mutex mutex;
    std::condition_variable cv;

    std::deque<Completed> completed;

    std::size_t nextJob = 0;
    std::size_t active = 0;

    bool stopDispatch = false;

    const std::size_t workerCount =
        std::min(cfg.concurrency, jobs.size());

    // ---------------------------------------------------------
    // 5. Prepare CSV before creating workers.
    // ---------------------------------------------------------

    const std::filesystem::path outputPath(cfg.outputFile);

    if (outputPath.has_parent_path()) {
        std::filesystem::create_directories(
            outputPath.parent_path()
        );
    }

    std::ofstream csv(cfg.outputFile);

    if (!csv) {
        throw std::runtime_error(
            "Cannot open sweep CSV: " + cfg.outputFile
        );
    }

    csv << "run_id,beta,vaccinated,seed,peak_infected_fraction,"
           "peak_day,total_infected,total_deaths,days_simulated\n";

    csv << std::setprecision(10);

    csv.flush();

    if (!csv) {
        throw std::runtime_error(
            "Failed while writing sweep CSV header."
        );
    }

    SweepReport report;
    report.totalRuns = jobs.size();

    // Use byte flags instead of vector<bool>.
    // All writes occur under mutex; reads occur after joining.
    std::vector<unsigned char> startedIds(
        jobs.size() + 1,
        0
    );

    std::vector<std::thread> workers;
    workers.reserve(workerCount);

    // Declared after the shared state so its destructor runs
    // before mutex, condition variable and other referenced objects.
    WorkerJoinGuard joinGuard(
        workers,
        mutex,
        cv,
        stopDispatch
    );

    // ---------------------------------------------------------
    // 6. Launch bounded worker threads.
    // ---------------------------------------------------------

    for (std::size_t w = 0; w < workerCount; ++w) {
        workers.emplace_back([&] {
            while (true) {
                Job job;

                {
                    std::lock_guard<std::mutex> lock(mutex);

                    if (stopDispatch ||
                        nextJob >= jobs.size() ||
                        std::chrono::steady_clock::now() >= deadline) {

                        if (std::chrono::steady_clock::now() >= deadline) {
                            stopDispatch = true;
                        }

                        cv.notify_all();
                        return;
                    }

                    job = jobs[nextJob++];

                    startedIds[job.id] = 1;

                    ++active;
                }

                Completed item;

                // A simulation failure is recorded instead of
                // allowing an exception to escape the worker.
                try {
                    item.summary = execute(job);
                    item.succeeded = true;
                }
                catch (const std::exception& error) {
                    item.succeeded = false;
                    item.failure.runId = job.id;
                    item.failure.message = error.what();
                }
                catch (...) {
                    item.succeeded = false;
                    item.failure.runId = job.id;
                    item.failure.message =
                        "Unknown exception during simulation.";
                }

                {
                    std::lock_guard<std::mutex> lock(mutex);

                    completed.push_back(std::move(item));

                    --active;
                }

                cv.notify_one();
            }
        });
    }

    // ---------------------------------------------------------
    // 7. Consume results in completion order.
    // ---------------------------------------------------------

    while (true) {
        Completed item;
        bool haveItem = false;

        {
            std::unique_lock<std::mutex> lock(mutex);

            if (std::chrono::steady_clock::now() >= deadline) {
                stopDispatch = true;
                cv.notify_all();
            }

            cv.wait(lock, [&] {
                return !completed.empty() ||
                    (active == 0 &&
                     (stopDispatch || nextJob >= jobs.size()));
            });

            if (!completed.empty()) {
                item = std::move(completed.front());
                completed.pop_front();

                haveItem = true;
            }
            else if (active == 0 &&
                     (stopDispatch || nextJob >= jobs.size())) {
                break;
            }
        }

        if (!haveItem) {
            continue;
        }

        if (item.succeeded) {
            const SweepSummary& s = item.summary;

            csv << s.runId << ','
                << s.beta << ','
                << s.vaccinatedFraction << ','
                << s.seed << ','
                << s.peakInfectedFraction << ','
                << s.peakDay << ','
                << s.totalInfected << ','
                << s.totalDeaths << ','
                << s.daysSimulated << '\n';

            csv.flush();

            // If writing fails, stack unwinding invokes
            // WorkerJoinGuard and safely joins every worker.
            if (!csv) {
                throw std::runtime_error(
                    "Failed while writing sweep CSV."
                );
            }

            ++report.completedRuns;

            std::cout << "Sweep progress: "
                      << report.completedRuns << '/'
                      << report.totalRuns
                      << " successful (completed run "
                      << s.runId << ").\n";
        }
        else {
            report.failedRuns.push_back(
                std::move(item.failure)
            );

            std::cerr << "Sweep run "
                      << report.failedRuns.back().runId
                      << " failed: "
                      << report.failedRuns.back().message
                      << '\n';
        }
    }

    // ---------------------------------------------------------
    // 8. Join all workers before finalizing the report.
    // ---------------------------------------------------------

    joinGuard.joinAll();

    csv.close();

    if (csv.fail()) {
        throw std::runtime_error(
            "Failed while closing sweep CSV."
        );
    }

    // ---------------------------------------------------------
    // 9. Identify jobs that were never dispatched.
    // ---------------------------------------------------------

    for (std::size_t run = 1; run <= jobs.size(); ++run) {
        if (startedIds[run] == 0) {
            report.missingRunIds.push_back(run);
        }
    }

    // ---------------------------------------------------------
    // 10. Print final summary.
    // ---------------------------------------------------------

    std::cout << "Sweep completed: "
              << report.completedRuns << '/'
              << report.totalRuns
              << " successful.\n";

    std::cout << "Failed runs: "
              << report.failedRuns.size()
              << '\n';

    std::cout << "Not started before deadline: "
              << report.missingRunIds.size()
              << '\n';

    std::cout << "Sweep CSV saved to: "
              << cfg.outputFile
              << '\n';

    return report;
}

} // namespace mt26009
