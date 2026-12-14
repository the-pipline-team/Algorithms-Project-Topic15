#include <iostream>
#include <vector>
#include <string>
#include <random>

#include "aho_corasick.h"

using namespace std;

vector<int> naiveSearch(
    const string& text,
    const string& pattern)
{
    vector<int> matches;

    if (pattern.empty())
    {
        return matches;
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
                static_cast<int>(i));
        }
    }

    return matches;
}

bool check(
    const string& testName,
    AhoCorasick& ac,
    const string& text)
{
    auto matches = ac.search(text);

    if (matches.empty())
    {
        cout << "FAIL: " << testName << endl;
        return false;
    }

    cout << "PASS: " << testName << endl;
    return true;
}

int main()
{
    bool allPassed = true;

    {
        AhoCorasick ac;

        ac.addPattern("he", 0);
        ac.addPattern("she", 1);
        ac.addPattern("his", 2);
        ac.addPattern("hers", 3);

        ac.buildFailureLinks();

        allPassed &= check(
            "classic example",
            ac,
            "ushers");
    }

    {
        AhoCorasick ac;

        ac.addPattern("aa", 0);

        ac.buildFailureLinks();

        allPassed &= check(
            "overlapping matches",
            ac,
            "aaaa");
    }

    {
        AhoCorasick ac;

        ac.addPattern("مصر", 0);
        ac.addPattern("البرمجة", 1);

        ac.buildFailureLinks();

        allPassed &= check(
            "arabic utf8",
            ac,
            "البرمجة في مصر");
    }

    {
        AhoCorasick ac;

        ac.addPattern("computer", 0);
        ac.addPattern("science", 1);
        ac.addPattern("data", 2);

        ac.buildFailureLinks();

        allPassed &= check(
            "multiple patterns",
            ac,
            "computer science and data structures");
    }

    {
        AhoCorasick ac;

        ac.addPattern("xyz", 0);

        ac.buildFailureLinks();

        auto matches = ac.search("abcdef");

        if (!matches.empty())
        {
            cout << "FAIL: no match" << endl;
            allPassed = false;
        }
        else
        {
            cout << "PASS: no match" << endl;
        }
    }

    /*
     * Randomized validation against brute-force search.
     */
    mt19937 rng(42);

    const string alphabet = "abc";

    for (int test = 0; test < 1000; test++)
    {
        string text;
        string pattern;

        int textLen = rng() % 30 + 1;
        int patternLen = rng() % 5 + 1;

        for (int i = 0; i < textLen; i++)
        {
            text += alphabet[rng() % alphabet.size()];
        }

        for (int i = 0; i < patternLen; i++)
        {
            pattern += alphabet[rng() % alphabet.size()];
        }

        AhoCorasick ac;

        ac.addPattern(pattern, 0);
        ac.buildFailureLinks();

        auto ahoMatches = ac.search(text);
        auto naiveMatches = naiveSearch(text, pattern);

        if (ahoMatches.size() != naiveMatches.size())
        {
            cout << "FAIL: randomized test "
                 << test
                 << endl;

            return 1;
        }
    }

    cout << "PASS: randomized tests" << endl;

    if (!allPassed)
    {
        return 1;
    }

    cout << "All Aho-Corasick tests passed."
         << endl;

    return 0;
}