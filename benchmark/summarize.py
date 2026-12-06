#!/usr/bin/env python3
"""Average perf stat CSV files and print C++/C ratios."""

from __future__ import annotations

import csv
import sys
from pathlib import Path

EVENTS = (
    "task-clock:u",
    "cycles:u",
    "instructions:u",
    "branches:u",
    "branch-misses:u",
    "cache-references:u",
    "cache-misses:u",
)
PAIRS = (
    ("core", "microui_core_c", "microui_core_cpp"),
    ("demo", "microui_demo_c", "microui_demo_cpp"),
)


def read_event_values(path: Path) -> dict[str, float]:
    values: dict[str, float] = {}
    with path.open(newline="", encoding="utf-8") as stream:
        for row in csv.reader(stream):
            if len(row) < 3:
                continue
            event = row[2]
            if event in EVENTS:
                try:
                    values[event] = float(row[0])
                except ValueError:
                    pass
    return values


def average(results_dir: Path, prefix: str) -> dict[str, float]:
    samples = sorted(results_dir.glob(f"{prefix}_*.csv"))
    if not samples:
        return {}
    totals: dict[str, float] = {event: 0.0 for event in EVENTS}
    counts: dict[str, int] = {event: 0 for event in EVENTS}
    for path in samples:
        for event, value in read_event_values(path).items():
            totals[event] += value
            counts[event] += 1
    return {
        event: totals[event] / counts[event]
        for event in EVENTS
        if counts[event] > 0
    }


def main() -> int:
    if len(sys.argv) != 2:
        raise SystemExit("usage: summarize.py RESULTS_DIR")
    results_dir = Path(sys.argv[1])

    for label, c_name, cpp_name in PAIRS:
        c_values = average(results_dir, c_name)
        cpp_values = average(results_dir, cpp_name)
        if not c_values or not cpp_values:
            continue

        print(f"\n[{label}]")
        print(f"{'event':<20} {'microui':>18} {'microui++':>18} {'ratio':>10}")
        for event in EVENTS:
            if event not in c_values or event not in cpp_values:
                continue
            c = c_values[event]
            cpp = cpp_values[event]
            ratio = cpp / c if c != 0 else float("inf")
            print(f"{event:<20} {c:>18.2f} {cpp:>18.2f} {ratio:>10.3f}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
