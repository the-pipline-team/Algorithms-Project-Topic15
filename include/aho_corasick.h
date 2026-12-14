#pragma once

#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

/*
 * Aho-Corasick multi-pattern string matching.
 *
 * Usage:
 *   AhoCorasick ac;
 *   ac.addPattern("he", 0);
 *   ac.addPattern("she", 1);
 *   auto matches = ac.search("ushers");   // {(1,1), (0,2)}
 *
 * - Works on bytes, so UTF-8 text (Arabic or English) is matched byte by byte.
 * - search() returns (patternId, startPosition) pairs; positions are byte offsets.
 * - Overlapping matches are reported.
 * - Empty patterns are ignored. Pattern ids must be >= 0.
 * - Patterns may be added at any time; the automaton is rebuilt when needed.
 *
 * Complexity: building O(M) node visits with a hash map per node,
 * search O(n + z), where M = total pattern length, n = text length,
 * z = number of matches.
 */
class AhoCorasick
{
public:
    AhoCorasick();

    void addPattern(const std::string& pattern, int patternId);

    // Builds failure links. Called automatically by search() if needed.
    void buildFailureLinks();

    // Returns (patternId, startPosition) for every match.
    std::vector<std::pair<int, int>> search(const std::string& text);

private:
    struct Node
    {
        std::unordered_map<char, int> next; // trie edges
        int fail = 0;                       // failure link
        std::vector<int> own;               // patterns that end exactly at this node
        std::vector<int> output;            // own + patterns from the failure chain
    };

    std::vector<Node> trie;                 // trie[0] is the root
    std::vector<std::size_t> patternLengths; // indexed by pattern id
    bool built = false;
};
