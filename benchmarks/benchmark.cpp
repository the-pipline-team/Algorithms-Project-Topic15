#include <algorithm>
#include <chrono>
#include <limits>
#include <map>
#include <functional>
#include <iomanip>
#include <random>
#include "utf8.h"
#include <filesystem>
#include <fstream>
#include <type_traits>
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



struct Options
{
    int runs = 21;
    int warmup = 3;
    int repeat = 1;
    fs::path root = BENCH_ROOT;
    fs::path out;
    string generation;
};

struct Language
{
    string name;        // value written in the Dataset column
    string tag;         // file suffix: en / ar
    fs::path text;
    fs::path patterns;
};

// Summary of one timed case, in nanoseconds and bytes.
struct Result
{
    string algorithm;
    long long preprocessMedian = 0;
    long long searchMedian = 0;
    long long totalMedian = 0;
    long long totalMin = 0;
    long long totalMax = 0;
    size_t matches = 0;
    size_t retainedBytes = 0;
};

// ---------------------------------------------------------------- helpers

// Removes a UTF-8 byte-order mark, like main.cpp does.
static void stripBom(string& s)
{
    if (s.size() >= 3 && s.compare(0, 3, "\xEF\xBB\xBF") == 0)
        s.erase(0, 3);
}

static string loadFile(const fs::path& path)
{
    if (!fs::is_regular_file(path))
        throw runtime_error("Expected a regular file: " + path.string());
    ifstream file(path, ios::binary);
    if (!file)
        throw runtime_error("Cannot open " + path.string());
    string content;
    char chunk[8192];
    while (file.read(chunk, sizeof chunk) || file.gcount())
        content.append(chunk, static_cast<size_t>(file.gcount()));
    if (file.bad() || !file.eof())
        throw runtime_error("Read failed: " + path.string());
    stripBom(content);
    if (content.empty())
        throw runtime_error("Empty input: " + path.string());
    return content;
}

static vector<string> loadPatterns(const fs::path& path)
{
    istringstream file(loadFile(path));
    vector<string> patterns;
    string line;
    while (getline(file, line))
    {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (!line.empty())
            patterns.push_back(line);
    }
    if (patterns.empty() || patterns.size() > static_cast<size_t>(numeric_limits<int>::max()))
        throw runtime_error("Invalid pattern count: " + path.string());
    return patterns;
}

static long long medianOf(vector<long long> values)
{
    sort(values.begin(), values.end());
    const auto upper = values.size() / 2;
    const auto lower = (values.size() - 1) / 2;
    return values[lower] + (values[upper] - values[lower]) / 2;
}

static long long elapsedNs(Clock::time_point start, Clock::time_point end)
{
    return chrono::duration_cast<chrono::nanoseconds>(end - start).count();
}

// Quotes a CSV field when it contains a comma, quote or newline.
static string csvField(const string& value)
{
    if (value.find_first_of(",\"\r\n") == string::npos)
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

// Used only in an untimed preparation pass. Counts live requested heap bytes.
class CountingResource : public pmr::memory_resource
{
public:
    size_t live = 0;
private:
    void* do_allocate(size_t bytes, size_t alignment) override
    {
        void* p = pmr::new_delete_resource()->allocate(bytes, alignment);
        live += bytes;
        return p;
    }
    void do_deallocate(void* p, size_t bytes, size_t alignment) override
    {
        live -= bytes;
        pmr::new_delete_resource()->deallocate(p, bytes, alignment);
    }
    bool do_is_equal(const pmr::memory_resource& other) const noexcept override
    {
        return this == &other;
    }
};

using Positions = vector<vector<size_t>>;

template<class Char>
Positions reference(const basic_string<Char>& text, const vector<basic_string<Char>>& patterns)
{
    Positions result(patterns.size());
    for (size_t id = 0; id < patterns.size(); ++id)
    {
        const auto& p = patterns[id];
        if (p.size() > text.size())
            continue;
        for (size_t i = 0; i <= text.size() - p.size(); ++i)
            if (text.compare(i, p.size(), p) == 0)
                result[id].push_back(i);
    }
    return result;
}

struct TimedCase
{
    Result result;
    function<pair<long long, long long>()> sample;
    vector<long long> prep, search, total;
};

template<class Prepare, class Search, class Verify>
TimedCase makeCase(string name, Prepare prepare, Search search, Verify verify)
{
    TimedCase c;
    c.result.algorithm = name;
    {
        CountingResource memory;
        auto matcher = prepare(&memory);
        c.result.retainedBytes = memory.live;
        c.result.matches = verify(search(matcher));
    }
    c.sample = [prepare, search]() {
        auto start = Clock::now();
        auto matcher = prepare(pmr::get_default_resource());
        auto ready = Clock::now();
        auto matches = search(matcher);
        auto finish = Clock::now();
        if constexpr (is_same_v<decltype(matches), Positions>)
        {
            for (const auto& positions : matches)
                sink += positions.size();
        }
        else
            sink += matches.size();
        return make_pair(elapsedNs(start, ready), elapsedNs(ready, finish));
    };
    return c;
}

// Rotate the first case each round, including across representations in the sweep.
static void measure(vector<TimedCase>& cases, const Options& opt)
{
    for (int round = -opt.warmup; round < opt.runs; ++round)
    {
        const auto first = round < 0 ? static_cast<size_t>(round + opt.warmup)
                                     : static_cast<size_t>(round);
        for (size_t j = 0; j < cases.size(); ++j)
        {
            auto& c = cases[(first + j) % cases.size()];
            auto [prep, search] = c.sample();
            if (round >= 0)
            {
                c.prep.push_back(prep);
                c.search.push_back(search);
                c.total.push_back(prep + search);
            }
        }
    }
    for (auto& c : cases)
    {
        c.result.preprocessMedian = medianOf(c.prep);
        c.result.searchMedian = medianOf(c.search);
        c.result.totalMedian = medianOf(c.total);
        c.result.totalMin = *min_element(c.total.begin(), c.total.end());
        c.result.totalMax = *max_element(c.total.begin(), c.total.end());
    }
}

template<class Matcher, class Char>
TimedCase singleCase(string name, const basic_string<Char>& text,
                     const vector<basic_string<Char>>& patterns, const Positions& expected)
{
    auto prepare = [&](pmr::memory_resource* memory) {
        pmr::vector<Matcher> matchers(memory);
        matchers.reserve(patterns.size());
        for (const auto& p : patterns)
            matchers.emplace_back(p, memory);
        return matchers;
    };
    auto search = [&](const auto& matchers) {
        Positions positions;
        positions.reserve(matchers.size());
        for (const auto& m : matchers)
            positions.push_back(m.search(text));
        return positions;
    };
    return makeCase(name, prepare, search, [&](const Positions& actual) {
        if (actual != expected)
            throw runtime_error(name + " positions disagree with reference");
        size_t count = 0;
        for (const auto& positions : actual)
            count += positions.size();
        return count;
    });
}

template<class Char>
void appendCases(vector<TimedCase>& cases, const basic_string<Char>& text,
                 const vector<basic_string<Char>>& patterns)
{
    auto expected = reference(text, patterns);
    auto prepare = [&](pmr::memory_resource* memory) {
        BasicAhoCorasick<Char> ac(memory);
        for (size_t i = 0; i < patterns.size(); ++i)
            ac.addPattern(patterns[i], static_cast<int>(i));
        ac.buildFailureLinks();
        return ac;
    };
    auto verify = [&](const auto& matches) {
        Positions actual(patterns.size());
        for (auto [id, pos] : matches)
            actual.at(id).push_back(pos);
        if (actual != expected)
            throw runtime_error("Aho positions disagree with reference");
        return matches.size();
    };
    cases.push_back(singleCase<KmpPattern<Char>>("KMP", text, patterns, expected));
    cases.push_back(singleCase<BmhPattern<Char>>("BMH", text, patterns, expected));
    cases.push_back(makeCase("Aho", prepare, [&](auto& ac) { return ac.search(text); }, verify));
}

static const string timesHeader = "Runs,PreprocessMedianNs,SearchMedianNs,TotalMedianNs,"
                                  "TotalMinNs,TotalMaxNs,Matches,RetainedHeapBytes,Generation\n";
static const string singleHeader = "Algorithm,Dataset,Pattern,PatternLength,TextBytes," + timesHeader;
static const string multiHeader = "Algorithm,Dataset,PatternCount,TotalPatternBytes,TextBytes," + timesHeader;

static void writeTimes(ostream& csv, const Result& r, const Options& opt)
{
    csv << opt.runs << ',' << r.preprocessMedian << ',' << r.searchMedian << ','
        << r.totalMedian << ',' << r.totalMin << ',' << r.totalMax << ','
        << r.matches << ',' << r.retainedBytes << ',' << opt.generation << '\n';
}

static void sweep(const Options& opt, const Language& lang, const string& text,
                  const vector<string>& patterns, const u32string& decodedText,
                  const vector<u32string>& decodedPatterns, ostream& csv, ostream& allBytes)
{
    for (size_t count = 1;; count = min(patterns.size(), count * 2))
    {
        vector<string> bytes(patterns.begin(), patterns.begin() + count);
        vector<u32string> points(decodedPatterns.begin(), decodedPatterns.begin() + count);
        size_t byteCount = 0, pointCount = 0;
        for (size_t i = 0; i < count; ++i)
        {
            byteCount += bytes[i].size();
            pointCount += points[i].size();
        }
        vector<TimedCase> cases;
        appendCases(cases, text, bytes);
        const size_t byteCases = cases.size();
        appendCases(cases, decodedText, points);
        measure(cases, opt);
        for (size_t i = 0; i < cases.size(); ++i)
        {
            const bool byteMode = i < byteCases;
            const auto& r = cases[i].result;
            csv << r.algorithm << ',' << lang.name << ',' << (byteMode ? "byte" : "codepoint")
                << ',' << count << ',' << byteCount << ',' << (byteMode ? byteCount : pointCount)
                << ',' << text.size() << ',' << (byteMode ? text.size() : decodedText.size()) << ',';
            writeTimes(csv, r, opt);
            if (byteMode && count == patterns.size())
            {
                allBytes << r.algorithm << ',' << lang.name << ',' << count << ','
                         << byteCount << ',' << text.size() << ',';
                writeTimes(allBytes, r, opt);
            }
        }
        if (count == patterns.size())
            break;
    }
}

// Stage complete files on the destination filesystem. A failed input or
// calculation never opens existing results. Rename commits each CSV atomically.
static void publish(const fs::path& out, const map<string, ostringstream>& files)
{
    fs::create_directories(out);
    auto stage = out / (".benchmark-" + to_string(random_device{}()));
    if (!fs::create_directory(stage))
        throw runtime_error("Cannot create staging directory");
    try
    {
        for (const auto& [name, content] : files)
        {
            auto dest = out / name;
            if (fs::exists(dest) && !fs::is_regular_file(dest))
                throw runtime_error("Invalid output path: " + dest.string());
            ofstream file;
            file.exceptions(ios::failbit | ios::badbit);
            file.open(stage / name, ios::binary);
            file << content.str();
            file.close();
        }
        for (const auto& entry : files)
            fs::rename(stage / entry.first, out / entry.first);
        fs::remove(stage);
    }
    catch (...)
    {
        fs::remove_all(stage);
        throw;
    }
}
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

        auto number = [&]() {
            string input = value();
            size_t consumed = 0;
            int n = stoi(input, &consumed);
            if (consumed != input.size())
                throw invalid_argument("Invalid numeric value for " + arg);
            return n;
        };

        if (arg == "--runs")
            opt.runs = number();
        else if (arg == "--warmup")
            opt.warmup = number();
        else if (arg == "--repeat")
            opt.repeat = number();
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
        random_device entropy;
        ostringstream generation;
        generation << hex << setfill('0');
        for (int i = 0; i < 4; ++i)
            generation << setw(8) << entropy();
        opt.generation = generation.str();
        map<string, ostringstream> files;
        auto& single = files["results_single.csv"];
        auto& multi = files["results_multi.csv"];
        auto& comparison = files["results_sweep.csv"];
        single << singleHeader;
        multi << multiHeader;
        comparison << "Algorithm,Dataset,Representation,PatternCount,TotalPatternBytes,"
                      "TotalPatternUnits,TextBytes,TextUnits," << timesHeader;
        for (const Language& lang : vector<Language>{
                {"English", "en", opt.root / "datasets/english/wikipedia_en.txt", opt.root / "datasets/english/patterns_en.txt"},
                {"Arabic", "ar", opt.root / "datasets/arabic/wikipedia_ar.txt", opt.root / "datasets/arabic/patterns_ar.txt"}})
        {
            const auto base = loadFile(lang.text);
            string text;
            for (int i = 0; i < opt.repeat; ++i)
                text += base;
            auto patterns = loadPatterns(lang.patterns);
            auto decodedText = decodeUtf8(text);
            vector<u32string> decodedPatterns;
            for (const auto& p : patterns)
                decodedPatterns.push_back(decodeUtf8(p));
            auto& language = files["results_" + lang.tag + ".csv"];
            language << singleHeader;
            for (const auto& p : patterns)
            {
                const vector<string> one{p};
                vector<TimedCase> cases;
                appendCases(cases, text, one);
                measure(cases, opt);
                for (const auto& c : cases)
                    for (auto* csv : {&single, &language})
                    {
                        const auto& r = c.result;
                        *csv << r.algorithm << ',' << lang.name << ',' << csvField(p) << ','
                             << p.size() << ',' << text.size() << ',';
                        writeTimes(*csv, r, opt);
                    }
            }
            sweep(opt, lang, text, patterns, decodedText, decodedPatterns, comparison, multi);
            cout << lang.name << ": verified " << patterns.size() << " patterns\n";
        }
        publish(opt.out, files);
        cout << "Results written to " << opt.out << '\n';
    }
    catch (const exception& e)
    {
        cerr << "Error: " << e.what() << '\n';
        return 2;
    }
}
