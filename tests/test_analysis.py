"""Regression tests for benchmark CSV loading and summary tables."""
import csv
from pathlib import Path
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "analysis"))
try:
    from analyze import load_results, multi_summary
    import pandas as pd
except ModuleNotFoundError as error:
    if error.name in {"matplotlib", "pandas"}:
        sys.exit(77)
    raise


with tempfile.TemporaryDirectory() as directory:
    root = Path(directory)
    for name in ("single", "multi", "sweep", "en", "ar"):
        (root / f"results_{name}.csv").write_text("Generation,Matches\n0001,1\n0001,2\n")
    pattern = "a" * 131072 + "\x00"
    (root / "results_single.csv").write_text(f"Generation,Pattern\n0001,{pattern}\n")
    previous_limit = csv.field_size_limit()
    single, _, _ = load_results(root)
    assert single.at[0, "Pattern"] == pattern
    assert csv.field_size_limit() == previous_limit
    for content in ("Generation,Matches\n0002,1\n", "Generation,Matches\n0001,1\n0002,2\n",
                    "Matches\n1\n", "Generation,Matches\n", 'Generation,Pattern\n0001,"unfinished\n'):
        (root / "results_ar.csv").write_text(content)
        try:
            load_results(root)
        except ValueError:
            assert csv.field_size_limit() == previous_limit
            continue
        raise AssertionError("analysis accepted an inconsistent or unmarked run")


multi = pd.DataFrame({
    "Dataset": ["English"] * 3,
    "Algorithm": ["KMP", "BMH", "Aho-Corasick"],
    "PatternCount": [1] * 3,
    "Matches": [1] * 3,
    "PreprocessMedianNs": [0] * 3,
    "SearchMedianNs": [85, 129, 331],
    "TotalMedianNs": [85, 129, 331],
})
assert multi_summary(multi)["TimesSlowerThanAho"].tolist() == [0.26, 0.39, 1.0]
