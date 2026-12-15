"""Analyse benchmark results and generate plots and summary tables.

Usage (from the repository root):
    python3 analysis/analyze.py

Reads:  results/csv/results_{single,multi,sweep,en,ar}.csv
Writes: results/plots/*.png, results/tables/*.md
"""

import csv
from pathlib import Path
import sys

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


def multi_summary(multi):
    table = multi[["Dataset", "Algorithm", "PatternCount", "Matches"]].copy()
    table["PreprocessUs"] = (multi["PreprocessMedianNs"] / 1000).round(1)
    table["SearchUs"] = (multi["SearchMedianNs"] / 1000).round(1)
    table["TotalUs"] = (multi["TotalMedianNs"] / 1000).round(1)
    aho_ns = multi[multi["Algorithm"] == "Aho-Corasick"].set_index("Dataset")["TotalMedianNs"]
    table["TimesSlowerThanAho"] = (
        multi["TotalMedianNs"] / multi["Dataset"].map(aho_ns)).round(2)
    return table


def plot_multi(multi):
    """All patterns at once: KMP/BMH loop vs one Aho-Corasick pass."""
    table = multi_summary(multi)
    write_table(table.set_index(["Dataset", "Algorithm"]).astype(object).fillna(""),
                "multi_pattern.md")

    fig, axes = plt.subplots(1, 2, figsize=(10, 4), sharey=True)
    for ax, lang in zip(axes, LANGUAGES):
        data = multi[multi["Dataset"] == lang].set_index("Algorithm")
        for i, alg in enumerate(ALGORITHMS):
            row = data.loc[alg]
            ax.bar(i, row["TotalMedianNs"] / 1e6, color=COLORS[alg])
        ax.set_xticks(range(len(ALGORITHMS)), ALGORITHMS)
        count = int(data["PatternCount"].iloc[0])
        ax.set_title(f"{lang} ({count} patterns)")
    axes[0].set_ylabel("Median total time (ms)")
    fig.suptitle("Multi-pattern search")
    save(fig, "multi_pattern.png")


def plot_sweep(sweep):
    """Plot measured totals for each ordered prefix and representation."""
    fig, axes = plt.subplots(2, 2, figsize=(11, 7), sharey=True)
    for row, mode in zip(axes, ("byte", "codepoint")):
        for ax, lang in zip(row, LANGUAGES):
            data = sweep[(sweep["Dataset"] == lang) & (sweep["Representation"] == mode)]
            for alg in ALGORITHMS:
                d = data[data["Algorithm"] == alg].sort_values("PatternCount")
                ax.plot(d["PatternCount"], d["TotalMedianNs"] / 1e6,
                        marker="o", label=alg, color=COLORS[alg])
            ax.set_title(f"{lang}, {mode}")
            ax.set_xlabel("Patterns in prefix")
        row[0].set_ylabel("Median total time (ms)")
    axes[0, 0].legend()
    save(fig, "pattern_count.png")

    full = sweep[sweep["PatternCount"] == sweep.groupby("Dataset")["PatternCount"].transform("max")].copy()
    full["TotalUs"] = (full["TotalMedianNs"] / 1000).round(1)
    write_table(full.set_index(["Dataset", "Representation", "Algorithm"])[
        ["PatternCount", "TextUnits", "Matches", "TotalUs", "RetainedHeapBytes"]],
        "representations.md")


def load_results(directory):
    # The Python CSV engine preserves NUL characters in benchmark patterns.
    # Allow patterns longer than its default field limit for this read.
    previous_limit = csv.field_size_limit()
    try:
        try:
            csv.field_size_limit(sys.maxsize)
        except OverflowError:
            # Older Python versions take a 32-bit C long on 64-bit Windows.
            csv.field_size_limit(2**31 - 1)
        return _read_results(directory)
    finally:
        csv.field_size_limit(previous_limit)


def _read_results(directory):
    frames = {}
    generation = None
    for name in ("single", "multi", "sweep", "en", "ar"):
        frame = pd.read_csv(directory / f"results_{name}.csv", dtype={"Generation": str},
                            keep_default_na=False, engine="python")
        if frame.empty or "Generation" not in frame:
            raise ValueError(f"Missing benchmark generation in results_{name}.csv")
        ids = frame["Generation"]
        if generation is None:
            generation = ids.iloc[0]
        if not generation or not ids.eq(generation).all():
            raise ValueError("Mixed benchmark generations. Rerun the benchmark and analysis.")
        frames[name] = frame
    return frames["single"], frames["multi"], frames["sweep"]


def main():
    single, multi, sweep = load_results(CSV)
    PLOTS.mkdir(parents=True, exist_ok=True)
    TABLES.mkdir(parents=True, exist_ok=True)

    # The CSVs call it "Aho"; use the full name in plots and tables.
    for df in (single, multi, sweep):
        df["Algorithm"] = df["Algorithm"].replace("Aho", "Aho-Corasick")
    single["NsPerByte"] = single["TotalMedianNs"] / single["TextBytes"]

    plot_language_comparison(single)
    plot_pattern_length(single)
    plot_spread(single)
    plot_multi(multi)
    plot_sweep(sweep)


if __name__ == "__main__":
    main()
