# Arabic and English String Matching

A C++17 command-line program for exact string matching, with a benchmark suite comparing **Knuth–Morris–Pratt (KMP)**, **Boyer–Moore–Horspool (BMH)**, and **Aho–Corasick** on Arabic and English text.

Search a file for multiple literal patterns, report every overlapping match, and compare algorithm performance on UTF-8 bytes and decoded Unicode code points.

## Features

- Three matching algorithms with exact, case-sensitive results.
- A search command that accepts one pattern per line and reports byte offsets.
- Benchmarks for individual patterns and increasing pattern counts in both representations.
- Separate preprocessing and search timings, plus retained matcher heap measurements.
- Match-position verification against a brute-force reference before timing.
- CSV results, reproducible plots, and summary tables.

## Requirements

- CMake 3.20 or newer.
- A compiler and standard library supporting C++17, including `std::filesystem` and polymorphic memory resources.
- Python 3 for integration tests; pandas, matplotlib, and tabulate for analysis.

The commands below assume a Unix-like shell and are run from the repository root.

## Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

This builds `string_matching`, `benchmark`, and the C++ test executables.

## Search a text file

```text
./build/string_matching <text_file> <patterns_file> [algorithm]
```

| Argument | Description |
| --- | --- |
| `text_file` | File containing the text to search. |
| `patterns_file` | One literal pattern per line; empty lines are skipped. |
| `algorithm` | `kmp`, `bmh`, `ac`, or `all`. Defaults to `all`. |

Search the bundled English sample with KMP:

```bash
./build/string_matching datasets/english/wikipedia_en.txt datasets/english/patterns_en.txt kmp
```

Run all three algorithms on the Arabic sample:

```bash
./build/string_matching datasets/arabic/wikipedia_ar.txt datasets/arabic/patterns_ar.txt
```

Use your own files and save the output:

```bash
./build/string_matching "my text.txt" "my patterns.txt" ac > matches.txt
```

For a small example, a text file containing `banana` and a pattern file containing `ana` produce this result block with KMP:

```text
Algorithm: KMP
Total matches: 2
Pattern "ana" found at positions: [1, 3]
```

The command also prints input paths, text size, and pattern count before the result blocks.

### Matching behavior

- Patterns are literal strings, not regular expressions. Matching is case-sensitive and includes overlapping occurrences.
- The search command matches raw bytes. Positions are **zero-based byte offsets**, not character indices. An Arabic character may occupy multiple UTF-8 bytes.
- An initial UTF-8 byte-order mark is removed from each input file. Offsets refer to the text after that removal.
- Both LF and CRLF pattern-file line endings are accepted. Other pattern whitespace is preserved.
- Unicode normalization, case folding, and grapheme matching are not performed. Visually similar strings with different encodings may not match.
- Unicode code-point comparison is available in the benchmark; the search command has no representation option.

The search command returns `0` on success and `1` for reported argument, input, or output errors. Diagnostics are written to standard error.

## Run the tests

```bash
ctest --test-dir build --output-on-failure
```

The suite covers algorithm correctness, overlapping matches, Unicode offsets, allocation-failure recovery, CLI behavior, benchmark input handling, CSV round-trips, and analysis consistency. Python integration tests are registered when Python is available. The analysis test requires the analysis dependencies and is skipped if they are missing.

## Run the benchmark

```bash
./build/benchmark
```

By default, each case uses three warm-up rounds and 21 measured rounds on the bundled datasets. Execution order rotates across algorithms and representations. Complete match positions are checked against a brute-force reference before measurement.

```bash
./build/benchmark --runs 51 --warmup 5 --repeat 20
```

| Option | Default | Description |
| --- | --- | --- |
| `--runs N` | `21` | Measured rounds per case; at least 1. |
| `--warmup N` | `3` | Unrecorded warm-up rounds; at least 0. |
| `--repeat K` | `1` | Concatenate each text K times; at least 1. |
| `--root DIR` | Source directory recorded at build time | Root containing the expected `datasets/english/` and `datasets/arabic/` files. |
| `--out DIR` | `<root>/results/csv` | Destination for all five CSV files. |

For an isolated run that preserves the bundled results:

```bash
./build/benchmark --runs 5 --warmup 1 --out /tmp/string-matching-results
```

The benchmark requires nonempty text and pattern sets and validates UTF-8 for code-point decoding. It returns `0` on success and `2` for caught errors. Running it with the default destination replaces the bundled CSVs.

| Output | Contents |
| --- | --- |
| `results_en.csv`, `results_ar.csv` | Each pattern separately, using UTF-8 bytes. |
| `results_single.csv` | Both single-pattern datasets combined. |
| `results_multi.csv` | Full pattern lists using UTF-8 bytes. |
| `results_sweep.csv` | Byte and code-point comparisons at pattern counts 1, 2, 4, 8, … and the full list. |

Timings exclude file I/O, decoding, correctness checks, and teardown. Memory values measure retained matcher heap requests, not peak process memory. Files are replaced atomically one at a time; the analysis checks a shared generation identifier to reject mixed runs. See [measurement and publication details](results/README.md).

## Generate plots and tables

Create an isolated Python environment and install the analysis dependencies:

```bash
python3 -m venv .venv
. .venv/bin/activate
python -m pip install -r analysis/requirements.txt
python analysis/analyze.py
```

The script reads all five CSV files from `results/csv/` and writes five plots to `results/plots/` and three tables to `results/tables/`. To analyze a new run, generate its CSVs in the default location first. The analysis script currently uses fixed repository paths; it does not accept a custom input directory.

## Results and scope

On the bundled samples, the full pattern lists produce **390 English matches** and **264 Arabic matches**. Aho–Corasick recorded the lowest full-list median total time in both representations. Rankings for smaller pattern sets vary; closely spaced measurements should not be treated as a reliable ordering.

![Performance by pattern count](results/plots/pattern_count.png)

These measurements describe one machine and one text and query list per language. They do not establish a general performance ranking or isolate the effect of language.

- [Results and interpretation](docs/analysis.md)
- [Benchmark methodology and environment](results/README.md)
- [Dataset hashes and provenance](datasets/README.md)

The original dataset article URLs, revisions, and attribution records are unavailable. The provenance document records this limitation and provides hashes for reproducing the bundled inputs.

## Repository layout

| Directory | Contents |
| --- | --- |
| `include/`, `src/` | Matching algorithms and search command. |
| `benchmarks/` | Benchmark runner and UTF-8 decoder. |
| `tests/` | C++ correctness tests and Python integration tests. |
| `datasets/` | Arabic and English text samples and pattern lists. |
| `analysis/` | Plotting and table-generation script. |
| `results/` | CSV measurements, plots, tables, and methodology. |
| `docs/` | Experimental analysis. |
