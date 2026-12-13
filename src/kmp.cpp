#include "kmp.h"

using namespace std;

/*
 * lps[i] stores the length of the longest proper prefix
 * which is also a suffix for pattern[0..i].
 */
static vector<size_t> buildLPS(const string& pattern)
{
    vector<size_t> lps(pattern.size(), 0);

    size_t len = 0;
    size_t i = 1;

    while (i < pattern.size())
    {
        if (pattern[i] == pattern[len])
        {
            len++;
            lps[i] = len;
            i++;
        }
        else
        {
            if (len != 0)
            {
                len = lps[len - 1];
            }
            else
            {
                lps[i] = 0;
                i++;
            }
        }
    }

    return lps;
}

vector<int> kmpSearch(
    const string& text,
    const string& pattern)
{
    vector<int> matches;

    if (pattern.empty())
    {
        return matches;
    }

    vector<size_t> lps = buildLPS(pattern);

    size_t i = 0;
    size_t j = 0;

    while (i < text.size())
    {
        if (text[i] == pattern[j])
        {
            i++;
            j++;
        }

        if (j == pattern.size())
        {
            matches.push_back(
                static_cast<int>(i - j));

            /*
             * Fall back using the LPS table
             * instead of restarting completely.
             */
            j = lps[j - 1];
        }
        else if (
            i < text.size() &&
            text[i] != pattern[j])
        {
            if (j != 0)
            {
                j = lps[j - 1];
            }
            else
            {
                i++;
            }
        }
    }

    return matches;
}