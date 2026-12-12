# Experiments, Ablations, and Analysis Cases

Each row names its owner, its inputs, and the figure or table it produces. The results file
prefix is the ID (`results/csv/E1_*.csv`).

## 1. Main experiments

| ID | Question | Algorithms | Corpora | Patterns | Output | Hyp. |
|----|----------|-----------|---------|----------|--------|------|
| **E0** | Is the harness sane? Do the English numbers resemble the literature? | all single-pattern, byte | `pizzachili_english` | all length buckets | table | — |
| **E1** | Does the ranking change between Arabic and English? | all single-pattern + libs, byte | 3 Arabic + both English controls | length × frequency | main ranking table, performance profile | H1 |
| **E2** | Bytes vs. code points | kmp, bmh: `b`, `cp`, `cpe` | `arwiki`, `tanzil_plain`, English controls | all length buckets | `fig_bytes_vs_cp` | H2 |
| **E3** | Throughput vs. pattern length *m* | all single-pattern | `arwiki` vs. `enwiki_chars_arwiki` | *m* sweep 2…200 chars | `fig_throughput_m` | H1 |
| **E4** | Scaling with text size *n*: cache cliffs | best variant of each algo | `arwiki_*`, `enwiki_*` 100 KB…100 MB | `medium_rare` | `fig_scaling_n` (log-log) | — |
| **E5** | Multi-pattern crossover *k\** | all AC layouts vs. *k* × `bmh-b-std` vs. `lib-ac-vs` | `arwiki`, `enwiki_bytes_arwiki` | `multi_k{10,100,1000,10000}` | `fig_crossover_k` | H4 |
| **E6** | Language statistics or byte structure? | all single-pattern, byte | synthetic set | medium | table | H7 |

## 2. Ablations (change one factor at a time)

| ID | Factor | Compare | Corpus | Hyp. |
|----|--------|---------|--------|------|
| **A1** | Representation | `b` vs. `cp` (search only) vs. `cpe` (decode + search) | as in E2 | H2 |
| **A2** | Diacritics | `tanzil_tashkeel` vs. `tanzil_plain`, same patterns with/without tashkeel | Tanzil | H5 |
| **A3** | UTF-8-aware BMH | `bmh-b-std` vs. `bmh-b-u8` | Arabic + English (must not regress English) | H3 |
| **A4** | AC transition layout | `dense` vs. `range` vs. `sparse` vs. `hash`: time, `memory_bytes`, LLC misses | E5 inputs | H4 |
| **A5** | Scalar vs. SIMD | best scalar vs. `lib-memmem`, `lib-svfind`, `lib-ac-vs` | E1 inputs | H6 |
| **A6** *(cheap)* | BMH code-point table | `bmh-cp-range` vs. `bmh-cp-hash` | `arwiki` | — |

## 3. Concrete analysis cases (the rubric needs at least 3, explained in depth)

| ID | Case | What to show | Evidence |
|----|------|-------------|----------|
| **C1** | Short Arabic patterns (في، من، على) | Arabic *m* = 4–6 bytes looks like a larger max shift than English *m* = 2–3, but lead bytes cap the real shift | average-shift histogram, comparisons/char |
| **C2** | One verse/pattern, diacritized vs. plain | how tashkeel changes the shift table and byte distribution of a single pattern | the shift table printed for both, throughput |
| **C3** | UTF-8 self-synchronization | why byte matching is correct (no false boundary matches), and where it is semantically insufficient (أ/إ/آ vs. ا) | tests + worked example |
| **C4** | AC crossover *k\** Arabic vs. English | whether 2× trie depth in byte mode raises L2/L3 misses and moves *k\** | `perf stat` LLC misses vs. *k* |

## 4. Figure / table checklist for the paper

- [ ] T1 corpus statistics (bytes, code points, % 0xD8/0xD9): from `STATS.csv`
- [ ] T2 main ranking (E1), median MB/s and Mcp/s with IQR
- [ ] T3 significance table (Wilcoxon, Holm)
- [ ] F1 throughput vs. *m* (E3)
- [ ] F2 bytes vs. code points (E2/A1)
- [ ] F3 scaling vs. *n* (E4)
- [ ] F4 crossover vs. *k* (E5)
- [ ] F5 tashkeel (A2)
- [ ] F6 performance profile (E1)
