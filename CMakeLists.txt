
# Author: Abhiyanshu Anand
# Roll Number: MT26009

cmake_minimum_required(VERSION 3.16)

project(MT26009_Assignment3 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Threads REQUIRED)

function(configure_mt26009_target target)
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
add_executable(MT26009_Assignment3
    src/MT26009_main.cpp
    src/MT26009_model.cpp
    src/MT26009_random.cpp
    src/MT26009_simulation.cpp
    src/MT26009_runner.cpp
    src/MT26009_parallel.cpp
    src/MT26009_output.cpp
    src/MT26009_snapshot.cpp
    src/MT26009_sweep.cpp
)

configure_mt26009_target(MT26009_Assignment3)

enable_testing()

# Random tests.
add_executable(MT26009_test_random
    tests/MT26009_test_random.cpp
    src/MT26009_random.cpp
)

configure_mt26009_target(MT26009_test_random)

add_test(
    NAME MT26009_Random_Tests
    COMMAND MT26009_test_random
)

# Model tests.
add_executable(MT26009_test_model
    tests/MT26009_test_model.cpp
    src/MT26009_model.cpp
)

configure_mt26009_target(MT26009_test_model)

add_test(
    NAME MT26009_Model_Tests
    COMMAND MT26009_test_model
)

# Sequential simulation tests.
add_executable(MT26009_test_simulation
    tests/MT26009_test_simulation.cpp
    src/MT26009_model.cpp
    src/MT26009_random.cpp
    src/MT26009_simulation.cpp
)

configure_mt26009_target(MT26009_test_simulation)

add_test(
    NAME MT26009_Simulation_Tests
    COMMAND MT26009_test_simulation
)

# Sequential runner tests.
add_executable(MT26009_test_runner
    tests/MT26009_test_runner.cpp
    src/MT26009_model.cpp
    src/MT26009_random.cpp
    src/MT26009_simulation.cpp
    src/MT26009_runner.cpp
    src/MT26009_parallel.cpp
    src/MT26009_output.cpp
)

configure_mt26009_target(MT26009_test_runner)

add_test(
    NAME MT26009_Runner_Tests
    COMMAND MT26009_test_runner
)

# Output and checksum tests.
add_executable(MT26009_test_output
    tests/MT26009_test_output.cpp
    src/MT26009_model.cpp
    src/MT26009_random.cpp
    src/MT26009_simulation.cpp
    src/MT26009_runner.cpp
    src/MT26009_parallel.cpp
    src/MT26009_output.cpp
)

configure_mt26009_target(MT26009_test_output)

add_test(
    NAME MT26009_Output_Tests
    COMMAND MT26009_test_output
)

# Parallel simulation equivalence tests.
add_executable(MT26009_test_parallel
    tests/MT26009_test_parallel.cpp
    src/MT26009_model.cpp
    src/MT26009_random.cpp
    src/MT26009_simulation.cpp
    src/MT26009_parallel.cpp
)

configure_mt26009_target(MT26009_test_parallel)

add_test(
    NAME MT26009_Parallel_Tests
    COMMAND MT26009_test_parallel
)

add_executable(MT26009_test_partition
    tests/MT26009_test_partition.cpp
    src/MT26009_model.cpp
    src/MT26009_random.cpp
    src/MT26009_simulation.cpp
    src/MT26009_parallel.cpp
)

configure_mt26009_target(MT26009_test_partition)

add_test(
    NAME MT26009_Partition_Tests
    COMMAND MT26009_test_partition
)
# Multi-day parallel runner tests (persistent thread-pool reuse).
add_executable(MT26009_test_parallel_runner
    tests/MT26009_test_parallel_runner.cpp
    src/MT26009_model.cpp
    src/MT26009_random.cpp
    src/MT26009_simulation.cpp
    src/MT26009_runner.cpp
    src/MT26009_parallel.cpp
    src/MT26009_output.cpp
)

configure_mt26009_target(MT26009_test_parallel_runner)

add_test(
    NAME MT26009_Parallel_Runner_Tests
    COMMAND MT26009_test_parallel_runner
)

# Thread-per-day implementation tests.
add_executable(MT26009_test_thread_per_day
    tests/MT26009_test_thread_per_day.cpp
    src/MT26009_model.cpp
    src/MT26009_random.cpp
    src/MT26009_simulation.cpp
    src/MT26009_runner.cpp
    src/MT26009_parallel.cpp
    src/MT26009_output.cpp
)
configure_mt26009_target(MT26009_test_thread_per_day)
add_test(NAME MT26009_Thread_Per_Day_Tests COMMAND MT26009_test_thread_per_day)

# Blocking and asynchronous PPM snapshot tests.
add_executable(MT26009_test_snapshot
    tests/MT26009_test_snapshot.cpp
    src/MT26009_snapshot.cpp
)
configure_mt26009_target(MT26009_test_snapshot)
add_test(NAME MT26009_Snapshot_Tests COMMAND MT26009_test_snapshot)

# Asynchronous parameter-sweep tests.
add_executable(MT26009_test_sweep
    tests/MT26009_test_sweep.cpp
    src/MT26009_sweep.cpp
    src/MT26009_model.cpp
    src/MT26009_random.cpp
    src/MT26009_simulation.cpp
    src/MT26009_runner.cpp
    src/MT26009_parallel.cpp
    src/MT26009_output.cpp
)
configure_mt26009_target(MT26009_test_sweep)
add_test(NAME MT26009_Sweep_Tests COMMAND MT26009_test_sweep)
