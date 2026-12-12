# datasets. Owner: Member 4

**Corpus files are not committed** (size + licences). They are rebuilt by `scripts/data/`.

| Folder | Contents |
|--------|----------|
| `arabic/` | `tanzil_tashkeel.txt`, `tanzil_plain.txt`, `arwiki*.txt`, `openiti*.txt` |
| `english/` | `enwiki_bytes_<X>.txt`, `enwiki_chars_<X>.txt` (matched to Arabic corpus X), `pizzachili_english*.txt` |
| `synthetic/` | uniform ASCII, synthetic 2-byte UTF-8, repetitive `aaa…b` |
| `patterns/<corpus>/` | `len_<bucket>_<freq>.txt`, `multi_k<k>.txt`, `META.json` |
| `MANIFEST.json` | source URL, sha256, download date of every file |
| `STATS.csv` | bytes, code points, % of bytes that are 0xD8/0xD9, per corpus |

Full details: [docs/datasets.md](../docs/datasets.md).
