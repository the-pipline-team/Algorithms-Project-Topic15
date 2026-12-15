"""Analyse benchmark results and generate plots and summary tables.

Usage (from the repository root):
    python3 analysis/analyze.py

Reads:  results/csv/results_single.csv, results/csv/results_multi.csv
Writes: results/plots/*.png, results/tables/*.md
"""

from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import pandas as pd

ROOT = Path(__file__).resolve().parent.parent
CSV = ROOT / "results" / "csv"
PLOTS = ROOT / "results" / "plots"
TABLES = ROOT / "results" / "tables"

ALGORITHMS = ["KMP", "BMH", "Aho-Corasick"]
LANGUAGES = ["English", "Arabic"]
COLORS = {"KMP": "#4C72B0", "BMH": "#DD8452", "Aho-Corasick": "#55A868"}


def save(fig, name):
    fig.tight_layout()
    fig.savefig(PLOTS / name, dpi=150)
    plt.close(fig)
    print("wrote", PLOTS / name)


def write_table(df, name):
    path = TABLES / name
    path.write_text(df.to_markdown() + "\n", encoding="utf-8")
    print("wrote", path)


def plot_language_comparison(single):
    """Median time per text byte for each algorithm and language."""
    table = (
        single.groupby(["Algorithm", "Dataset"])["NsPerByte"]
        .median()
        .unstack()
        .reindex(index=ALGORITHMS, columns=LANGUAGES)
        .round(2)
    )
    write_table(table, "single_ns_per_byte.md")

    fig, ax = plt.subplots(figsize=(7, 4))
    table.plot.bar(ax=ax, rot=0)
    ax.set_ylabel("Median ns per text byte")
    ax.set_xlabel("")
    ax.set_title("Single-pattern search: English vs Arabic")
    save(fig, "single_language_comparison.png")


def plot_pattern_length(single):
    """Total time against pattern length (in bytes)."""
    fig, axes = plt.subplots(1, 2, figsize=(11, 4), sharey=True)
    for ax, lang in zip(axes, LANGUAGES):
        data = single[single["Dataset"] == lang]
        for alg in ALGORITHMS:
            d = data[data["Algorithm"] == alg]
            ax.scatter(d["PatternLength"], d["TotalMedianNs"] / 1000,
                       label=alg, color=COLORS[alg], alpha=0.8)
        ax.set_title(lang)
        ax.set_xlabel("Pattern length (UTF-8 bytes)")
    axes[0].set_ylabel("Median total time (µs)")
    axes[0].legend()
    fig.suptitle("Effect of pattern length")
    save(fig, "pattern_length.png")


def plot_spread(single):
    """Box plot of median times, to show variation across patterns."""
    fig, axes = plt.subplots(1, 2, figsize=(10, 4), sharey=True)
    for ax, lang in zip(axes, LANGUAGES):
        data = single[single["Dataset"] == lang]
        groups = [data[data["Algorithm"] == a]["TotalMedianNs"] / 1000
                  for a in ALGORITHMS]
        ax.boxplot(groups)
        ax.set_xticks(range(1, len(ALGORITHMS) + 1), ALGORITHMS)
        ax.set_title(lang)
    axes[0].set_ylabel("Median total time per pattern (µs)")
    fig.suptitle("Spread of single-pattern times")
    save(fig, "single_spread.png")


def plot_multi(multi):
    """All patterns at once: KMP/BMH loop vs one Aho-Corasick pass."""
    table = multi[["Dataset", "Algorithm", "PatternCount", "Matches"]].copy()
    table["PreprocessUs"] = (multi["PreprocessMedianNs"] / 1000).round(1)
    table["SearchUs"] = (multi["SearchMedianNs"] / 1000).round(1)
    table["TotalUs"] = (multi["TotalMedianNs"] / 1000).round(1)
    aho_total = table[table["Algorithm"] == "Aho-Corasick"].set_index("Dataset")["TotalUs"]
    table["TimesSlowerThanAho"] = (
        table["TotalUs"] / table["Dataset"].map(aho_total)).round(2)
    write_table(table.set_index(["Dataset", "Algorithm"]).astype(object).fillna(""),
                "multi_pattern.md")

    fig, axes = plt.subplots(1, 2, figsize=(10, 4), sharey=True)
    for ax, lang in zip(axes, LANGUAGES):
        data = multi[multi["Dataset"] == lang].set_index("Algorithm")
        for i, alg in enumerate(ALGORITHMS):
            row = data.loc[alg]
            if alg == "Aho-Corasick":
                pre = row["PreprocessMedianNs"] / 1e6
                search = row["SearchMedianNs"] / 1e6
                ax.bar(i, search, color=COLORS[alg], label="Aho-Corasick search")
                ax.bar(i, pre, bottom=search, color="#2E6B3A",
                       label="Aho-Corasick preprocessing")
            else:
                ax.bar(i, row["TotalMedianNs"] / 1e6, color=COLORS[alg])
        ax.set_xticks(range(len(ALGORITHMS)), ALGORITHMS)
        count = int(data["PatternCount"].iloc[0])
        ax.set_title(f"{lang} ({count} patterns)")
    axes[0].set_ylabel("Median total time (ms)")
    axes[1].legend()
    fig.suptitle("Multi-pattern search")
    save(fig, "multi_pattern.png")


def main():
    PLOTS.mkdir(parents=True, exist_ok=True)
    TABLES.mkdir(parents=True, exist_ok=True)

    single = pd.read_csv(CSV / "results_single.csv")
    multi = pd.read_csv(CSV / "results_multi.csv")
    # The CSVs call it "Aho"; use the full name in plots and tables.
    for df in (single, multi):
        df["Algorithm"] = df["Algorithm"].replace("Aho", "Aho-Corasick")
    single["NsPerByte"] = single["TotalMedianNs"] / single["TextBytes"]

    plot_language_comparison(single)
    plot_pattern_length(single)
    plot_spread(single)
    plot_multi(multi)


if __name__ == "__main__":
    main()
