# Results Analysis

This document analyses the benchmark results in `results/csv/`. The environment they were measured in is described in `results/README.md`.

To regenerate the plots and tables:

```bash
pip install -r analysis/requirements.txt
python3 analysis/analyze.py
```

## 1. Single-pattern search: English vs Arabic

The texts differ slightly in size (28,525 vs 27,811 bytes), so times are normalised to **nanoseconds per text byte**. Each value is the median over all patterns of that language.

| Algorithm | English | Arabic |
| --- | ---: | ---: |
| KMP | 2.46 | 4.71 |
| BMH | 1.78 | 1.37 |
| Aho-Corasick | 5.93 | 12.99 |

![Language comparison](../results/plots/single_language_comparison.png)

Observations:

- **BMH is the fastest single-pattern algorithm in both languages.** It is the only one that is faster on Arabic than on English.
- **KMP and Aho-Corasick are about 2× slower per byte on Arabic.**
- **Aho-Corasick is the slowest for a single pattern.** Building and walking an automaton costs more than a simple table lookup when there is only one pattern to find.

Why BMH is faster on Arabic: every Arabic letter takes 2 bytes in UTF-8, so the same word is about twice as long in bytes. BMH can skip up to the pattern length on each mismatch, so longer patterns give longer skips. Many Arabic letters also share the same first byte (`0xD8`/`0xD9`), but BMH looks at the last byte of the window, and that byte varies more.

Why KMP and Aho-Corasick are slower on Arabic: both read every byte of the text. Arabic text shares leading bytes, so partial matches happen more often. Each partial match makes the algorithm follow failure links back, which adds work.

## 2. Effect of pattern length

![Pattern length](../results/plots/pattern_length.png)

- **BMH gets faster as the pattern gets longer**, as its O(n/m) best case predicts. This is clearest in Arabic, where patterns reach 40 bytes.
- **KMP changes much less than BMH.** It reads every byte whatever the pattern length, as its O(n) bound predicts, but it still gets somewhat faster on longer patterns, especially in Arabic. Longer patterns have fewer partial matches to fall back from.
- **Aho-Corasick shows the most scatter** and is always above the other two.

![Spread](../results/plots/single_spread.png)

## 3. Multi-pattern search

KMP and BMH are run once per pattern. Aho-Corasick builds one automaton for all the patterns and scans the text once.

| Language | Patterns | KMP (µs) | BMH (µs) | Aho total (µs) | Aho preprocessing (µs) |
| --- | ---: | ---: | ---: | ---: | ---: |
| English | 35 | 2811.0 | 3238.7 | 692.9 | 50.0 |
| Arabic | 30 | 4234.5 | 1874.8 | 473.7 | 39.0 |

![Multi-pattern](../results/plots/multi_pattern.png)

- **Aho-Corasick is 4–9× faster than looping a single-pattern algorithm.** KMP and BMH scan the text once for each pattern; Aho-Corasick scans it only once in total.
- **Preprocessing is a small part of the cost:** about 7–8% of Aho-Corasick's total time.
- **All three algorithms report the same match counts** (390 in English, 264 in Arabic), which confirms they agree on the results.

## 4. Conclusions

1. **For a single pattern, use BMH.** It is fastest in both languages and benefits from the longer byte length of Arabic UTF-8.
2. **For many patterns, use Aho-Corasick.** Its single pass over the text beats any per-pattern loop.
3. **Language matters.** On UTF-8 bytes, Arabic text hurts the algorithms that read every byte (KMP, Aho-Corasick) and helps the one that skips (BMH).

## 5. Limitations

- **The texts are small (about 28 KB).** Some maximum run times are up to 6× the median (BMH, English, pattern `search`). Rerunning with `./build/benchmark --repeat 20` would give more stable numbers.
- **Only raw UTF-8 byte matching is measured.** Research question 2, which compares UTF-8 bytes with decoded Unicode code points (`char32_t`), is not covered by the current benchmark.
- **Memory use is not recorded.**
- **The results come from one machine and one compiler** (see `results/README.md`).
