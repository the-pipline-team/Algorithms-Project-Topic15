cmake_minimum_required(VERSION 3.10)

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

# Tests
enable_testing()

add_executable(test_kmp tests/test_kmp.cpp src/kmp.cpp)
add_test(NAME kmp COMMAND test_kmp)

add_executable(test_bmh tests/test_bmh.cpp src/bmh.cpp)
add_test(NAME bmh COMMAND test_bmh)

add_executable(test_aho tests/test_aho.cpp src/aho_corasick.cpp)
add_test(NAME aho COMMAND test_aho)
