"""Check byte offsets, input diagnostics and output errors through the CLI."""
from pathlib import Path
import subprocess
import sys
import tempfile


def main():
    executable = Path(sys.argv[1]).resolve()
    with tempfile.TemporaryDirectory() as directory:
        text = Path(directory) / "text"
        patterns = Path(directory) / "patterns"
        text.write_bytes("﻿😀مصرمصر".encode())
        patterns.write_bytes("﻿مصر\r\n\r\n".encode())
        command = [executable, text, patterns]
        result = subprocess.run(command, capture_output=True, text=True, check=True)
        assert result.stdout.count('Pattern "مصر" found at positions: [4, 10]') == 3
        assert result.stdout.count("Total matches: 2") == 3
        if Path("/dev/full").exists():
            with open("/dev/full", "wb", buffering=0) as full:
                failure = subprocess.run(command, stdout=full, stderr=subprocess.PIPE)
            assert failure.returncode != 0 and b"standard output" in failure.stderr
        for invalid in [command + ["unknown"], [executable, text, text.parent],
                        [executable, text.with_suffix(".missing"), patterns]]:
            failure = subprocess.run(invalid, capture_output=True)
            assert failure.returncode != 0 and failure.stderr


if __name__ == "__main__":
    main()
