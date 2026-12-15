cmake_minimum_required(VERSION 3.20)

project(ArabicStringMatching CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Default to an optimized build
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

add_compile_options(-Wall -Wextra)

include_directories(include)

# Main executable
add_executable(string_matching
    src/main.cpp
    src/kmp.cpp
    src/bmh.cpp
    src/aho_corasick.cpp
)

# Benchmark (writes CSV files to results/csv/)
add_executable(benchmark
    benchmarks/benchmark.cpp
    src/kmp.cpp
    src/bmh.cpp
    src/aho_corasick.cpp
)
target_compile_definitions(benchmark PRIVATE BENCH_ROOT="${PROJECT_SOURCE_DIR}")

# Tests
enable_testing()

add_executable(test_kmp tests/test_kmp.cpp src/kmp.cpp)
add_test(NAME kmp COMMAND test_kmp)

add_executable(test_bmh tests/test_bmh.cpp src/bmh.cpp)
add_test(NAME bmh COMMAND test_bmh)

add_executable(test_aho tests/test_aho.cpp src/aho_corasick.cpp)
add_test(NAME aho COMMAND test_aho)

# Optional integration test uses only the Python standard library.
find_program(PYTHON_EXECUTABLE NAMES python3)
if(PYTHON_EXECUTABLE)
    add_test(NAME analysis_generations COMMAND "${PYTHON_EXECUTABLE}" -B
             "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_analysis.py")
    set_tests_properties(analysis_generations PROPERTIES SKIP_RETURN_CODE 77)
    add_test(NAME cli COMMAND "${PYTHON_EXECUTABLE}"
             "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_cli.py" $<TARGET_FILE:string_matching>)
    add_test(NAME benchmark_inputs COMMAND "${PYTHON_EXECUTABLE}"
             "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_benchmark.py" $<TARGET_FILE:benchmark>)
endif()
