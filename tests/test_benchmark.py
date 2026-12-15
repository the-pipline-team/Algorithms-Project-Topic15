"""Exercise publication, UTF-8 matching, and invalid inputs through the CLI."""
import csv
from pathlib import Path
import subprocess
import sys
import tempfile


def main():
    executable = Path(sys.argv[1]).resolve()
    with tempfile.TemporaryDirectory() as directory:
        root = Path(directory)
        out = root / "out"
        for language, tag in [("english", "en"), ("arabic", "ar")]:
            data = root / "datasets" / language
            data.mkdir(parents=True)
            (data / f"wikipedia_{tag}.txt").write_bytes("😀éé😀é".encode())
            (data / f"patterns_{tag}.txt").write_bytes("é\r\n😀é\n😀é\rx\n,\"x\n".encode())

        def run(*args):
            return subprocess.run([executable, "--root", root, "--out", out,
                                   "--runs", "1", "--warmup", "0", *args],
                                  capture_output=True).returncode

        assert run() == 0
        saved = {f.name: f.read_bytes() for f in out.iterdir()}
        expected = [p for p in ("é", "😀é", "😀é\rx", ',"x') for _ in range(3)]
        for filename in ("results_en.csv", "results_ar.csv", "results_single.csv"):
            with (out / filename).open(encoding="utf-8", newline="") as stream:
                patterns = [row["Pattern"] for row in csv.DictReader(stream, strict=True)]
            assert patterns == expected * (2 if filename == "results_single.csv" else 1)
        with (out / "results_sweep.csv").open(newline="") as stream:
            rows = list(csv.DictReader(stream))
        assert len(rows) == 36
        for row in rows:
            assert int(row["Matches"]) == (3 if row["PatternCount"] == "1" else 5)
            assert int(row["TextUnits"]) == (14 if row["Representation"] == "byte" else 5)
            assert int(row["RetainedHeapBytes"]) > 0
            assert int(row["TotalMedianNs"]) == int(row["SearchMedianNs"]) + int(row["PreprocessMedianNs"])

        def rejects(*args):
            assert run(*args) != 0
            assert saved == {f.name: f.read_bytes() for f in out.iterdir()}

        rejects("--runs", "1x")
        rejects("--warmup", "-1")
        text = root / "datasets/arabic/wikipedia_ar.txt"
        valid = text.read_bytes()
        for invalid in [b"", b"\xef\xbb\xbf", b"\xc0\xaf", b"\xf0\x9f",
                        b"\xed\xa0\x80", b"\xf4\x90\x80\x80"]:
            text.write_bytes(invalid)
            rejects()
        text.unlink()
        text.mkdir()
        rejects()
        text.rmdir()
        text.write_bytes(valid)
        patterns = root / "datasets/arabic/patterns_ar.txt"
        patterns.write_bytes(b"\xef\xbb\xbf\r\n\n")
        rejects()
        patterns.unlink()
        patterns.mkdir()
        rejects()


if __name__ == "__main__":
    main()
