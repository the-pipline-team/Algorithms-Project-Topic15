#include <algorithm>
#include <chrono>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "aho_corasick.h"
#include "bmh.h"
#include "kmp.h"

using namespace std;

string loadFile(const string& path)
{
    ifstream file(path);

    if (!file.is_open())
    {
        throw runtime_error(
            "Cannot open file: " + path);
    }

    stringstream buffer;
    buffer << file.rdbuf();

    return buffer.str();
}

vector<string> loadPatterns(
    const string& path)
{
    vector<string> patterns;
    ifstream file(path);

    string line;

    while (getline(file, line))
    {
        if (!line.empty())
        {
            patterns.push_back(line);
        }
    }

    return patterns;
}

long long median(
    vector<long long>& values)
{
    sort(
        values.begin(),
        values.end());

    return values[
        values.size() / 2];
}

long long benchmarkKMP(
    const string& text,
    const string& pattern,
    size_t& matches)
{
    vector<long long> runs;

    for (int i = 0; i < 5; i++)
    {
        auto start =
            chrono::high_resolution_clock::now();

        auto result =
            kmpSearch(
                text,
                pattern);

        auto end =
            chrono::high_resolution_clock::now();

        matches =
            result.size();

        runs.push_back(
            chrono::duration_cast
            <
                chrono::microseconds
            >
            (
                end - start
            ).count());
    }

    return median(runs);
}

long long benchmarkBMH(
    const string& text,
    const string& pattern,
    size_t& matches)
{
    vector<long long> runs;

    for (int i = 0; i < 5; i++)
    {
        auto start =
            chrono::high_resolution_clock::now();

        auto result =
            bmhSearch(
                text,
                pattern);

        auto end =
            chrono::high_resolution_clock::now();

        matches =
            result.size();

        runs.push_back(
            chrono::duration_cast
            <
                chrono::microseconds
            >
            (
                end - start
            ).count());
    }

    return median(runs);
}

long long benchmarkAho(
    const string& text,
    const string& pattern,
    size_t& matches)
{
    vector<long long> runs;

    for (int i = 0; i < 5; i++)
    {
        AhoCorasick ac;

        ac.addPattern(pattern, 0);

        auto start =
            chrono::high_resolution_clock::now();

        auto result =
            ac.search(text);

        auto end =
            chrono::high_resolution_clock::now();

        matches =
            result.size();

        runs.push_back(
            chrono::duration_cast
            <
                chrono::microseconds
            >
            (
                end - start
            ).count());
    }

    return median(runs);
}

void writeResult(
    ofstream& csv,
    const string& algorithm,
    const string& dataset,
    const string& pattern,
    long long time,
    size_t matches)
{
    csv
        << algorithm << ","
        << dataset << ","
        << pattern << ","
        << pattern.size() << ","
        << time << ","
        << matches
        << "\n";
}

int main()
{
    string text =
        loadFile(
            "datasets/arabic/wikipedia_ar.txt");

    vector<string> patterns =
        loadPatterns(
            "datasets/arabic/patterns_ar.txt");

    ofstream csv(
        "results/csv/results_ar.csv");

    csv
        << "Algorithm,"
        << "Dataset,"
        << "Pattern,"
        << "PatternLength,"
        << "ExecutionTimeMicroseconds,"
        << "Matches\n";

    for (const string& pattern : patterns)
    {
        size_t matches;

        long long kmpTime =
            benchmarkKMP(
                text,
                pattern,
                matches);

        writeResult(
            csv,
            "KMP",
            "Arabic",
            pattern,
            kmpTime,
            matches);

        long long bmhTime =
            benchmarkBMH(
                text,
                pattern,
                matches);

        writeResult(
            csv,
            "BMH",
            "Arabic",
            pattern,
            bmhTime,
            matches);

        long long ahoTime =
            benchmarkAho(
                text,
                pattern,
                matches);

        writeResult(
            csv,
            "Aho",
            "Arabic",
            pattern,
            ahoTime,
            matches);

        cout
            << "Done: "
            << pattern
            << endl;
    }

    cout
        << "\nArabic Benchmark Completed.\n"
        << endl;

    return 0;
}