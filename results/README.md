# Benchmark results

Run `./build/benchmark` and then `python3 analysis/analyze.py` from the repository root.

| CSV file | Measurements |
| --- | --- |
| results_en.csv, results_ar.csv | Every pattern separately on the raw UTF-8 text |
| results_single.csv | The two per-language files combined |
| results_multi.csv | Full pattern lists on UTF-8 bytes, copied from the full-list sweep rows |
| results_sweep.csv | Identical ordered prefixes in UTF-8 bytes and decoded Unicode scalar values |

Each round runs all three algorithms once per individual pattern. At a sweep prefix, a round runs all six algorithm and representation combinations once. The starting case rotates by one slot each round. Across 21 measured rounds, each case occupies each slot seven times for individual patterns and three or four times for sweep prefixes. Comparisons of close medians also need to consider the observed minimum and maximum times.

Each timed run builds all matchers, records a timestamp, searches and materializes all matches, then records a second timestamp before destroying the results or matchers. KMP and BMH build a table per pattern and return positions grouped by pattern. Aho-Corasick builds a single trie and returns (ID, offset) pairs. Timings include these native result allocations. File I/O, UTF-8 decoding, correctness checks and teardown are outside both phases. Each median is calculated from its own samples. The total is measured for each complete run before computing its median.

`RetainedHeapBytes` counts live bytes requested through the matcher memory resource immediately after preprocessing in a separate untimed pass. It includes tables, trie storage, hash buckets/nodes, IDs and the KMP/BMH batch vector. It excludes stack objects, input buffers, decoded strings, transient build allocations, allocator overhead, and search results. It measures retained matcher storage rather than peak process memory.

## Reading a consistent run

The benchmark stages all five CSVs and renames each complete file into place. Each row carries the same random `Generation` identifier for one invocation. An interruption or concurrent publisher can leave files from different runs. The analysis reads each CSV once and verifies a common identifier across every row in all five before writing plots or tables. Other consumers combining files should check the same column. A successful run with no competing writer restores a complete set.

## Environment for these CSVs

| Setting | Value |
| --- | --- |
| CPU | Intel Core i7-13620H |
| OS kernel | Linux 7.3.4-arch1-2 |
| Compiler and build | GCC 16.2.1, CMake 4.5.1, Release (-O3 -DNDEBUG), -Wall -Wextra, C++17 |
| Command | benchmark with defaults, 3 warm-ups and 21 timed runs per case, one copy of each text |
| Corpora | English 28,525 bytes and 35 patterns, Arabic 27,811 bytes and 30 patterns |

The results use the checked-in data described in [dataset provenance](../datasets/README.md).
