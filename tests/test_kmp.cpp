#include <iostream>
#include <vector>
#include <string>
#include <random>

#include "kmp.h"

using namespace std;

/*
 * Simple brute-force search used to validate KMP.
 */
vector<int> naiveSearch(
    const string& text,
    const string& pattern)
{
    vector<int> matches;

    if (pattern.empty())
    {
        return matches;
    }

    for (size_t i = 0; i + pattern.size() <= text.size(); i++)
    {
        bool found = true;

        for (size_t j = 0; j < pattern.size(); j++)
        {
            if (text[i + j] != pattern[j])
            {
                found = false;
                break;
            }
        }

        if (found)
        {
            matches.push_back(static_cast<int>(i));
        }
    }

    return matches;
}

bool checkTest(
    const string& testName,
    const string& text,
    const string& pattern,
    const vector<int>& expected)
{
    vector<int> actual = kmpSearch(text, pattern);

    if (actual != expected)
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

    allPassed &= checkTest(
        "basic match",
        "abcabcabc",
        "abc",
        {0, 3, 6});

    allPassed &= checkTest(
        "overlapping match",
        "aaaa",
        "aa",
        {0, 1, 2});

    allPassed &= checkTest(
        "no match",
        "abcdef",
        "xyz",
        {});

    allPassed &= checkTest(
        "empty pattern",
        "abcdef",
        "",
        {});

    allPassed &= checkTest(
        "empty text",
        "",
        "abc",
        {});

    allPassed &= checkTest(
        "pattern longer than text",
        "abc",
        "abcdef",
        {});

    allPassed &= checkTest(
        "match at end",
        "abcdef",
        "def",
        {3});

    allPassed &= checkTest(
        "arabic utf8",
        "في مصر",
        "مصر",
        {5});

    // Randomized validation against brute-force search
    mt19937 rng(42);

    const string alphabet = "abc";

    for (int test = 0; test < 1000; test++)
    {
        string text;
        string pattern;

        int textLen = rng() % 30;
        int patternLen = rng() % 8 + 1;

        for (int i = 0; i < textLen; i++)
        {
            text += alphabet[rng() % alphabet.size()];
        }

        for (int i = 0; i < patternLen; i++)
        {
            pattern += alphabet[rng() % alphabet.size()];
        }

        if (kmpSearch(text, pattern) != naiveSearch(text, pattern))
        {
            cout << "FAIL: random test " << test << endl;
            return 1;
        }
    }

    cout << "PASS: randomized tests" << endl;

    if (!allPassed)
    {
        return 1;
    }

    cout << "All KMP tests passed." << endl;

    return 0;
}