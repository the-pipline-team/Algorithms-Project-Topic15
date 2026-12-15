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
├── include/
│   ├── aho_corasick.h
│   ├── bmh.h
│   └── kmp.h
├── results/
│   ├── README.md
│   ├── csv/
│   └── plots/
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

The repository currently contains the CMake project, dataset placeholders and source/test files. The algorithm headers and source files are ready for implementation, and the test and benchmark files contain TODO markers.

Planned additions include:

- Algorithm implementations and public interfaces
- UTF-8 decoding for code-point matching
- A naive implementation as a correctness baseline
- Unit tests for normal matches, missing patterns and overlapping matches
- A benchmark executable that exports timing and memory results
- Tables and plots under `results/`

## Build and run

Requirements:

- CMake 3.10 or newer
- A C++17 compiler

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/string_matching
```

The executable currently prints the project title.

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

## Datasets

The repository includes local UTF-8 sample texts and pattern lists:

| Language | Text | Patterns |
| --- | --- | --- |
| Arabic | `datasets/arabic/wikipedia_ar.txt` | `datasets/arabic/patterns_ar.txt` |
| English | `datasets/english/wikipedia_en.txt` | `datasets/english/patterns_en.txt` |

The datasets contain natural-language text related to computing, algorithms, databases and artificial intelligence. Arabic and English patterns are stored one pattern per line. Matching should be exact and case-sensitive, and overlapping matches should be counted.

## Planned benchmark method

The benchmark will use consistent compiler settings for every implementation and report preprocessing and search phases separately.

- Warm up before measurements
- Repeat runs and report median and spread
- Measure match correctness against a brute-force reference
- Compare Arabic and English texts at multiple sizes
- Compare pattern counts for single-pattern and multi-pattern methods
- Record text size, pattern count, implementation, language, runtime and memory use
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

## References

- Knuth, Morris, Pratt. *Fast Pattern Matching in Strings*. SIAM Journal on Computing, 1977.
- Boyer, Moore. *A Fast String Searching Algorithm*. Communications of the ACM, 1977.
- Horspool. *Practical Fast Searching in Strings*. Software: Practice and Experience, 1980.
- Aho, Corasick. *Efficient String Matching: An Aid to Bibliographic Search*. Communications of the ACM, 1975.
- Faro, Lecroq. *The Exact Online String Matching Problem: A Review of the Most Recent Results*. ACM Computing Surveys, 2013.
