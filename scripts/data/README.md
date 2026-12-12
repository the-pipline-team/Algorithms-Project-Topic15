# scripts/data. Owner: Member 4

Scripts that download, clean, and generate all data. Planned:

| Script | Does |
|--------|------|
| `fetch_corpora.py` | download Tanzil (±tashkeel), Arabic/English Wikipedia, OpenITI, Pizza&Chili, and record URL + sha256 |
| `clean_corpus.py` | NFC, strip markup, byte-matched + char-matched English slices, size slices 100K…100M |
| `make_synthetic.py` | uniform ASCII, synthetic 2-byte UTF-8 (0xD8/0xD9 lead), `aaa…b` |
| `make_patterns.py` | stratified pattern suites (length × frequency, multi-pattern k = 10…10 000), fixed seed |

Rules and file formats: [docs/datasets.md](../../docs/datasets.md).
