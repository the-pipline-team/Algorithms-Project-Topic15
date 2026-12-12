# Repository Structure and Conventions

## 1. Layout

```
Algorithms-Project-Topic15/
├── README.md                  project overview, how to build, where things are
├── TEAM_TASKS.md              who owns what, branches, checklists, rules
├── CMakeLists.txt             C++ build
├── include/                   headers: kmp.h, bmh.h, aho_corasick.h        (Members 1–3)
├── src/                       main.cpp, kmp.cpp, bmh.cpp, aho_corasick.cpp  (Members 1–3)
├── tests/                     test_kmp.cpp, test_bmh.cpp, test_aho.cpp      (Members 1–3)
├── benchmarks/                benchmark.cpp: benchmark harness              (Member 5)
├── baselines/                 library baselines, e.g. Vectorscan multi-pattern (Members 2–3)
├── scripts/
│   ├── data/                  download / clean / synthesize / pattern generation (Member 4)
│   └── analysis/              aggregation, Wilcoxon tests, plots           (Member 5)
├── datasets/                  corpora, never committed (see datasets/README.md)
│   ├── arabic/                Tanzil (±tashkeel), Arabic Wikipedia, OpenITI
│   ├── english/               English Wikipedia (byte- and char-matched), Pizza&Chili
│   ├── synthetic/             uniform ASCII, synthetic 2-byte UTF-8, repetitive
│   └── patterns/              stratified pattern suites per corpus
├── results/
│   ├── csv/                   benchmark output (schema in docs/methodology.md §4)
│   └── plot/                  figures for the paper
└── docs/                      all project documentation (start at docs/README.md)
```

Where the code goes as it grows:

| You are adding… | Put it in |
|-----------------|-----------|
| a new algorithm or variant | `include/<name>.h` + `src/<name>.cpp`, and add the `.cpp` to `CMakeLists.txt` |
| tests for it | `tests/test_<name>.cpp` |
| a library baseline | `src/` (C++) or `baselines/<name>/` (other languages) |
| a data script | `scripts/data/` |
| an analysis or plot script | `scripts/analysis/` |
| generated data | `datasets/…` (not committed) |
| benchmark output | `results/csv/`, figures in `results/plot/` |

## 2. Interface conventions (agree on these before implementing)

So that tests and the benchmark harness can treat every algorithm the same way:

- **Two modes per algorithm:** byte mode (raw UTF-8, `std::string_view`) and code-point mode
  (pre-decoded UTF-32, `std::u32string_view`). A template on the character type is the simplest way.
- **Separate preprocessing from search** (for example, build the table in a constructor and
  scan in a `search` method), so the benchmark can time them separately.
- **Output:** a sorted list of match start offsets, in units of the mode (bytes or code points).
  Overlapping matches are included ("aa" in "aaa" → 0, 1). An empty pattern gives no matches.
  Aho–Corasick returns (position, pattern id) pairs.
- **Operation counters** (comparisons, shifts, shift distance, transitions) behind an optional
  argument. Counting runs are separate from timing runs.
- **Memory size:** each algorithm can report the bytes its tables or automaton use.

Changing a shared interface is a **team decision**: open a PR for the interface only, tag
everyone, and merge it before anyone depends on it.

## 3. Build and test (current state)

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/string_matching
```

Planned (Member 5 + owners): add `-O3 -march=native`, register `tests/` and `benchmarks/`
as CMake targets with CTest, and add a one-command `scripts/run_all.sh`.

## 4. Coding conventions

- C++17 for now (`CMakeLists.txt`). Move to C++20 only if the team agrees.
- Hot loops: no virtual calls, no `std::function`, no allocation. Cast bytes to `unsigned char`
  before you index a table.
- 4-space indent, ≤ 100 columns. Every public function gets a one-line comment stating its contract.
- Python scripts: run from the repo root, `argparse`, deterministic for a given `--seed`.
