cmake_minimum_required(VERSION 3.10)

project(ArabicStringMatching)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(include)

# Main executable
add_executable(
    string_matching
    src/main.cpp
    src/kmp.cpp
)

# KMP tests
enable_testing()

add_executable(
    test_kmp
    tests/test_kmp.cpp
    src/kmp.cpp
)

target_include_directories(
    test_kmp
    PRIVATE include
)

add_test(
    NAME kmp
    COMMAND test_kmp
)