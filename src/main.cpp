/*
 * Command-line front end for the three string matching algorithms.
 *
 * Usage:
 *   ./string_matching <text_file> <patterns_file> [algorithm]
 *
 *   text_file      text to search in (UTF-8, English or Arabic)
 *   patterns_file  one pattern per line (UTF-8); empty lines are skipped
 *   algorithm      kmp | bmh | ac | all   (default: all)
 *
 * Files are read as raw bytes, so UTF-8 Arabic text is matched exactly.
 * A UTF-8 BOM is removed and Windows line endings (\r\n) are handled.
 * Reported positions are byte offsets into the text, as returned by the
 * algorithms.
 */
#include <fstream>
#include <iostream>
#include <iterator>
#include <limits>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "aho_corasick.h"
#include "bmh.h"
#include "kmp.h"

using namespace std;

static void printUsage(const char* program)
{
    cerr << "Usage: " << program << " <text_file> <patterns_file> [algorithm]\n"
         << "  algorithm: kmp | bmh | ac | all (default: all)\n";
}

static void stripBom(string& s)
{
    if (s.size() >= 3 && s.compare(0, 3, "\xEF\xBB\xBF") == 0)
        s.erase(0, 3);
}

// Reads the whole file as bytes. Returns false if it cannot be opened.
static bool readFile(const string& path, string& content)
{
    ifstream in(path, ios::binary);
    if (!in)
        return false;
    try
    {
        content.assign(istreambuf_iterator<char>(in), istreambuf_iterator<char>());
    }
    catch (const ios_base::failure&) // e.g. the path is a directory
    {
        return false;
    }
    stripBom(content);
    return true;
}

// Reads one pattern per line, skipping empty lines.
static bool readPatterns(const string& path, vector<string>& patterns)
{
    string content;
    if (!readFile(path, content))
        return false;

    istringstream lines(content);
    string line;
    while (getline(lines, line))
    {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (!line.empty())
            patterns.push_back(line);
    }
    return true;
}

// positions[i] holds the match positions of patterns[i].
static void printResults(const string& name, const vector<string>& patterns,
                         const vector<vector<size_t>>& positions)
{
    size_t total = 0;
    for (const auto& p : positions)
        total += p.size();

    cout << "Algorithm: " << name << '\n';
    cout << "Total matches: " << total << '\n';
    for (size_t i = 0; i < patterns.size(); i++)
    {
        cout << "Pattern \"" << patterns[i] << "\" found at positions: [";
        for (size_t j = 0; j < positions[i].size(); j++)
        {
            if (j > 0)
                cout << ", ";
            cout << positions[i][j];
        }
        cout << "]\n";
    }
    cout << '\n';
}

static vector<vector<size_t>> runSingle(vector<size_t> (*search)(const string&, const string&),
                                     const string& text, const vector<string>& patterns)
{
    vector<vector<size_t>> positions;
    positions.reserve(patterns.size());
    for (const string& p : patterns)
        positions.push_back(search(text, p));
    return positions;
}

static vector<vector<size_t>> runAho(const string& text, const vector<string>& patterns)
{
    AhoCorasick ac;
    for (size_t i = 0; i < patterns.size(); i++)
        ac.addPattern(patterns[i], static_cast<int>(i));

    vector<vector<size_t>> positions(patterns.size());
    // Matches come out in text order, so each pattern's list is already sorted.
    for (const auto& match : ac.search(text))
        positions[static_cast<size_t>(match.first)].push_back(match.second);
    return positions;
}

int main(int argc, char* argv[])
{
    if (argc < 3 || argc > 4)
    {
        printUsage(argv[0]);
        return 1;
    }

    const string textPath = argv[1];
    const string patternsPath = argv[2];
    const string algorithm = (argc == 4) ? argv[3] : "all";

    if (algorithm != "kmp" && algorithm != "bmh" && algorithm != "ac" && algorithm != "all")
    {
        cerr << "Error: unknown algorithm \"" << algorithm << "\"\n";
        printUsage(argv[0]);
        return 1;
    }

    string text;
    if (!readFile(textPath, text))
    {
        cerr << "Error: cannot open text file \"" << textPath << "\"\n";
        return 1;
    }

    vector<string> patterns;
    if (!readPatterns(patternsPath, patterns))
    {
        cerr << "Error: cannot open patterns file \"" << patternsPath << "\"\n";
        return 1;
    }
    if (patterns.empty())
    {
        cerr << "Error: patterns file \"" << patternsPath << "\" contains no patterns\n";
        return 1;
    }

    if (patterns.size() > static_cast<size_t>(numeric_limits<int>::max()))
    {
        cerr << "Error: too many patterns for integer pattern IDs\n";
        return 1;
    }

    cout << "Text: " << textPath << " (" << text.size() << " bytes)\n";
    cout << "Patterns: " << patterns.size() << " from " << patternsPath << '\n';
    cout << "Positions are byte offsets into the text.\n\n";

    const bool all = (algorithm == "all");
    if (all || algorithm == "kmp")
        printResults("KMP", patterns, runSingle(kmpSearch, text, patterns));
    if (all || algorithm == "bmh")
        printResults("BMH", patterns, runSingle(bmhSearch, text, patterns));
    if (all || algorithm == "ac")
        printResults("Aho-Corasick", patterns, runAho(text, patterns));

    if (!cout.flush())
    {
        cerr << "Error: cannot write search results to standard output\n";
        return 1;
    }
    return 0;
}
