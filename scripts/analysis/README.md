# scripts/analysis. Owner: Member 5

Turns `results/csv/` into tables and figures. Planned:

| Script | Does |
|--------|------|
| `aggregate.py` | median + IQR of MB/s and Mcp/s per configuration, LaTeX tables |
| `stats_tests.py` | Wilcoxon signed-rank (α = 0.01, Holm), effect sizes |
| `plots.py` | scaling vs. n, throughput vs. m, crossover vs. k, bytes vs. code points, tashkeel, performance profiles |

Protocol and CSV schema: [docs/methodology.md](../../docs/methodology.md). Figure list: [docs/experiments.md](../../docs/experiments.md).
