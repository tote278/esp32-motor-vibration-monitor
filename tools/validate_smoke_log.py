#!/usr/bin/env python3
"""Xác nhận marker SMOKE,Pn,PASS trong log Serial P1-P7 đã lưu."""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Validate a saved P1-P7 serial smoke log."
    )
    parser.add_argument("phase", choices=[f"P{i}" for i in range(1, 8)])
    parser.add_argument("log", type=Path)
    return parser.parse_args()


def main() -> int:
    args = parse_args()
    text = args.log.read_text(encoding="utf-8", errors="replace")
    markers = [
        line.strip()
        for line in text.splitlines()
        if line.strip().startswith(f"SMOKE,{args.phase},")
    ]
    if not markers:
        print(f"FAIL: no SMOKE marker found for {args.phase}", file=sys.stderr)
        return 2

    final_marker = markers[-1]
    if not final_marker.startswith(f"SMOKE,{args.phase},PASS"):
        print(f"FAIL: {final_marker}", file=sys.stderr)
        return 1

    if args.phase == "P1":
        heap_match = re.search(r"(?:^|,)heap=(\d+)", final_marker)
        if not heap_match or int(heap_match.group(1)) <= 200_000:
            print(
                f"FAIL: P1 heap criterion not met: {final_marker}",
                file=sys.stderr,
            )
            return 1

    print(f"PASS: {final_marker}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
