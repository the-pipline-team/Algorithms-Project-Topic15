#include "kmp.h"

using namespace std;

static vector<int> buildLPS(const string& pattern)
{
    vector<int> lps(pattern.size(), 0);

    int len = 0;
    int i = 1;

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
                len = lps[len - 1];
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
        return matches;

    vector<int> lps = buildLPS(pattern);

    int i = 0;
    int j = 0;

    while (i < text.size())
    {
        if (text[i] == pattern[j])
        {
            i++;
            j++;
        }

        if (j == pattern.size())
        {
            matches.push_back(i - j);
            j = lps[j - 1];
        }
        else if (i < text.size() && text[i] != pattern[j])
        {
            if (j != 0)
                j = lps[j - 1];
            else
                i++;
        }
    }

    return matches;
}