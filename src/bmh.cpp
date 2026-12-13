#include "bmh.h"

#include <unordered_map>

using namespace std;

vector<int> bmhSearch(
    const string& text,
    const string& pattern)
{
    vector<int> matches;

    if (pattern.empty())
    {
        return matches;
    }

    const size_t m = pattern.size();
    const size_t n = text.size();

    if (m > n)
    {
        return matches;
    }

    /*
     * Build the bad-character shift table.
     * The last character is not included.
     */
    unordered_map<char, size_t> shiftTable;

    if (m > 1)
    {
        for (size_t i = 0; i < m - 1; i++)
        {
            shiftTable[pattern[i]] = m - 1 - i;
        }
    }

    size_t pos = 0;

    while (pos <= n - m)
    {
        /*
         * Compare pattern from right to left.
         */
        long long j = static_cast<long long>(m - 1);

        while (
            j >= 0 &&
            pattern[static_cast<size_t>(j)] ==
            text[pos + static_cast<size_t>(j)])
        {
            j--;
        }

        if (j < 0)
        {
            matches.push_back(
                static_cast<int>(pos));

            /*
             * Move one position to support
             * overlapping matches.
             */
            pos++;
        }
        else
        {
            char lastChar = text[pos + m - 1];

            auto it = shiftTable.find(lastChar);

            if (it != shiftTable.end())
            {
                pos += it->second;
            }
            else
            {
                pos += m;
            }
        }
    }

    return matches;
}