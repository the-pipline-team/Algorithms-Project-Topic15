# Algorithms-Project-Topic15

A C++17 algorithms course project comparing exact string-matching methods on Arabic and English UTF-8 text.

## Project goal

The project evaluates and compares:

- **KMP** (Knuth-Morris-Pratt)
- **BMH** (Boyer-Moore-Horspool)
- **Aho-Corasick**

The main research question is whether these algorithms rank differently when applied to Arabic text and English text, and how UTF-8 byte matching compares with Unicode code-point matching.

## Research questions

1. How does text language affect the practical performance of KMP, BMH, and Aho-Corasick?
2. Does matching raw UTF-8 bytes differ from matching decoded Unicode code points?
3. How does the number of patterns affect single-pattern and multi-pattern algorithms?

## Algorithms

| Algorithm | Patterns | Preprocessing | Search | Intended use |
| --- | ---: | --- | --- | --- |
| KMP | 1 | O(m) | O(n) | Linear-time single-pattern matching |
| BMH | 1 | O(m + σ) | O(nm) worst case | Practical single-pattern matching |
| Aho-Corasick | Many | O(M) to build the trie | O(n + z) | Multiple patterns and overlapping matches |

Here, `m` is the pattern length, `n` is the text length, `σ` is the alphabet size, `M` is the total pattern length, and `z` is the number of matches.

The planned experiments will compare:

- Each algorithm on Arabic and English datasets
- UTF-8 bytes (`char`) and Unicode code points (`char32_t`)
- KMP and BMH once per pattern versus Aho-Corasick once for the complete pattern set
- Preprocessing time and search time separately
- Memory use and match correctness

## Project structure

```text
.
├── CMakeLists.txt
├── README.md
├── TEAM_TASKS.md
├── analysis/
│   ├── analyze.py
│   └── requirements.txt
├── benchmarks/
│   └── benchmark.cpp
├── datasets/
│   ├── arabic/
│   │   ├── wikipedia_ar.txt
│   │   └── patterns_ar.txt
│   └── english/
│       ├── wikipedia_en.txt
│       └── patterns_en.txt
├── docs/
│   └── analysis.md
├── include/
│   ├── aho_corasick.h
│   ├── bmh.h
│   └── kmp.h
├── results/
│   ├── README.md
│   ├── csv/
│   ├── plots/
│   └── tables/
├── src/
│   ├── aho_corasick.cpp
│   ├── bmh.cpp
│   ├── kmp.cpp
│   └── main.cpp
└── tests/
    ├── test_aho.cpp
    ├── test_bmh.cpp
    └── test_kmp.cpp
```

## Implementation status

| Part | Status |
| --- | --- |
| KMP, BMH, Aho-Corasick | Implemented on UTF-8 bytes |
| Unit tests | Normal, missing and overlapping matches, plus randomized checks against a brute-force search |
| Benchmark | Exports timing CSVs to `results/csv/` |
| Command-line tool | `string_matching` searches a UTF-8 text file (English or Arabic) for a list of patterns with KMP, BMH, Aho-Corasick or all three |
| Analysis | Plots in `results/plots/`, tables in `results/tables/`, write-up in [docs/analysis.md](docs/analysis.md) |

Still to do:

- UTF-8 decoding for code-point (`char32_t`) matching (research question 2)
- Memory-use measurement
- Final paper and presentation

## Build and run

Requirements:

- CMake 3.10 or newer
- A C++17 compiler

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Search a text file for every pattern in a patterns file:

```bash
./build/string_matching <text_file> <patterns_file> [algorithm]

./build/string_matching datasets/english/wikipedia_en.txt datasets/english/patterns_en.txt kmp
./build/string_matching datasets/arabic/wikipedia_ar.txt datasets/arabic/patterns_ar.txt
```

- `text_file`: the text to search, in UTF-8 (English or Arabic)
- `patterns_file`: one pattern per line; empty lines are skipped
- `algorithm` (optional): `kmp`, `bmh`, `ac` (Aho-Corasick) or `all` (default)

For each algorithm the program prints its name, the total number of matches and the positions of every pattern:

```text
Algorithm: KMP
Total matches: 390
Pattern "AI" found at positions: [24, 518, 727, ...]
```

Positions are byte offsets into the UTF-8 text, so an Arabic letter counts as 2 bytes. A UTF-8 byte-order mark and Windows line endings are handled. If a file cannot be opened or the algorithm name is not recognised, the program prints an error and exits with code 1.

Run the tests:

```bash
ctest --test-dir build
```

Run the benchmark (writes CSV files to `results/csv/`):

```bash
./build/benchmark                      # 3 warm-up + 21 measured runs per case
./build/benchmark --runs 51 --repeat 20  # more runs, text concatenated 20 times
```

Options: `--runs N`, `--warmup N`, `--repeat K` (concatenate the text K times for a larger input), `--root DIR`, `--out DIR`.

| File | Contents |
| --- | --- |
| `results_en.csv`, `results_ar.csv` | One pattern at a time, per language |
| `results_single.csv` | Both single-pattern files combined |
| `results_multi.csv` | All patterns at once: KMP and BMH loop over the list, Aho-Corasick builds one automaton |

Times are in nanoseconds (median, min and max of the measured runs). Aho-Corasick preprocessing and search are timed separately. KMP and BMH build their tables inside the search call, so only their total time is reported. The benchmark exits with code 1 if the algorithms disagree on a match count.

## Analysis and plots

Requirements: Python 3 with pandas, matplotlib and tabulate.

```bash
pip install -r analysis/requirements.txt
python3 analysis/analyze.py
```

The script reads `results/csv/results_single.csv` and `results/csv/results_multi.csv`, saves plots to `results/plots/` and summary tables to `results/tables/`. Rerun it after every new benchmark run. The full discussion is in [docs/analysis.md](docs/analysis.md).

## Key results

Median time per text byte for single-pattern search (lower is faster):

| Algorithm | English (ns/byte) | Arabic (ns/byte) |
| --- | ---: | ---: |
| KMP | 2.46 | 4.71 |
| BMH | 1.78 | 1.37 |
| Aho-Corasick | 5.93 | 12.99 |

- **One pattern:** BMH is the fastest in both languages, and it is faster on Arabic. Arabic letters take 2 bytes in UTF-8, so patterns are longer in bytes and BMH skips further.
- **Many patterns:** Aho-Corasick is 4–9× faster than running KMP or BMH once per pattern (0.69 ms vs 2.8–3.2 ms in English, 0.47 ms vs 1.9–4.2 ms in Arabic).
- **Language:** KMP and Aho-Corasick take about twice as long per byte on Arabic text.

![Multi-pattern search](results/plots/multi_pattern.png)

## Datasets

The repository includes local UTF-8 sample texts and pattern lists:

| Language | Text | Patterns |
| --- | --- | --- |
| Arabic | `datasets/arabic/wikipedia_ar.txt` | `datasets/arabic/patterns_ar.txt` |
| English | `datasets/english/wikipedia_en.txt` | `datasets/english/patterns_en.txt` |

The datasets contain natural-language text related to computing, algorithms, databases and artificial intelligence. Arabic and English patterns are stored one pattern per line. Matching should be exact and case-sensitive, and overlapping matches should be counted.

## Benchmark method

The benchmark uses the same compiler settings for every implementation. It reports Aho-Corasick preprocessing and search separately.

- Warm up before measurements
- Repeat runs and report median and spread
- Measure match correctness against a brute-force reference
- Compare Arabic and English texts (larger inputs with `--repeat K`)
- Compare pattern counts for single-pattern and multi-pattern methods
- Record text size, pattern count, implementation, language and runtime (memory use is not measured yet)
- Store generated measurements and plots in `results/csv/` and `results/plots/`

## Timeline

The project runs for approximately 8 weeks. Exact due dates will be announced by the instructor.

| Week | Deliverable | What it must contain | Weight |
| ---: | --- | --- | ---: |
| 2 | Proposal (1-2 pages) | Research question, hypotheses, algorithms to compare, benchmark instances, baselines, measures, related work (at least 5 papers), and the work split among members | 10% |
| 5 | Progress report (2 pages) | Working, tested implementations; benchmarking harness; baseline results compared with published numbers; first results of the project comparison; plan for the remaining weeks | 15% |
| 8 | Final paper (8-12 pages) | Full paper containing the research question, algorithms, benchmark setup, experimental results, analysis, and conclusion | 50% |
| 8 | Code repository | Public GitHub repository that reproduces every table and plot in the paper | 10% |
| 8 | Presentation (10 minutes + 5 minutes Q&A) | Question, algorithms, key results, and what was learned; every member presents | 15% |

Late submissions lose 10% per day unless agreed with the instructor in advance.

## Team tasks

| Member | Responsibility |
| --- | --- |
| Member 1 | Implement KMP and correctness tests |
| Member 2 | Implement Boyer-Moore-Horspool and correctness tests |
| Member 3 | Implement Aho-Corasick and correctness tests |
| Member 4 | Prepare and document Arabic and English datasets |
| Member 5 | Build and run the benchmark system |
| Member 6 | Analyze results and prepare plots and project report |

The detailed assignment breakdown is maintained in [TEAM_TASKS.md](TEAM_TASKS.md).


