# AI Tool Usage and Prompt Record

**Assignment:** CSE600 — Assignment 3: Parallel and Asynchronous Simulation of Pandemic Spread  
**Student:** Abhiyanshu Anand  
**Roll Number:** MT26009

## 1. AI tool used

ChatGPT (large language model) was used as an assistance tool during the development and documentation of this assignment.

The LLM was used through conversation-based prompts. It was not embedded in the C++ simulator, did not make runtime infection decisions, and is not a dependency of the submitted simulation executable.

## 2. How AI assistance was used

AI assistance was used for the following supporting activities:

- Breaking down the assignment specification into implementation requirements and a development checklist.
- Discussing C++ architecture for the sequential model, double-buffered updates, deterministic random-number generation, parallel workers, and a persistent thread pool.
- Explaining concurrency concepts, partitioning strategies, futures, task completion, and safe asynchronous file writing.
- Reviewing error messages and helping diagnose build, test, and PowerShell scripting problems.
- Designing validation cases and comparing sequential and parallel outputs.
- Structuring benchmark experiments and explaining speedup, efficiency, Karp–Flatt, Amdahl's law, and Gustafson's law.
- Helping organize Part E experiments, statistical summaries, plots, and the comparison with a deterministic SIR reference model.
- Improving README and report clarity.

AI suggestions were treated as assistance, not as proof of correctness. Code was built and executed, tests were run, experiment outputs were inspected, and reported numerical results were checked against generated data.

## 3. Representative prompts used

The following are representative examples reconstructed from the development workflow. They are not presented as verbatim exports of the original chat history.

### Understanding the specification and planning

> Read the assignment specification carefully. Break it down part by part, list every implementation and validation requirement, and help me build a checklist so that no rubric item is missed.

### Designing the simulation

> Help me plan a C++17 implementation of the pandemic grid simulation using current and next grids. Explain how to keep updates deterministic and avoid workers writing to neighbouring cells.

### Parallel implementation and correctness

> Review the thread-per-day and thread-pool approaches. Explain row-strip, square-block, and interleaved-row partitioning, and help design tests that compare every daily result with the sequential reference across different thread counts.

### Asynchronous snapshots and sweeps

> Help me reason about safe asynchronous PPM snapshots with a bounded pending-write queue. The grid must be copied before the write starts, the oldest task must be waited on when the queue is full, and all pending writes must finish before exit.

> Help design a concurrent parameter sweep that processes completed runs in completion order, writes results incrementally, and stops launching new runs after a time limit while allowing already-running runs to finish.

### Testing and debugging

> Analyse this compiler or test output. Identify the actual cause, suggest the smallest safe correction, and give me commands to rebuild and rerun the relevant tests.

### Performance analysis

> Help organize strong-scaling, weak-scaling, chunk-count, execution-mode, and snapshot-I/O experiments. Explain which measurements and statistical summaries are needed, and distinguish measured results from theoretical interpretation.

### Epidemiological analysis

> Help analyse the simulation results across transmission and vaccination settings. Calculate and explain peak infections, total infections, deaths, extinction duration, and variability across seeds. Compare the spatial model with a standard SIR model without claiming that the two models are equivalent.

### Documentation and final review

> Review the assignment deliverables against the specification. Identify missing requirements, unsupported claims, inconsistent paths, and tests that still need evidence. Do not mark a requirement complete unless the available output supports it.

## 4. Human responsibility and verification

The student remained responsible for the submitted work, including:

- Reviewing the assignment requirements and deciding the implementation scope.
- Integrating and adapting code into the project.
- Building and running the C++ application and test suite.
- Running the benchmark and epidemiological experiments.
- Inspecting generated CSV files, plots, and reports.
- Checking numerical summaries and documenting limitations.
- Deciding which AI suggestions to accept, modify, or reject.

The recorded test and experiment results are evidence from the project workflow; an AI-generated explanation alone was not treated as validation.

## 5. Limitations and disclosure

- This document records the categories of assistance and representative prompt examples; it is not a verbatim transcript or a complete prompt-by-prompt audit log.
- AI-generated code or explanations can contain errors and require independent review.
- The simulator's model logic and runtime results come from the submitted C++ implementation and its configured parameters, not from an LLM.
- No claim is made that AI assistance guarantees correctness or performance.

## 6. Declaration

ChatGPT was used as an auxiliary development, debugging, learning, and documentation aid. The student is responsible for understanding, reviewing, testing, and explaining the submitted implementation and results.
