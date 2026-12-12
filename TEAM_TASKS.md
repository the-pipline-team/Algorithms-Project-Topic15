# Team Tasks

## Ownership

| Member | Name | Area | Branch |
|--------|------|------|--------|
| Member 1 | _TBD_ | Single-pattern: naive reference + KMP + correctness test suite | `member1-kmp` |
| Member 2 | _TBD_ | Single-pattern: BMH + UTF-8 ablations + C++ library baselines | `member2-bmh` |
| Member 3 | _TBD_ | Multi-pattern: Aho–Corasick + Vectorscan baseline + k-crossover | `member3-aho` |
| Member 4 | _TBD_ | Data and pattern pipeline | `member4-data` |
| Member 5 | _TBD_ | Benchmark harness, statistics, plots, paper integration | `member5-benchmark` |

The old Member 6 role (analysis + paper) is now part of Member 5. **Everyone** writes their own
paper section and presents their 2 minutes.

---

## Member 1: Naive + KMP + correctness suite
Files: `include/kmp.h`, `src/kmp.cpp`, `tests/test_kmp.cpp`. Docs: [algorithms.md](docs/algorithms.md) §1.

- [ ] Brute-force reference (the oracle every test compares against)
- [ ] Standard KMP (LPS table), byte mode and code-point mode
- [ ] Optimized KMP (strong failure links), both modes
- [ ] Operation counters (comparisons, failure-link follows)
- [ ] **Shared edge-case list** used by all tests: empty pattern, pattern > text, overlapping
      "بابا" in "بابابا", match at index 0 / at the end, mixed Arabic/English/diacritics
- [ ] Randomized tests vs. brute force, byte offsets converted to code-point offsets
- [ ] Paper: KMP section + correctness methodology

## Member 2: BMH + UTF-8 ablations + C++ baselines
Files: `include/bmh.h`, `src/bmh.cpp`, `tests/test_bmh.cpp`. Docs: [algorithms.md](docs/algorithms.md) §1–2.

- [ ] Byte-level BMH with a 256-entry shift table
- [ ] Code-point BMH: Arabic-range table **and** hash table (ablation A6)
- [ ] UTF-8-aware byte BMH (ablation A3), correct on any valid UTF-8 input
- [ ] Counters: comparisons, number of shifts, total shift distance
- [ ] Baselines: `std::string_view::find`, `std::boyer_moore_horspool_searcher`, `memmem`
- [ ] Analysis case C1 (short Arabic patterns) and C2 (tashkeel shift tables)
- [ ] Paper: BMH section + UTF-8 ablations

## Member 3: Aho–Corasick + multi-pattern
Files: `include/aho_corasick.h`, `src/aho_corasick.cpp`, `tests/test_aho.cpp`, `baselines/`. Docs: [algorithms.md](docs/algorithms.md) §1–2.

- [ ] Flattened trie (`std::vector<Node>`), BFS failure links, output links
- [ ] Layouts: dense 256 (byte), Arabic-range (code point), sparse, hash (ablation A4)
- [ ] Automaton memory size + state count
- [ ] Vectorscan (Hyperscan) literal-mode baseline in `baselines/vectorscan/`
- [ ] Experiment E5: crossover k\* of AC vs. k × BMH, Arabic vs. English
- [ ] Analysis case C4 (cache misses vs. k)
- [ ] Paper: Aho–Corasick section + multi-pattern results

## Member 4: Data and patterns
Files: `scripts/data/`, `datasets/`. Docs: [datasets.md](docs/datasets.md).

- [ ] Download scripts + `MANIFEST.json` (URL, sha256, date) for Tanzil (±tashkeel), Arabic Wikipedia, OpenITI, English Wikipedia, Pizza&Chili
- [ ] Cleaning: valid UTF-8, NFC, no markup
- [ ] English slices matched in **bytes** and in **characters** to each Arabic corpus
- [ ] Size slices 100 KB / 1 MB / 10 MB / 100 MB (experiment E4)
- [ ] Synthetic corpora: uniform ASCII, synthetic 2-byte UTF-8, `aaa…b`
- [ ] Pattern suites: length × frequency buckets, multi-pattern k = 10…10 000, fixed seeds
- [ ] `STATS.csv` with % of bytes that are 0xD8/0xD9 per corpus (paper table T1)
- [ ] Paper: datasets section

## Member 5: Benchmark harness, statistics, paper
Files: `benchmarks/`, `scripts/analysis/`, `results/`, `CMakeLists.txt`. Docs: [methodology.md](docs/methodology.md), [experiments.md](docs/experiments.md).

- [ ] Benchmark harness: corpus in RAM, warmup 3, ≥ 10 reps, preprocessing and search timed separately
- [ ] CSV output in the agreed schema (MB/s **and** Mcp/s)
- [ ] `perf stat` counters (cache misses, branch misses, IPC) + peak RSS
- [ ] Build: `-O3 -march=native`, tests and benchmarks as CMake targets
- [ ] One-command reproduction script
- [ ] E0 sanity run on Pizza&Chili, then E1–E6 and A1–A6
- [ ] Wilcoxon tests (α = 0.01, Holm), performance profiles, all figures
- [ ] Paper integration on Overleaf (LIPIcs) + slides

---

## Hand-offs (who waits on whom)

| Needed by | What | From | By |
|-----------|------|------|----|
| everyone | shared interface agreed ([architecture.md](docs/architecture.md) §2) | all | end of week 2 |
| Members 1–3 | shared edge-case test list | Member 1 | week 3 |
| Members 2, 3, 5 | Tanzil + one Wikipedia slice + first pattern files | Member 4 | week 3 |
| Member 5 | algorithms passing all tests | Members 1–3 | end of week 4 |
| Member 5 | all corpora + pattern suites | Member 4 | end of week 5 |
| everyone | first results table | Member 5 | end of week 5 |

## Rules

- Work on your own branch. **Never commit directly to `main`.**
- Open a Pull Request and get **one review** from another member before merging.
- Every algorithm change comes with tests, and the tests must pass before the PR is merged.
- Do not commit corpora or large generated files. They are rebuilt by scripts.
- Changing a shared interface needs its own PR, with everyone tagged.
- Keep code documented and readable. Write the paper section for your part as you go.
- Track progress by ticking the checkboxes in this file through PRs.

## Timeline

| Weeks | Milestone | Weight |
|-------|-----------|--------|
| 1–2 | Proposal (2 pages) | 10% |
| 3–5 | Progress report: all implementations correct, harness working, first results | 15% |
| 6–7 | Full experiments + ablations + statistics + figures | — |
| 8 | Final paper (LIPIcs, 8–12 pages) 50%, reproducible repo 10%, presentation 15% | 75% |

Detailed checklist: [docs/timeline.md](docs/timeline.md).
