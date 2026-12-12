# Algorithms and Baselines

Every configuration has an **ID**. The ID is used in CSV files, plots, and the paper, so the
names stay identical everywhere.

ID format: `<algo>-<mode>[-<variant>]`. The modes are `b` = byte (UTF-8), `cp` = pre-decoded
UTF-32, and `cpe` = decode + search (end-to-end).

## 1. Self-implemented (C++20, scalar, `-O3 -march=native`)

### Naive reference (`naive`). Owner: Member 1
- Brute force, O(nm). It is the **correctness oracle** for every test. It is only used for
  timing claims as a "sanity floor".
- Header-only is fine. Every test compares against it.

### Knuth–Morris–Pratt (`kmp`). Owner: Member 1
| ID | Description |
|----|------------|
| `kmp-b-std`, `kmp-cp-std` | Classic LPS failure table, `std::vector<int32_t>` |
| `kmp-b-opt`, `kmp-cp-opt` | Strong failure links: when `P[lps[j]] == P[j]`, follow the link again at build time, so a known-failing comparison is skipped |

Engineering notes:
- Store the failure table contiguously and keep the pattern copy next to it.
- Report all overlapping matches. After a full match, continue from `fail[m]`.
- Counters: `comparisons` counts every `text[i] == P[j]` test, `transitions` counts every
  failure-link follow.

### Boyer–Moore–Horspool (`bmh`). Owner: Member 2
| ID | Mode | Shift table |
|----|------|------------|
| `bmh-b-std` | byte | 256 × `uint32_t` on the stack/object (1 KB, fits in L1) |
| `bmh-b-u8` | byte | **UTF-8-aware** (ablation A3): see below |
| `bmh-cp-range` | code point | 256 entries for U+0600–U+06FF, 128 for ASCII, fallback value *m* for everything else |
| `bmh-cp-hash` | code point | flat hash table (`std::unordered_map<char32_t,uint32_t>`, optionally an open-addressing table) |

**UTF-8-aware BMH idea (A3).** Standard byte BMH looks up the window's last byte. In Arabic
UTF-8 the pattern's last byte is a distinctive trailing byte, but the byte before it is
0xD8/0xD9, so a lead byte in the window gives shift 1. Candidate designs. Pick one, and
document the choice in the PR:
1. Index the shift table by the last **2 bytes** (65 536-entry table, or a hash of the pair).
   This is the Arabic analogue of q-gram BMH.
2. After computing the shift, advance to the next character boundary (skip continuation
   bytes), so the window never ends inside a character.

Both must stay correct on any valid UTF-8 input, including pure ASCII.

### Aho–Corasick (`ac`). Owner: Member 3
| ID | Mode | Transition layout |
|----|------|------------------|
| `ac-b-dense` | byte | 256 × `int32_t` per state, full goto function (DFA) |
| `ac-b-sparse` | byte | sorted edge list per state + failure links |
| `ac-b-hash` | byte | hash map per state |
| `ac-cp-range` | code point | dense 256 + 128 array for Arabic + ASCII, map fallback |
| `ac-cp-sparse` | code point | sorted edge list |
| `ac-cp-hash` | code point | hash map per state |

Engineering notes:
- Flatten the trie into `std::vector<Node>`. Index by `int32_t`, never by pointer.
- Build failure links by BFS. Use **output links** (dictionary suffix links) so a pattern that is a
  suffix of another pattern is reported ("he" inside "she").
- `memory_bytes()` must count the whole automaton. It feeds the memory metric.
- Expected effect: in byte mode an Arabic letter uses 2 trie levels, so the trie is about twice as
  deep as the code-point trie (`test_aho.cpp` checks: "بسم" → 7 states).

## 2. Library baselines (same machine, compiler, and flags). Owner: Member 2 (single), Member 3 (multi)

| ID | What | SIMD? |
|----|------|------|
| `lib-svfind` | `std::string_view::find` in a loop (libstdc++; uses `memchr` for the first char) | partly (memchr) |
| `lib-stdbmh` | `std::boyer_moore_horspool_searcher` (C++17 `<functional>`) | no |
| `lib-memmem` | glibc `memmem` (Two-Way algorithm, vectorized on recent glibc) | yes |
| `lib-ac-vs` | Vectorscan (Hyperscan fork) literal mode, see `baselines/vectorscan/` | yes |

Always record the glibc, libstdc++, and Vectorscan versions, and whether SIMD was enabled
(see [methodology.md](methodology.md) §3).

## 3. Summary of complexities

| Algorithm | Preprocessing | Search (worst) | Search (average) | Extra memory |
|-----------|--------------|----------------|------------------|-------------|
| Naive | none | O(nm) | O(n) for random text | O(1) |
| KMP | O(m) | O(n) | O(n) | O(m) |
| BMH | O(m + \|Σ\|) | O(nm) | O(n/m) for large \|Σ\| | O(\|Σ\|) |
| Aho–Corasick | O(Σmᵢ · \|Σ\|) dense, O(Σmᵢ) sparse | O(n + z) | O(n + z) | O(states · \|Σ\|) dense |
