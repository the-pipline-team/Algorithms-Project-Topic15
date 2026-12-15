/*
 * Benchmark for KMP, Boyer-Moore-Horspool and Aho-Corasick
 * on the Arabic and English datasets.
 *
 * Two experiments are run for each language:
 *
 *   1. Single pattern: every algorithm searches for one pattern at a time.
 *      -> results/csv/results_en.csv, results/csv/results_ar.csv,
 *         and both together in results/csv/results_single.csv
 *
 *   2. All patterns: KMP and BMH loop over the whole pattern list, while
 *      Aho-Corasick builds one automaton for all patterns and scans the
 *      text once.
 *      -> results/csv/results_multi.csv
 *
 * Method:
 *   - steady_clock, nanoseconds
 *   - warm-up runs that are not recorded, then N measured runs
 *   - median, min and max of the measured runs are reported
 *   - Aho-Corasick preprocessing (trie + failure links) and search are
 *     timed separately. KMP and BMH build their tables inside the search
 *     function, so only their total time is available (the Preprocess and
 *     Search columns are left empty for them).
 *   - match counts of the three algorithms are compared; the program
 *     exits with code 1 if they ever disagree.
 *
 * Usage:
 *   benchmark [--runs N] [--warmup N] [--repeat K] [--root DIR] [--out DIR]
 *
 *   --runs    measured runs per case (default 21)
 *   --warmup  warm-up runs per case (default 3)
 *   --repeat  concatenate the text K times to get a larger input (default 1)
 *   --root    project root holding datasets/ (default: the source directory)
 *   --out     output directory for the CSV files (default: <root>/results/csv)
 */

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "aho_corasick.h"
#include "bmh.h"
#include "kmp.h"

#ifndef BENCH_ROOT
#define BENCH_ROOT "."
#endif

using namespace std;
namespace fs = std::filesystem;

using Clock = chrono::steady_clock;

// Written after every run so the compiler cannot drop the search calls.
static volatile size_t sink = 0;

static bool allMatchCountsAgree = true;

struct Options
{
    int runs = 21;
    int warmup = 3;
    int repeat = 1;
    fs::path root = BENCH_ROOT;
    fs::path out;
};

struct Language
{
    string name;        // value written in the Dataset column
    string tag;         // file suffix: en / ar
    fs::path text;
    fs::path patterns;
};

// Summary of one timed case. Times are in nanoseconds; -1 means "not measured".
struct Result
{
    string algorithm;
    long long preprocessMedian = -1;
    long long searchMedian = -1;
    long long totalMedian = 0;
    long long totalMin = 0;
    long long totalMax = 0;
    size_t matches = 0;
};

// ---------------------------------------------------------------- helpers

static string loadFile(const fs::path& path)
{
    ifstream file(path, ios::binary);
    if (!file)
        throw runtime_error("Cannot open file: " + path.string());

    stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

static vector<string> loadPatterns(const fs::path& path)
{
    ifstream file(path, ios::binary);
    if (!file)
        throw runtime_error("Cannot open file: " + path.string());

    vector<string> patterns;
    string line;
    while (getline(file, line))
    {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (!line.empty())
            patterns.push_back(line);
    }
    return patterns;
}

static long long medianOf(vector<long long> values)
{
    sort(values.begin(), values.end());
    return values[values.size() / 2];
}

static long long elapsedNs(Clock::time_point start, Clock::time_point end)
{
    return chrono::duration_cast<chrono::nanoseconds>(end - start).count();
}

// Quotes a CSV field when it contains a comma, quote or newline.
static string csvField(const string& value)
{
    if (value.find_first_of(",\"\n") == string::npos)
        return value;

    string quoted = "\"";
    for (char c : value)
    {
        if (c == '"')
            quoted += '"';
        quoted += c;
    }
    return quoted + "\"";
}

static string optionalNs(long long ns)
{
    return ns < 0 ? "" : to_string(ns);
}

// ------------------------------------------------------------- measuring

/*
 * Times a function that does the whole job in one call (KMP, BMH).
 * fn returns the number of matches.
 */
static Result timeTotal(const string& algorithm, const Options& opt,
                        const function<size_t()>& fn)
{
    for (int i = 0; i < opt.warmup; i++)
        sink = sink + fn();

    vector<long long> totals;
    Result r;
    r.algorithm = algorithm;

    for (int i = 0; i < opt.runs; i++)
    {
        auto start = Clock::now();
        size_t matches = fn();
        auto end = Clock::now();

        sink = sink + matches;
        r.matches = matches;
        totals.push_back(elapsedNs(start, end));
    }

    r.totalMedian = medianOf(totals);
    r.totalMin = *min_element(totals.begin(), totals.end());
    r.totalMax = *max_element(totals.begin(), totals.end());
    return r;
}

/*
 * Times Aho-Corasick with preprocessing and search measured separately.
 * Preprocessing = inserting the patterns into the trie + building failure links.
 */
static Result timeAho(const Options& opt, const vector<string>& patterns,
                      const string& text)
{
    auto runOnce = [&](long long& preprocessNs, long long& searchNs) {
        auto t0 = Clock::now();
        AhoCorasick ac;
        for (size_t id = 0; id < patterns.size(); id++)
            ac.addPattern(patterns[id], static_cast<int>(id));
        ac.buildFailureLinks();
        auto t1 = Clock::now();
        size_t matches = ac.search(text).size();
        auto t2 = Clock::now();

        preprocessNs = elapsedNs(t0, t1);
        searchNs = elapsedNs(t1, t2);
        sink = sink + matches;
        return matches;
    };

    long long pre = 0, search = 0;
    for (int i = 0; i < opt.warmup; i++)
        runOnce(pre, search);

    vector<long long> pres, searches, totals;
    Result r;
    r.algorithm = "Aho";

    for (int i = 0; i < opt.runs; i++)
    {
        r.matches = runOnce(pre, search);
        pres.push_back(pre);
        searches.push_back(search);
        totals.push_back(pre + search);
    }

    r.preprocessMedian = medianOf(pres);
    r.searchMedian = medianOf(searches);
    r.totalMedian = medianOf(totals);
    r.totalMin = *min_element(totals.begin(), totals.end());
    r.totalMax = *max_element(totals.begin(), totals.end());
    return r;
}

static void checkAgreement(const vector<Result>& results, const string& what)
{
    for (const Result& r : results)
    {
        if (r.matches != results.front().matches)
        {
            allMatchCountsAgree = false;
            cerr << "MATCH COUNT MISMATCH for " << what << ":";
            for (const Result& x : results)
                cerr << " " << x.algorithm << "=" << x.matches;
            cerr << '\n';
            return;
        }
    }
}

// ----------------------------------------------------------- experiments

static const char* SINGLE_HEADER =
    "Algorithm,Dataset,Pattern,PatternLength,TextBytes,Runs,"
    "PreprocessMedianNs,SearchMedianNs,TotalMedianNs,TotalMinNs,TotalMaxNs,Matches\n";

static const char* MULTI_HEADER =
    "Algorithm,Dataset,PatternCount,TotalPatternBytes,TextBytes,Runs,"
    "PreprocessMedianNs,SearchMedianNs,TotalMedianNs,TotalMinNs,TotalMaxNs,Matches\n";

static void writeTimes(ostream& csv, const Result& r, const Options& opt)
{
    csv << opt.runs << ','
        << optionalNs(r.preprocessMedian) << ','
        << optionalNs(r.searchMedian) << ','
        << r.totalMedian << ','
        << r.totalMin << ','
        << r.totalMax << ','
        << r.matches << '\n';
}

static void runSinglePattern(const Language& lang, const string& text,
                             const vector<string>& patterns, const Options& opt,
                             ostream& languageCsv, ostream& singleCsv)
{
    for (const string& pattern : patterns)
    {
        vector<Result> results = {
            timeTotal("KMP", opt, [&] { return kmpSearch(text, pattern).size(); }),
            timeTotal("BMH", opt, [&] { return bmhSearch(text, pattern).size(); }),
            timeAho(opt, {pattern}, text),
        };

        checkAgreement(results, lang.name + " pattern \"" + pattern + "\"");

        for (const Result& r : results)
        {
            for (ostream* csv : {&languageCsv, &singleCsv})
            {
                *csv << r.algorithm << ',' << lang.name << ','
                     << csvField(pattern) << ',' << pattern.size() << ','
                     << text.size() << ',';
                writeTimes(*csv, r, opt);
            }
        }

        cout << "  " << pattern << '\n';
    }
}

static void runAllPatterns(const Language& lang, const string& text,
                           const vector<string>& patterns, const Options& opt,
                           ostream& csv)
{
    size_t totalPatternBytes = 0;
    for (const string& p : patterns)
        totalPatternBytes += p.size();

    vector<Result> results = {
        timeTotal("KMP", opt, [&] {
            size_t matches = 0;
            for (const string& p : patterns)
                matches += kmpSearch(text, p).size();
            return matches;
        }),
        timeTotal("BMH", opt, [&] {
            size_t matches = 0;
            for (const string& p : patterns)
                matches += bmhSearch(text, p).size();
            return matches;
        }),
        timeAho(opt, patterns, text),
    };

    checkAgreement(results, lang.name + " all patterns");

    for (const Result& r : results)
    {
        csv << r.algorithm << ',' << lang.name << ','
            << patterns.size() << ',' << totalPatternBytes << ','
            << text.size() << ',';
        writeTimes(csv, r, opt);
    }
}

// ------------------------------------------------------------------ main

static Options parseArgs(int argc, char** argv)
{
    Options opt;

    for (int i = 1; i < argc; i++)
    {
        string arg = argv[i];
        auto value = [&]() -> string {
            if (i + 1 >= argc)
                throw invalid_argument("Missing value for " + arg);
            return argv[++i];
        };

        if (arg == "--runs")
            opt.runs = stoi(value());
        else if (arg == "--warmup")
            opt.warmup = stoi(value());
        else if (arg == "--repeat")
            opt.repeat = stoi(value());
        else if (arg == "--root")
            opt.root = value();
        else if (arg == "--out")
            opt.out = value();
        else
            throw invalid_argument("Unknown argument: " + arg);
    }

    if (opt.runs < 1 || opt.warmup < 0 || opt.repeat < 1)
        throw invalid_argument("--runs and --repeat must be >= 1, --warmup >= 0");

    if (opt.out.empty())
        opt.out = opt.root / "results" / "csv";

    return opt;
}

int main(int argc, char** argv)
{
    try
    {
        Options opt = parseArgs(argc, argv);
        fs::create_directories(opt.out);

        vector<Language> languages = {
            {"English", "en",
             opt.root / "datasets/english/wikipedia_en.txt",
             opt.root / "datasets/english/patterns_en.txt"},
            {"Arabic", "ar",
             opt.root / "datasets/arabic/wikipedia_ar.txt",
             opt.root / "datasets/arabic/patterns_ar.txt"},
        };

        ofstream singleCsv(opt.out / "results_single.csv");
        ofstream multiCsv(opt.out / "results_multi.csv");
        singleCsv << SINGLE_HEADER;
        multiCsv << MULTI_HEADER;

        for (const Language& lang : languages)
        {
            string base = loadFile(lang.text);
            string text;
            for (int i = 0; i < opt.repeat; i++)
                text += base;

            vector<string> patterns = loadPatterns(lang.patterns);

            cout << lang.name << ": " << text.size() << " bytes, "
                 << patterns.size() << " patterns, "
                 << opt.warmup << " warm-up + " << opt.runs << " runs\n";

            ofstream languageCsv(opt.out / ("results_" + lang.tag + ".csv"));
            languageCsv << SINGLE_HEADER;

            runSinglePattern(lang, text, patterns, opt, languageCsv, singleCsv);
            runAllPatterns(lang, text, patterns, opt, multiCsv);
        }

        cout << "\nResults written to " << opt.out.string() << '\n';

        if (!allMatchCountsAgree)
        {
            cerr << "Error: algorithms disagreed on match counts (see above).\n";
            return 1;
        }
        return 0;
    }
    catch (const exception& e)
    {
        cerr << "Error: " << e.what() << '\n';
        return 2;
    }
}
