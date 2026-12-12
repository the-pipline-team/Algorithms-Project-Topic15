# Arabic vs. English Exact String Matching: KMP, BMH, and Aho–Corasick on UTF-8

An experimental comparison of **Knuth–Morris–Pratt**, **Boyer–Moore–Horspool**, and **Aho–Corasick**
on Arabic and English text, measuring how the **UTF-8 encoding** of Arabic changes which
algorithm is fastest.

> **Research question.** Do KMP, Boyer–Moore–Horspool, and Aho–Corasick rank differently on
> Arabic UTF-8 text than on English ASCII text? And is matching directly on raw UTF-8 bytes
> faster than decoding to Unicode code points, across pattern lengths and pattern-set sizes?

## Why it matters

Textbook results on string matching assume ASCII English: 1 byte per character and a
well-spread alphabet. Arabic breaks that assumption. Each Arabic letter is **2 bytes** in UTF-8,
and the first byte is almost always `0xD8` or `0xD9`:

```
ب  -> D8 A8        في -> D9 81 D9 8A        (2 letters = 4 bytes)
```

- **Byte-level skew.** Nearly half of all bytes are `0xD8`/`0xD9`. BMH's bad-character shift
  falls to 1 whenever the window ends on a lead byte, and KMP falls back on more partial matches.
- **Bytes vs. code points.** Decoding to UTF-32 restores a clean alphabet, but it doubles
  memory, adds cache pressure, makes 256-entry tables too small, and costs decoding time.

Details and hypotheses: [docs/research_plan.md](docs/research_plan.md).

## What we compare

| Group | Self-implemented (C++, byte mode + code-point mode) | Library baselines |
|-------|-----------------------------------------------------|-------------------|
| Single pattern | naive (oracle), KMP (standard / optimized), BMH (256-table / Arabic-range / hash / UTF-8-aware) | `std::string_view::find`, `std::boyer_moore_horspool_searcher`, glibc `memmem` |
| Multi pattern | Aho–Corasick (dense / Arabic-range / sparse / hash transitions) Vectorscan (Hyperscan-compatible, literal mode) |

**Data:** Tanzil Quran (with and without diacritics), Arabic Wikipedia, OpenITI. English
controls are Wikipedia slices matched in bytes *and* in characters, plus Pizza&Chili English.
Synthetic corpora isolate the effect of the UTF-8 byte structure.

**Metrics:** MB/s *and* million code points/s, comparisons per character, average BMH shift,
`perf` cache / branch counters, and memory footprint. Each configuration runs ≥ 10 times;
we report the median and IQR and test significance with Wilcoxon (p < 0.01).

## Repository structure

```
include/       algorithm headers (kmp.h, bmh.h, aho_corasick.h)
src/           implementations + main.cpp
tests/         correctness tests per algorithm
benchmarks/    benchmark harness
baselines/     library baselines (Vectorscan multi-pattern)
scripts/data/      download / clean / synthesize / pattern generation
scripts/analysis/  aggregation, statistics, plots
datasets/      arabic/ english/ synthetic/ patterns/   (not committed)
results/       csv/ plot/
docs/          full documentation
```

More detail: [docs/architecture.md](docs/architecture.md).

## Build and run

Requires CMake ≥ 3.10 and a C++17 compiler (g++ or clang++).

```bash
git clone https://github.com/the-pipline-team/Algorithms-Project-Topic15.git
cd Algorithms-Project-Topic15
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/string_matching
```

Tests, benchmarks, and the one-command reproduction script are planned. See
[TEAM_TASKS.md](TEAM_TASKS.md).

## Documentation

| Document | Contents |
|----------|----------|
| [docs/research_plan.md](docs/research_plan.md) | motivation, research question, hypotheses H1–H7, scope |
| [docs/algorithms.md](docs/algorithms.md) | every algorithm and variant, with IDs and complexities |
| [docs/datasets.md](docs/datasets.md) | corpora, size matching, synthetic data, pattern suites, file formats |
| [docs/methodology.md](docs/methodology.md) | correctness protocol, timing rules, metrics, CSV schema, statistics |
| [docs/experiments.md](docs/experiments.md) | experiments E0–E6, ablations A1–A6, analysis cases C1–C4 |
| [docs/architecture.md](docs/architecture.md) | repository structure and coding conventions |
| [docs/timeline.md](docs/timeline.md) | 8-week plan and deliverables |
| [docs/references.md](docs/references.md) | literature and data sources |

## Team

Five members. Ownership, branches, and per-member checklists are in [TEAM_TASKS.md](TEAM_TASKS.md).
