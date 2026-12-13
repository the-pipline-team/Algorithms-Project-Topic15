#pragma once

#include <string>
#include <vector>

/*
 * Boyer-Moore-Horspool string matching algorithm.
 *
 * Returns the starting positions of all matches
 * of pattern inside text.
 */
std::vector<int> bmhSearch(
    const std::string& text,
    const std::string& pattern
);