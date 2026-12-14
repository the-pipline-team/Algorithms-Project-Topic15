#include "aho_corasick.h"

#include <queue>
#include <stdexcept>

using namespace std;

AhoCorasick::AhoCorasick()
{
    trie.emplace_back(); // root
}

void AhoCorasick::addPattern(const string& pattern, int patternId)
{
    if (pattern.empty())
        return;

    if (patternId < 0)
        throw invalid_argument("patternId must be >= 0");

    if (static_cast<size_t>(patternId) >= patternLengths.size())
        patternLengths.resize(static_cast<size_t>(patternId) + 1);

    patternLengths[patternId] = pattern.size();

    // Walk down the trie, creating nodes as needed.
    int current = 0;
    for (char c : pattern)
    {
        auto it = trie[current].next.find(c);
        if (it == trie[current].next.end())
        {
            int newNode = static_cast<int>(trie.size());
            trie[current].next[c] = newNode;
            trie.emplace_back(); // may reallocate, so no references are kept
            current = newNode;
        }
        else
        {
            current = it->second;
        }
    }

    trie[current].own.push_back(patternId);
    built = false;
}

/*
 * Builds failure links with a breadth-first search.
 *
 * fail(v) is the longest proper suffix of v's string that is also in the trie.
 * output(v) = own(v) + output(fail(v)), so a node reports every pattern
 * that ends at it, including shorter patterns ("he" inside "she").
 *
 * Outputs are reset from `own` first, so calling this again is safe
 * and does not create duplicate matches.
 */
void AhoCorasick::buildFailureLinks()
{
    for (Node& node : trie)
    {
        node.output = node.own;
        node.fail = 0;
    }

    queue<int> q;

    for (const auto& edge : trie[0].next)
        q.push(edge.second); // depth-1 nodes fail to the root

    while (!q.empty())
    {
        int current = q.front();
        q.pop();

        for (const auto& edge : trie[current].next)
        {
            char c = edge.first;
            int child = edge.second;

            // Follow failure links until a node with an edge on c is found.
            int f = trie[current].fail;
            while (f != 0 && trie[f].next.count(c) == 0)
                f = trie[f].fail;

            auto it = trie[f].next.find(c);
            trie[child].fail = (it != trie[f].next.end()) ? it->second : 0;

            // Parent nodes are processed first (BFS), so this output is final.
            const vector<int>& inherited = trie[trie[child].fail].output;
            trie[child].output.insert(trie[child].output.end(),
                                      inherited.begin(), inherited.end());

            q.push(child);
        }
    }

    built = true;
}

vector<pair<int, int>> AhoCorasick::search(const string& text)
{
    if (!built)
        buildFailureLinks();

    vector<pair<int, int>> matches;
    int state = 0;

    for (size_t i = 0; i < text.size(); i++)
    {
        char c = text[i];

        // On mismatch, fall back along failure links.
        while (state != 0 && trie[state].next.count(c) == 0)
            state = trie[state].fail;

        auto it = trie[state].next.find(c);
        state = (it != trie[state].next.end()) ? it->second : 0;

        // Report every pattern ending at position i.
        for (int patternId : trie[state].output)
        {
            int start = static_cast<int>(i + 1 - patternLengths[patternId]);
            matches.push_back({patternId, start});
        }
    }

    return matches;
}
