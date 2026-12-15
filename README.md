# Arabic and English String Matching

A course project for **Introduction to Algorithms** (Topic 15) at Kafr El-Sheikh University, Faculty of Artificial Intelligence, supervised by Dr. Fatma Talaat. Built by [The Pipeline](https://github.com/the-pipline-team) team.

We implemented **Knuth–Morris–Pratt (KMP)**, **Boyer–Moore–Horspool (BMH)**, and **Aho–Corasick** in C++17 and measured how they behave on Arabic and English text, on both UTF-8 bytes and decoded Unicode code points.

> **Project status:** this is a student experiment, not a released tool. There are no releases or prebuilt binaries, no stable interface, and no support for outside use. The code is published so the results can be checked and reproduced by building from source. No license has been chosen yet.

## How to run it

You need CMake 3.20 or newer and a C++17 compiler. From the repository root:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

Search the bundled Arabic text for its pattern list with all three algorithms:

```bash
./build/string_matching datasets/arabic/wikipedia_ar.txt datasets/arabic/patterns_ar.txt
```

Use `datasets/english/wikipedia_en.txt` and `datasets/english/patterns_en.txt` for English. Add `kmp`, `bmh` or `ac` at the end to run one algorithm. Each result lists every match as a zero-based byte offset; for example, `ana` in `banana` is found at `[1, 3]`.

Run the tests:

```bash
ctest --test-dir build --output-on-failure
```

One test checks the plotting script and is skipped unless the Python packages in `analysis/requirements.txt` are installed.

Repeat the timing experiment, writing the results to a separate folder so the bundled ones stay as they are:

```bash
./build/benchmark --out /tmp/string-matching-results
```

Timings depend on the machine, so they will differ from ours; the match counts will not.

## What we found

On one English text (28,525 bytes, 35 patterns) and one Arabic text (27,811 bytes, 30 patterns):

- **One pattern at a time:** KMP was fastest on English (0.60 ns per byte) and BMH on Arabic (1.13 ns per byte).
- **The full pattern list:** Aho–Corasick was fastest in both languages: 382.9 µs on English and 335.3 µs on Arabic, against 1,920.5 µs for KMP on Arabic.
- **Bytes vs code points:** on Arabic, all three ran faster on decoded code points, because the text shrinks from 27,811 bytes to 15,155 code points. KMP gained the most (3.7×).
- **Memory:** Aho–Corasick retained the most matcher memory: 109,808 bytes for the Arabic list, about 19× KMP.

All three algorithms reported the same matches: **390** in English and **264** in Arabic.

![Performance by pattern count](results/plots/pattern_count.png)

These numbers come from one machine and one text and query list per language. They do not establish a general performance ranking or isolate the effect of language. Details:

- [Results and interpretation](docs/analysis.md)
- [Benchmark methodology and environment](results/README.md)
- [Dataset hashes and provenance](datasets/README.md)

The original dataset article URLs, revisions, and attribution records are unavailable. The provenance document records this limitation and provides hashes for the bundled inputs.

## Team

| Member | Work |
| --- | --- |
| [Sama Mohamed](https://github.com/Sooou2006) | Team lead and main developer; Arabic and English datasets |
| [Youssef Mohamed Elsayed](https://github.com/Youssefelaskandrany) | Analysis, plots, paper, and presentation |
| [Mariam Emad](https://github.com/mariamemadsheta-cloud) | KMP and its tests |
| [Mostafa Karam](https://github.com/mostafa947) | Benchmarking system and experiments |
| [Gasser Mohamed](https://github.com/gasse4) | Boyer–Moore–Horspool and its tests |
| [Nader El-Sayed](https://github.com/abonader7) | Aho–Corasick and its tests |

More detail on the benchmark options, output files and plotting is in [docs/development.md](docs/development.md).
