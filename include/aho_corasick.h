#pragma once

#include <string>
#include <unordered_map>
#include <vector>

class AhoCorasick
{
private:

    struct Node
    {
        std::unordered_map<char, int> next;

        int fail = 0;

        std::vector<int> output;
    };

    std::vector<Node> trie;

    // Stores pattern lengths by pattern id.
    std::vector<size_t> patternLengths;

    bool built = false;

public:

    AhoCorasick();

    void addPattern(
        const std::string& pattern,
        int patternId
    );

    void buildFailureLinks();

    /*
     * Returns:
     * (patternId, startPosition)
     */
    std::vector<std::pair<int, int>> search(
        const std::string& text
    );
};