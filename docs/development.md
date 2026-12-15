# Development notes

Build, test and benchmark instructions for the team. For what the project is and what we found, see the [README](../README.md).

## Requirements

- CMake 3.20 or newer.
- A compiler and standard library supporting C++17, including `std::filesystem` and polymorphic memory resources.
- Python 3 for integration tests; pandas, matplotlib, and tabulate for analysis.

The commands assume a Unix-like shell and are run from the repository root. The bundled results were produced with GCC 16 on Linux ([environment](../results/README.md#environment-for-these-csvs)); other platforms have not been tested.

## Build and test

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

This builds `string_matching`, `benchmark`, and the C++ test executables. The tests cover algorithm correctness, overlapping matches, Unicode offsets, allocation-failure recovery, command-line behavior, benchmark input handling, CSV round-trips, and analysis consistency. Python integration tests are registered when Python is available; the analysis test is skipped if its dependencies are missing.

## Run the benchmark

```bash
./build/benchmark
```

Each case uses three warm-up rounds and 21 measured rounds on the bundled datasets. Execution order rotates across algorithms and representations, and every algorithm's complete match positions are checked against a brute-force search before timing.

Running it with the default destination **replaces the bundled CSVs**. To keep them, write elsewhere:

```bash
./build/benchmark --runs 5 --warmup 1 --out /tmp/string-matching-results
```

| Option | Default | Description |
| --- | --- | --- |
| `--runs N` | `21` | Measured rounds per case; at least 1. |
| `--warmup N` | `3` | Unrecorded warm-up rounds; at least 0. |
| `--repeat K` | `1` | Concatenate each text K times; at least 1. |
| `--root DIR` | Source directory recorded at build time | Root containing `datasets/english/` and `datasets/arabic/`. |
| `--out DIR` | `<root>/results/csv` | Destination for all five CSV files. |

| Output | Contents |
| --- | --- |
| `results_en.csv`, `results_ar.csv` | Each pattern separately, using UTF-8 bytes. |
| `results_single.csv` | Both single-pattern datasets combined. |
| `results_multi.csv` | Full pattern lists using UTF-8 bytes. |
| `results_sweep.csv` | Byte and code-point comparisons at pattern counts 1, 2, 4, 8, … and the full list. |

Timings exclude file I/O, decoding, correctness checks, and teardown. Memory values measure retained matcher heap requests, not peak process memory. The benchmark returns `0` on success and `2` for caught errors.

## Generate plots and tables

```bash
python3 -m venv .venv
. .venv/bin/activate
python -m pip install -r analysis/requirements.txt
python analysis/analyze.py
```

The script reads the five CSV files from `results/csv/` and writes five plots to `results/plots/` and three tables to `results/tables/`. It uses fixed repository paths, so a new run must be written to the default location before analysis.

## Try the search program

The build also includes a small search program that we used to check the matchers by hand:

```text
./build/string_matching <text_file> <patterns_file> [algorithm]
```

| Argument | Description |
| --- | --- |
| `text_file` | File containing the text to search. |
| `patterns_file` | One literal pattern per line; empty lines are skipped. |
| `algorithm` | `kmp`, `bmh`, `ac`, or `all`. Defaults to `all`. |

```bash
./build/string_matching datasets/arabic/wikipedia_ar.txt datasets/arabic/patterns_ar.txt
```

A text file containing `banana` and a pattern file containing `ana` give this result with KMP:

```text
Algorithm: KMP
Total matches: 2
Pattern "ana" found at positions: [1, 3]
```

How it matches:

- Patterns are literal, case-sensitive strings, not regular expressions. Overlapping occurrences are all reported.
- It matches raw bytes. Positions are **zero-based byte offsets**, not character indices; an Arabic letter takes two UTF-8 bytes.
- A leading UTF-8 byte-order mark is removed from each file, and offsets refer to the text after that removal.
- LF and CRLF pattern-file line endings are both accepted. Other whitespace in a pattern is kept.
- There is no Unicode normalization, case folding, or grapheme matching, so visually identical strings with different encodings may not match.
- Code-point matching exists only in the benchmark.

It returns `0` on success and `1` for argument, input, or output errors, with messages on standard error.

## Repository layout

| Directory | Contents |
| --- | --- |
| `include/`, `src/` | Matching algorithms and search program. |
| `benchmarks/` | Benchmark runner and UTF-8 decoder. |
| `tests/` | C++ correctness tests and Python integration tests. |
| `datasets/` | Arabic and English text samples and pattern lists. |
| `analysis/` | Plotting and table-generation script. |
| `results/` | CSV measurements, plots, tables, and methodology. |
| `docs/` | Experimental analysis. |
