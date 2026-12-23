
# Author: Abhiyanshu Anand

cmake_minimum_required(VERSION 3.16)

project(pandemic_simulation LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Threads REQUIRED)

function(configure_target target)
    target_include_directories(${target} PRIVATE include)
    target_link_libraries(${target} PRIVATE Threads::Threads)

    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
    else()
        target_compile_options(
            ${target} PRIVATE
            -Wall -Wextra -Wpedantic
        )
    endif()
endfunction()

# Main executable.
add_executable(pandemic_simulation
    src/main.cpp
    src/model.cpp
    src/random.cpp
    src/simulation.cpp
    src/runner.cpp
    src/parallel.cpp
    src/output.cpp
    src/snapshot.cpp
    src/sweep.cpp
)

configure_target(pandemic_simulation)

enable_testing()

# Random tests.
add_executable(test_random
    tests/test_random.cpp
    src/random.cpp
)

configure_target(test_random)

add_test(
    NAME Random_Tests
    COMMAND test_random
)

# Model tests.
add_executable(test_model
    tests/test_model.cpp
    src/model.cpp
)

configure_target(test_model)

add_test(
    NAME Model_Tests
    COMMAND test_model
)

# Sequential simulation tests.
add_executable(test_simulation
    tests/test_simulation.cpp
    src/model.cpp
    src/random.cpp
    src/simulation.cpp
)

configure_target(test_simulation)

add_test(
    NAME Simulation_Tests
    COMMAND test_simulation
)

# Sequential runner tests.
add_executable(test_runner
    tests/test_runner.cpp
    src/model.cpp
    src/random.cpp
    src/simulation.cpp
    src/runner.cpp
    src/parallel.cpp
    src/output.cpp
)

configure_target(test_runner)

add_test(
    NAME Runner_Tests
    COMMAND test_runner
)

# Output and checksum tests.
add_executable(test_output
    tests/test_output.cpp
    src/model.cpp
    src/random.cpp
    src/simulation.cpp
    src/runner.cpp
    src/parallel.cpp
    src/output.cpp
)

configure_target(test_output)

add_test(
    NAME Output_Tests
    COMMAND test_output
)

# Parallel simulation equivalence tests.
add_executable(test_parallel
    tests/test_parallel.cpp
    src/model.cpp
    src/random.cpp
    src/simulation.cpp
    src/parallel.cpp
)

configure_target(test_parallel)

add_test(
    NAME Parallel_Tests
    COMMAND test_parallel
)

add_executable(test_partition
    tests/test_partition.cpp
    src/model.cpp
    src/random.cpp
    src/simulation.cpp
    src/parallel.cpp
)

configure_target(test_partition)

add_test(
    NAME Partition_Tests
    COMMAND test_partition
)
# Multi-day parallel runner tests (persistent thread-pool reuse).
add_executable(test_parallel_runner
    tests/test_parallel_runner.cpp
    src/model.cpp
    src/random.cpp
    src/simulation.cpp
    src/runner.cpp
    src/parallel.cpp
    src/output.cpp
)

configure_target(test_parallel_runner)

add_test(
    NAME Parallel_Runner_Tests
    COMMAND test_parallel_runner
)

# Thread-per-day implementation tests.
add_executable(test_thread_per_day
    tests/test_thread_per_day.cpp
    src/model.cpp
    src/random.cpp
    src/simulation.cpp
    src/runner.cpp
    src/parallel.cpp
    src/output.cpp
)
configure_target(test_thread_per_day)
add_test(NAME Thread_Per_Day_Tests COMMAND test_thread_per_day)

# Blocking and asynchronous PPM snapshot tests.
add_executable(test_snapshot
    tests/test_snapshot.cpp
    src/snapshot.cpp
)
configure_target(test_snapshot)
add_test(NAME Snapshot_Tests COMMAND test_snapshot)

# Asynchronous parameter-sweep tests.
add_executable(test_sweep
    tests/test_sweep.cpp
    src/sweep.cpp
    src/model.cpp
    src/random.cpp
    src/simulation.cpp
    src/runner.cpp
    src/parallel.cpp
    src/output.cpp
)
configure_target(test_sweep)
add_test(NAME Sweep_Tests COMMAND test_sweep)
