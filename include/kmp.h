#pragma once

#include <string>
#include <vector>

/*
 * KMP (Knuth-Morris-Pratt) string matching algorithm.
 *
 * Returns the starting positions of all matches
 * of pattern inside text.
 */
std::vector<int> kmpSearch(
    const std::string& text,
    const std::string& pattern
);