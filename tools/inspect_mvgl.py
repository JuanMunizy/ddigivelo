#!/usr/bin/env python3
"""Wrapper around MVGLToolsCLI for DSCS asset extraction."""

from __future__ import annotations

import argparse
import subprocess
import sys
from pathlib import Path


def run(cli: Path, args: list[str]) -> int:
    command = [str(cli), *args]
    result = subprocess.run(command, cwd=cli.parent, check=False)
    return result.returncode


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cli", required=True, type=Path, help="path to MVGLToolsCLI.exe")
    parser.add_argument("--archive", required=True, type=Path, help="path to a .steam.mvgl archive")
    parser.add_argument("--out", required=True, type=Path, help="output directory")
    parser.add_argument("--mbe", action="store_true", help="also unpack MBE files from the extracted tree")
    options = parser.parse_args()

    if not options.cli.is_file():
        print(f"CLI not found: {options.cli}", file=sys.stderr)
        return 2
    if not options.archive.is_file():
        print(f"archive not found: {options.archive}", file=sys.stderr)
        return 2

    options.out.mkdir(parents=True, exist_ok=True)
    code = run(options.cli, [
        "--game=dscs",
        "--mode=unpack-mvgl",
        str(options.archive),
        str(options.out),
    ])
    if code != 0:
        return code

    print(f"extracted: {options.out}")
    if options.mbe:
        code = run(options.cli, [
            "--game=dscs",
            "--mode=unpack-mbe-dir",
            str(options.out),
            str(options.out / "csv"),
        ])
        if code != 0:
            return code
        print(f"mbe csv: {options.out / 'csv'}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
