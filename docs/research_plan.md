# Research Plan

## 1. Research question

> Do KMP, Boyer–Moore–Horspool, and Aho–Corasick exhibit different relative performance
> rankings on Arabic UTF-8 text than on English ASCII text, and does operating directly on
> raw UTF-8 bytes outperform decoding to Unicode code points across varying pattern
> lengths and pattern-set sizes?

## 2. Why this is interesting

Exact string matching is usually studied and benchmarked on ASCII English: 1 byte per
character, an effective alphabet of roughly 26–95 well-distributed byte values. Under that
model the textbook picture is:

| Algorithm | Complexity | Textbook practical behaviour |
|-----------|-----------|------------------------------|
| Boyer–Moore–Horspool (BMH) | O(m + \|Σ\|) prep, O(n/m) average, O(nm) worst | Dominates single-pattern search: a bad-character mismatch skips up to *m* characters |
| Knuth–Morris–Pratt (KMP) | O(m) prep, O(n + m) worst | Linear guarantee, no backtracking, but no skipping and higher per-character cost, so it usually loses to BMH |
| Aho–Corasick (AC) | O(Σ mᵢ) prep, O(n + z) search | Best for many patterns at once, but the automaton costs memory and cache misses |

### Arabic UTF-8 breaks the assumptions

ASCII letters are 1 byte in UTF-8. Arabic letters (U+0600–U+06FF) are **2 bytes**: the core
alphabet and the diacritics (U+0621–U+0652) have the lead byte **0xD8 or 0xD9**, and the
trailing byte (0x80–0xBF) carries the letter's identity. Spaces and ASCII punctuation stay 1 byte.

```
ب  U+0628  ->  D8 A8          في  ->  D9 81 D9 8A        (2 letters = 4 bytes)
َ   U+064E  ->  D9 8E  (fatha, a diacritic: one more 0xD9 pair per marked letter)
```

This creates two structural anomalies:

1. **Byte-level alphabet skew.** Close to half of all bytes in Arabic text are 0xD8/0xD9.
   - *BMH:* when the window's last byte is a lead byte, the shift is almost always 1, because the
     pattern's second-to-last byte is also 0xD8/0xD9. This limits the sublinear advantage.
   - *KMP:* repeated lead bytes give many short partial prefix matches, so the failure function
     falls back more often.
2. **Bytes vs. code points.** Decoding to UTF-32 (`char32_t`) gives back a clean 1 character =
   1 symbol alphabet, but:
   - it doubles memory compared with Arabic UTF-8 (4 bytes vs. 2 bytes per letter) and increases
     L1/L2 pressure;
   - 256-entry tables no longer cover the alphabet, so BMH shift tables and AC transitions need
     remapping or hashing;
   - decoding itself costs time, which an end-to-end measurement has to include.

## 3. Hypotheses

Each hypothesis maps to experiments in [experiments.md](experiments.md).

| ID | Hypothesis | Tested by |
|----|-----------|-----------|
| H1 | Byte-level BMH's advantage over KMP is clearly smaller on Arabic UTF-8 than on English at the same character length *m*, because its average shift relative to *m* in bytes is lower | E1, E3 |
| H2 | Pre-decoded code-point BMH restores English-like average shifts (in characters), but once decoding cost is included (end-to-end), byte mode is as fast or faster | E2 / A1 |
| H3 | A UTF-8-aware byte BMH (shift on the distinctive trailing byte / 2-byte pairs) beats standard byte BMH on Arabic and costs nothing on English | A3 |
| H4 | The crossover *k\** where Aho–Corasick beats *k* × BMH differs between Arabic and English. Byte-level AC on Arabic has about 2× the trie depth, so more cache misses | E5, A4 |
| H5 | Diacritics (tashkeel) lower byte-level BMH throughput: there are more 0xD9 bytes, and patterns get longer in bytes but not more distinctive | A2 |
| H6 | SIMD library baselines (`memmem`, `std::string_view::find`) beat all scalar implementations on both languages, and their ranking is less sensitive to the language | A5 |
| H7 | The ranking change comes from the UTF-8 byte structure, not from natural-language statistics: synthetic 2-byte UTF-8 behaves like Arabic, and uniform ASCII behaves like English | E6 |

A hypothesis that turns out **false** is still a result. We report it with the measurements.

## 4. Correctness argument for byte-level matching on UTF-8

UTF-8 is **self-synchronizing**. Lead bytes (`0xxxxxxx`, `11xxxxxx`) and continuation bytes
(`10xxxxxx`) are disjoint sets. So a valid UTF-8 pattern can only match a valid UTF-8 text at
a character boundary, and byte-level exact matching finds exactly the same matches as
code-point matching. The test suite should check this on every test case.

Byte matching is **semantically** insufficient when equivalence is needed instead of
identity: hamza variants (أ / إ / آ vs. ا), optional diacritics, tatweel (ـ), Unicode
normalization (NFC vs. NFD), or case folding for Latin text. These are **out of scope**: we
measure exact matching after NFC normalization, and we name these cases in the paper as
limitations and future work.

## 5. Scope

**In scope:** exact single-pattern and multi-pattern matching; byte mode vs. code-point mode;
Arabic (Classical, Quranic, Modern Standard) vs. English; scalar self-implemented algorithms
vs. library and SIMD baselines.

**Out of scope:** approximate matching, regex, indexing (suffix arrays / FM-index), morphological
or normalized matching, GPU.
