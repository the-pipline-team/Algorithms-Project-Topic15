#include "aho_corasick.h"

#include <queue>

using namespace std;

AhoCorasick::AhoCorasick()
{
    trie.emplace_back();
}

void AhoCorasick::addPattern(
    const string& pattern,
    int patternId)
{
    if (pattern.empty())
    {
        return;
    }

    if (patternId >= static_cast<int>(patternLengths.size()))
    {
        patternLengths.resize(patternId + 1);
    }

    patternLengths[patternId] = pattern.size();

    int current = 0;

    for (char c : pattern)
    {
        if (!trie[current].next.count(c))
        {
            trie[current].next[c] =
                static_cast<int>(trie.size());

            trie.emplace_back();
        }

        current = trie[current].next[c];
    }

    trie[current].output.push_back(patternId);

    built = false;
}

/*
 * Build failure links and merge outputs
 * from suffix states.
 */
void AhoCorasick::buildFailureLinks()
{
    queue<int> q;

    for (const auto& edge : trie[0].next)
    {
        int child = edge.second;

        trie[child].fail = 0;

        q.push(child);
    }

    while (!q.empty())
    {
        int current = q.front();
        q.pop();

        for (const auto& edge : trie[current].next)
        {
            char c = edge.first;
            int nextNode = edge.second;

            int failState = trie[current].fail;

            while (
                failState != 0 &&
                !trie[failState].next.count(c))
            {
                failState =
                    trie[failState].fail;
            }

            if (trie[failState].next.count(c))
            {
                failState =
                    trie[failState].next[c];
            }

            trie[nextNode].fail =
                failState;

            /*
             * Merge outputs from the
             * failure state.
             */
            for (int id :
                 trie[failState].output)
            {
                trie[nextNode]
                    .output
                    .push_back(id);
            }

            q.push(nextNode);
        }
    }

    built = true;
}

vector<pair<int, int>> AhoCorasick::search(
    const string& text)
{
    vector<pair<int, int>> matches;

    if (!built)
    {
        buildFailureLinks();
    }

    int state = 0;

    for (size_t i = 0; i < text.size(); i++)
    {
        char c = text[i];

        while (
            state != 0 &&
            !trie[state].next.count(c))
        {
            state =
                trie[state].fail;
        }

        if (trie[state].next.count(c))
        {
            state =
                trie[state].next[c];
        }

        for (int patternId :
             trie[state].output)
        {
            int startPosition =
                static_cast<int>(i)
                - static_cast<int>(
                    patternLengths[patternId])
                + 1;

            matches.push_back(
            {
                patternId,
                startPosition
            });
        }
    }

    return matches;
}