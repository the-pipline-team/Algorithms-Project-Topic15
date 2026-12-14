#include <algorithm>
#include <iostream>
#include <random>
#include <string>
#include <vector>

#include "aho_corasick.h"

using namespace std;

/*
 * Naive multi-pattern search.
 * Returns (patternId, startPosition).
 */
vector<pair<int, int>> naiveMultiSearch(
    const string& text,
    const vector<string>& patterns)
{
    vector<pair<int, int>> matches;

    for (size_t patternId = 0;
         patternId < patterns.size();
         patternId++)
    {
        const string& pattern =
            patterns[patternId];

        if (pattern.empty())
        {
            continue;
        }

        for (size_t i = 0;
             i + pattern.size() <= text.size();
             i++)
        {
            bool found = true;

            for (size_t j = 0;
                 j < pattern.size();
                 j++)
            {
                if (text[i + j] != pattern[j])
                {
                    found = false;
                    break;
                }
            }

            if (found)
            {
                matches.push_back(
                {
                    static_cast<int>(
                        patternId),
                    static_cast<int>(i)
                });
            }
        }
    }

    sort(matches.begin(),
         matches.end());

    return matches;
}

bool checkExact(
    const string& testName,
    AhoCorasick& ac,
    const string& text,
    vector<pair<int, int>> expected)
{
    auto actual =
        ac.search(text);

    sort(actual.begin(),
         actual.end());

    sort(expected.begin(),
         expected.end());

    if (actual != expected)
    {
        cout << "FAIL: "
             << testName
             << endl;

        return false;
    }

    cout << "PASS: "
         << testName
         << endl;

    return true;
}

int main()
{
    bool allPassed = true;

    /*
     * Classic Aho-Corasick example
     */
    {
        AhoCorasick ac;

        ac.addPattern("he", 0);
        ac.addPattern("she", 1);
        ac.addPattern("his", 2);
        ac.addPattern("hers", 3);

        ac.buildFailureLinks();

        allPassed &= checkExact(
            "classic example",
            ac,
            "ushers",
            {
                {0, 2},
                {1, 1},
                {3, 2}
            });
    }

    /*
     * Overlapping matches
     */
    {
        AhoCorasick ac;

        ac.addPattern("aa", 0);

        ac.buildFailureLinks();

        allPassed &= checkExact(
            "overlapping matches",
            ac,
            "aaaa",
            {
                {0, 0},
                {0, 1},
                {0, 2}
            });
    }

    /*
     * Arabic UTF-8
     */
    {
        AhoCorasick ac;

        ac.addPattern("مصر", 0);
        ac.addPattern("البرمجة", 1);

        ac.buildFailureLinks();

        allPassed &= checkExact(
            "arabic utf8",
            ac,
            "البرمجة في مصر",
            {
                {1, 0},
                {0, 20}
            });
    }

    /*
     * No match
     */
    {
        AhoCorasick ac;

        ac.addPattern("xyz", 0);

        ac.buildFailureLinks();

        allPassed &= checkExact(
            "no match",
            ac,
            "abcdef",
            {});
    }

    /*
     * Randomized validation:
     * multiple patterns
     * English alphabet
     */
    {
        mt19937 rng(42);

        const string alphabet =
            "abc";

        for (int test = 0;
             test < 1000;
             test++)
        {
            string text;

            int textLen =
                rng() % 30 + 1;

            for (int i = 0;
                 i < textLen;
                 i++)
            {
                text +=
                    alphabet[
                        rng() %
                        alphabet.size()];
            }

            vector<string> patterns;

            int patternCount =
                rng() % 5 + 1;

            for (int p = 0;
                 p < patternCount;
                 p++)
            {
                string pattern;

                int patternLen =
                    rng() % 5 + 1;

                for (int j = 0;
                     j < patternLen;
                     j++)
                {
                    pattern +=
                        alphabet[
                            rng() %
                            alphabet.size()];
                }

                patterns.push_back(
                    pattern);
            }

            AhoCorasick ac;

            for (size_t i = 0;
                 i < patterns.size();
                 i++)
            {
                ac.addPattern(
                    patterns[i],
                    static_cast<int>(i));
            }

            ac.buildFailureLinks();

            auto actual =
                ac.search(text);

            auto expected =
                naiveMultiSearch(
                    text,
                    patterns);

            sort(actual.begin(),
                 actual.end());

            if (actual != expected)
            {
                cout
                    << "FAIL: randomized english "
                    << test
                    << endl;

                return 1;
            }
        }
    }

    /*
     * Randomized Arabic test
     */
    {
        mt19937 rng(42);

        const vector<string> alphabet =
        {
            "م",
            "ص",
            "ر"
        };

        for (int test = 0;
             test < 500;
             test++)
        {
            string text;

            int textLen =
                rng() % 20 + 1;

            for (int i = 0;
                 i < textLen;
                 i++)
            {
                text += alphabet[
                    rng() %
                    alphabet.size()];
            }

            vector<string> patterns;

            int patternCount =
                rng() % 5 + 1;

            for (int p = 0;
                 p < patternCount;
                 p++)
            {
                string pattern;

                int patternLen =
                    rng() % 3 + 1;

                for (int j = 0;
                     j < patternLen;
                     j++)
                {
                    pattern +=
                        alphabet[
                            rng() %
                            alphabet.size()];
                }

                patterns.push_back(
                    pattern);
            }

            AhoCorasick ac;

            for (size_t i = 0;
                 i < patterns.size();
                 i++)
            {
                ac.addPattern(
                    patterns[i],
                    static_cast<int>(i));
            }

            ac.buildFailureLinks();

            auto actual =
                ac.search(text);

            auto expected =
                naiveMultiSearch(
                    text,
                    patterns);

            sort(actual.begin(),
                 actual.end());

            if (actual != expected)
            {
                cout
                    << "FAIL: randomized arabic "
                    << test
                    << endl;

                return 1;
            }
        }
    }

    cout
        << "PASS: randomized tests"
        << endl;

    if (!allPassed)
    {
        return 1;
    }

    cout
        << "All Aho-Corasick tests passed."
        << endl;

    return 0;
}