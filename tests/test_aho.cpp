// Tests for AhoCorasick. Returns 0 if all tests pass, 1 otherwise (works with ctest).
#include <algorithm>
#include <iostream>
#include <random>
#include <string>
#include <vector>

#include "aho_corasick.h"

using namespace std;

using Matches = vector<pair<int, int>>; // (patternId, startPosition)

static bool allPassed = true;

// Brute-force reference: checks every position for every pattern.
static Matches naiveMultiSearch(const string& text, const vector<string>& patterns)
{
    Matches matches;
    for (size_t id = 0; id < patterns.size(); id++)
    {
        const string& p = patterns[id];
        if (p.empty())
            continue;
        for (size_t i = 0; i + p.size() <= text.size(); i++)
            if (text.compare(i, p.size(), p) == 0)
                matches.push_back({static_cast<int>(id), static_cast<int>(i)});
    }
    sort(matches.begin(), matches.end());
    return matches;
}

static void printMatches(const Matches& m)
{
    for (const auto& p : m)
        cout << " (" << p.first << "," << p.second << ")";
    cout << '\n';
}

static void checkExact(const string& name, AhoCorasick& ac, const string& text, Matches expected)
{
    Matches actual = ac.search(text);
    sort(actual.begin(), actual.end());
    sort(expected.begin(), expected.end());

    if (actual != expected)
    {
        allPassed = false;
        cout << "FAIL: " << name << "\n  expected:";
        printMatches(expected);
        cout << "  got:     ";
        printMatches(actual);
        return;
    }
    cout << "PASS: " << name << '\n';
}

static void fixedTests()
{
    {
        AhoCorasick ac;
        ac.addPattern("he", 0);
        ac.addPattern("she", 1);
        ac.addPattern("his", 2);
        ac.addPattern("hers", 3);
        ac.buildFailureLinks();
        checkExact("classic example", ac, "ushers", {{0, 2}, {1, 1}, {3, 2}});
    }
    {
        AhoCorasick ac;
        ac.addPattern("aa", 0);
        checkExact("overlapping matches", ac, "aaaa", {{0, 0}, {0, 1}, {0, 2}});
    }
    {
        AhoCorasick ac;
        ac.addPattern("مصر", 0);
        ac.addPattern("البرمجة", 1);
        // "البرمجة" = 14 bytes, then " في " = 6 bytes, so "مصر" starts at byte 20.
        checkExact("arabic utf8", ac, "البرمجة في مصر", {{1, 0}, {0, 20}});
    }
    {
        AhoCorasick ac;
        ac.addPattern("مصر", 0);
        ac.addPattern("مصر العربية", 1);
        checkExact("arabic nested patterns", ac, "جمهورية مصر العربية", {{0, 15}, {1, 15}});
    }
    {
        AhoCorasick ac;
        ac.addPattern("xyz", 0);
        checkExact("no match", ac, "abcdef", {});
    }
    {
        AhoCorasick ac;
        ac.addPattern("abc", 0);
        checkExact("empty text", ac, "", {});
    }
    {
        AhoCorasick ac;
        ac.addPattern("", 0);
        ac.addPattern("b", 1);
        checkExact("empty pattern ignored", ac, "ab", {{1, 1}});
    }
    {
        AhoCorasick ac;
        ac.addPattern("abcdef", 0);
        checkExact("pattern longer than text", ac, "abc", {});
    }
    {
        AhoCorasick ac;
        ac.addPattern("def", 0);
        checkExact("match at end", ac, "abcdef", {{0, 3}});
    }
    {
        AhoCorasick ac;
        ac.addPattern("ab", 0);
        ac.addPattern("ab", 1);
        checkExact("same pattern, two ids", ac, "ab", {{0, 0}, {1, 0}});
    }
    {
        AhoCorasick ac;
        ac.addPattern("ab", 0);
        ac.addPattern("b", 1);
        ac.buildFailureLinks();
        ac.buildFailureLinks();
        checkExact("build called twice", ac, "ab", {{0, 0}, {1, 1}});
    }
    {
        AhoCorasick ac;
        ac.addPattern("ab", 0);
        ac.addPattern("b", 1);
        checkExact("before adding", ac, "ab", {{0, 0}, {1, 1}});
        ac.addPattern("x", 2);
        checkExact("add pattern after search", ac, "abx", {{0, 0}, {1, 1}, {2, 2}});
    }
}

// Random texts and 1-5 random patterns, compared with brute force.
static void randomTests(const string& name, const vector<string>& alphabet,
                        int iterations, int maxTextLen, int maxPatternLen)
{
    mt19937 rng(42); // fixed seed for reproducibility

    auto randomString = [&](int length) {
        string s;
        for (int i = 0; i < length; i++)
            s += alphabet[rng() % alphabet.size()];
        return s;
    };

    for (int test = 0; test < iterations; test++)
    {
        string text = randomString(static_cast<int>(rng() % (maxTextLen + 1)));

        vector<string> patterns;
        int patternCount = static_cast<int>(rng() % 5) + 1;
        for (int p = 0; p < patternCount; p++)
            patterns.push_back(randomString(static_cast<int>(rng() % maxPatternLen) + 1));

        AhoCorasick ac;
        for (size_t id = 0; id < patterns.size(); id++)
            ac.addPattern(patterns[id], static_cast<int>(id));

        Matches actual = ac.search(text);
        sort(actual.begin(), actual.end());
        Matches expected = naiveMultiSearch(text, patterns);

        if (actual != expected)
        {
            allPassed = false;
            cout << "FAIL: random " << name << " #" << test << " text=\"" << text << "\"\n  expected:";
            printMatches(expected);
            cout << "  got:     ";
            printMatches(actual);
            return; // one example is enough
        }
    }
    cout << "PASS: random " << name << '\n';
}

int main()
{
    fixedTests();
    randomTests("english", {"a", "b", "c"}, 5000, 30, 5);
    randomTests("arabic", {"م", "ص", "ر"}, 5000, 20, 3);
    randomTests("bytes", {"\xfe", "\xff", "a"}, 5000, 30, 4); // negative char values

    if (!allPassed)
        return 1;

    cout << "All Aho-Corasick tests passed.\n";
    return 0;
}
