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
    src/bmh.cpp
    src/aho_corasick.cpp
)

# Enable testing
enable_testing()

# KMP tests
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

# BMH tests
add_executable(
    test_bmh
    tests/test_bmh.cpp
    src/bmh.cpp
)

target_include_directories(
    test_bmh
    PRIVATE include
)

add_test(
    NAME bmh
    COMMAND test_bmh
)

# Aho-Corasick tests
add_executable(
    test_aho
    tests/test_aho.cpp
    src/aho_corasick.cpp
)

target_include_directories(
    test_aho
    PRIVATE include
)

add_test(
    NAME aho
    COMMAND test_aho
)
