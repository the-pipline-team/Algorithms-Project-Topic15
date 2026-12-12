# Methodology

Owner: **Member 5**. These rules make the numbers defensible. A result produced without
them does not go into the paper.

## 1. Correctness first

No benchmark runs unless all correctness tests pass. The benchmark runner should check this itself.

1. **Edge cases** (a shared list used by `tests/test_kmp.cpp`, `test_bmh.cpp`, `test_aho.cpp`): empty pattern, empty text, pattern longer than text,
   pattern = text, match at index 0 and at the exact end, overlapping matches ("بابا" in "بابابا"),
   Arabic prepositions, mixed Arabic/English, diacritics, BMH worst case.
2. **Randomized cases**: 200 seeded random texts over a small mixed alphabet, which stress
   failure links and shifts.
3. **Oracle**: every algorithm, in every mode, must return exactly `naive_search`'s offset list.
   Byte-mode offsets are converted to code-point offsets and compared with code-point mode.
4. **Real-corpus slices**: before each benchmark run, the harness checks the first pattern of each
   file against `lib-svfind` on the full corpus (cheap, and catches harness bugs).
5. Before every PR, also run the tests built with `-fsanitize=address,undefined`.

## 2. Timing protocol

| Rule | Detail |
|------|--------|
| Compiler | `g++` (one version, recorded) `-O3 -march=native -DNDEBUG` for all code, including the baseline wrappers |
| No I/O while timing | Corpus and patterns are fully in RAM. UTF-32 is decoded before timing for `cp`, inside the timed region for `cpe` |
| Separate phases | preprocessing (constructor) and search are timed separately |
| Warmup | 3 untimed passes per configuration |
| Repetitions | ≥ 10 timed runs. Report **median and IQR**, never the mean alone |
| Clock | `std::chrono::steady_clock` around the search call |
| Anti-elision | write the match count to the CSV |
| Counters | operation-count runs are **separate** from timing runs (`Counters*` adds work) |
| Machine | same machine for everything; `taskset -c 2` pinning; `performance` governor; record whether turbo boost is on; nothing else running; laptop on AC power |

## 3. Metrics (we report at least these)

| Metric | Definition | Why |
|--------|-----------|-----|
| **MB/s** | corpus UTF-8 bytes / search seconds / 10⁶. Also in `cp` mode, so values stay comparable | byte throughput |
| **Mcp/s** | corpus code points / search seconds / 10⁶ | character throughput. Without it Arabic looks 2× faster "per byte" |
| comparisons / char | `Counters::comparisons / n` | algorithmic work, machine-independent |
| average shift | `Counters::avg_shift()` (BMH) | tests H1/H3 directly |
| hardware counters | `perf stat -e cycles,instructions,branch-misses,L1-dcache-load-misses,LLC-load-misses` | explains *why*: cache vs. branch vs. work |
| memory | `memory_bytes()` of the table/automaton; peak RSS (`getrusage` or `/usr/bin/time -v`) | AC dense vs. sparse trade-off |

Always record: CPU model (`lscpu`), cache sizes, kernel, compiler version, glibc version,
git SHA. These go in every CSV row and in the paper's setup section.

## 4. Raw CSV schema (`results/csv/<experiment>_*.csv`)

One row per (configuration, pattern, repetition):

```
experiment,corpus,corpus_bytes,corpus_cps,algo_id,mode,pattern_file,pattern_idx,
pattern_bytes,pattern_cps,k,rep,preprocess_ns,search_ns,matches,
comparisons,shifts,shift_total,transitions,memory_bytes,
mb_per_s,mcp_per_s,cpu,compiler,flags,git_sha
```

- `algo_id` uses the IDs from [algorithms.md](algorithms.md) (`bmh-b-std`, `ac-cp-sparse`, …).
- Counter columns are empty in timing runs. Timing columns are empty in counter runs.
- `k` = number of patterns (1 for single-pattern; for "k × BMH" rows, the total over all *k* searches).

## 5. Statistics

- **Wilcoxon signed-rank test** (`scipy.stats.wilcoxon`), paired by pattern instance, for each
  comparison in [experiments.md](experiments.md). Significance level α = 0.01, Holm correction
  within each experiment.
- Report the **effect size** too (median speed ratio), not only *p*.
- **Performance profiles** (Dolan–Moré): for each algorithm, the fraction of (corpus, pattern)
  instances where it is within a factor τ of the best.

## 6. Threats to validity (keep this list updated; it becomes a paper section)

- CPU frequency scaling and thermal throttling → pinning, governor, medians, IQR.
- Library SIMD hides the algorithmic differences → scalar vs. SIMD reported separately (A5).
- Corpus choice → three Arabic genres, two English controls, synthetic isolation.
- Pattern selection bias → seeded sampling from the corpus, stratified buckets.
- Single machine → state it. If time allows, rerun E1 on a second CPU.
