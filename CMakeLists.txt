cmake_minimum_required(VERSION 3.10)

project(ArabicStringMatching)

set(CMAKE_CXX_STANDARD 17)

include_directories(include)

add_executable(
    string_matching
    src/main.cpp
    src/kmp.cpp
    src/bmh.cpp
    src/aho_corasick.cpp
)