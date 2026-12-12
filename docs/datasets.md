# Datasets and Pattern Suites

Owner: **Member 4**. Corpus files are **never committed** because they are too large and some
licences forbid it. They are rebuilt by scripts in `scripts/data/` from fixed URLs and seeds.
Only small samples used by tests may be committed (under `tests/data/`, < 100 KB).

## 1. Real corpora

| Name (file stem) | Language | Size | Why | Source |
|------------------|----------|------|-----|--------|
| `tanzil_tashkeel` | Classical Arabic, with diacritics | ~1.5 MB | Diacritics ablation (A2), clean text | [tanzil.net/download](https://tanzil.net/download/) (Simple text) |
| `tanzil_plain` | same text, no diacritics | ~1 MB | Pair for A2 | Tanzil "Simple Clean" |
| `arwiki` | Modern Standard Arabic | 50–200 MB slice | Large realistic text; mixed Latin and digits | [dumps.wikimedia.org/arwiki](https://dumps.wikimedia.org/arwiki/) |
| `openiti` | Classical Arabic prose | 10–100 MB | Different vocabulary and word-length distribution | [github.com/OpenITI](https://github.com/OpenITI) |
| `enwiki_bytes_<X>` | English | = bytes of X | Byte-matched control | [dumps.wikimedia.org/enwiki](https://dumps.wikimedia.org/enwiki/) |
| `enwiki_chars_<X>` | English | = code points of X | Character-matched control | same |
| `pizzachili_english` | English | 50 / 100 / 200 MB | Standard benchmark, compare with published numbers | [pizzachili.dcc.uchile.cl](http://pizzachili.dcc.uchile.cl/texts.html) |

**Why two English controls.** An Arabic file of 10 MB has about 5–6 M characters. Comparing it
with 10 MB of English compares different amounts of *text*, and comparing it with 5.5 MB compares
different amounts of *bytes*. We report both, together with both MB/s and Mcp/s
([methodology.md](methodology.md) §3), so no comparison favours one side by construction.

**Licences.** Tanzil allows verbatim redistribution with attribution but forbids modification,
so we download it and do not commit it. The Wikipedia text is CC BY-SA. Check the OpenITI
licence per text. Record every source in `datasets/MANIFEST.json` (URL, sha256, date).

## 2. Synthetic corpora (isolate causes, H7)

| File | Content | Isolates |
|------|---------|----------|
| `ascii_uniform_a26` | uniform random over 26 letters + spaces | English-like byte structure without language statistics |
| `ascii_uniform_a36` | uniform over 36 symbols | alphabet-size effect |
| `utf8_2byte_uniform` | each char = lead in {D8, D9} + uniform trail byte | the UTF-8 lead-byte skew alone |
| `repetitive_a_b` | `aaaa…ab` | BMH / naive worst case, KMP's linear guarantee |

## 3. Cleaning rules

- Valid UTF-8, **NFC**, LF line endings, no BOM.
- Wikipedia: strip markup (use a plain-text extractor), keep the article text only.
- Keep digits, Latin words, and punctuation that occur naturally in Arabic text. Do not "purify"
  the text. Report the share of bytes that are 0xD8/0xD9 per corpus in `datasets/STATS.csv`.
- Scaling slices for E4: `<corpus>_100K`, `_1M`, `_10M`, `_100M`, cut at a character boundary.

## 4. Pattern suites

Generated per corpus by `make_patterns.py` with a fixed seed. Patterns are sampled from the
corpus itself (held out by seed, not hand-picked).

| Dimension | Buckets |
|-----------|---------|
| Length *m* (code points) | `very_short` 2–3 (e.g. في، من، على), `medium` 5–10, `long` 20–50, `very_long` 100+ |
| Frequency | `frequent` (top-frequency words), `rare` (1–5 hits), `absent` (0 hits, in-alphabet) |
| Set size *k* (multi-pattern) | 10, 100, 1 000, 10 000 |

Note the byte lengths differ: an Arabic `very_short` pattern is 4–6 bytes, an English one 2–3.
Analyses report *m* both in characters and in bytes.

## 5. File formats (contract for Members 1–3 and 5)

| Path | Format |
|------|--------|
| `datasets/{arabic,english,synthetic}/<name>.txt` | one corpus per file, raw UTF-8, read whole into memory |
| `datasets/patterns/<corpus>/len_<bucket>_<freq>.txt` | one UTF-8 pattern per line, `#` comments allowed |
| `datasets/patterns/<corpus>/multi_k<k>.txt` | same format, *k* lines |
| `datasets/patterns/<corpus>/META.json` | seed, corpus sha256, hit count per pattern |
| `datasets/STATS.csv` | `file,bytes,code_points,pct_bytes_D8_D9,distinct_bytes,distinct_code_points` |

Patterns may not contain newlines. Multi-line patterns are out of scope.
