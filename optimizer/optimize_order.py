#!/usr/bin/env python3
"""Fall-out optimizer for ordering diagnostics by failure-detection value."""

from __future__ import annotations

import argparse
import json
import pathlib
from collections import defaultdict
from dataclasses import dataclass
from typing import Any


@dataclass
class TestStats:
    name: str
    observed_runs: int = 0
    fail_count: int = 0
    skip_count: int = 0
    total_duration_ms: float = 0.0

    @property
    def fail_probability(self) -> float:
        if self.observed_runs == 0:
            return 0.0
        return self.fail_count / self.observed_runs

    @property
    def avg_duration_ms(self) -> float:
        if self.observed_runs == 0:
            return 0.0
        return self.total_duration_ms / self.observed_runs

    @property
    def score(self) -> float:
        # Greedy utility: probability of finding a fail per millisecond spent.
        if self.avg_duration_ms <= 0.0:
            return 0.0
        return self.fail_probability / self.avg_duration_ms


def load_runs(path: pathlib.Path) -> list[dict[str, Any]]:
    runs: list[dict[str, Any]] = []
    with path.open("r", encoding="utf-8") as f:
        for line in f:
            line = line.strip()
            if line:
                runs.append(json.loads(line))
    return runs


def collect_stats(runs: list[dict[str, Any]]) -> list[TestStats]:
    by_test: dict[str, TestStats] = {}

    for run in runs:
        for result in run.get("results", []):
            name = str(result.get("name", "unknown"))
            status = str(result.get("status", "SKIP")).upper()
            duration_ms = float(result.get("duration_ms", 0.0))

            stats = by_test.setdefault(name, TestStats(name=name))
            stats.observed_runs += 1
            stats.total_duration_ms += max(duration_ms, 0.0)
            if status == "FAIL":
                stats.fail_count += 1
            if status == "SKIP":
                stats.skip_count += 1

    return sorted(by_test.values(), key=lambda s: s.name)


def greedy_order(stats: list[TestStats]) -> list[TestStats]:
    return sorted(
        stats,
        key=lambda s: (s.score, s.fail_probability, -s.avg_duration_ms),
        reverse=True,
    )


def alphabetical_order(stats: list[TestStats]) -> list[TestStats]:
    return sorted(stats, key=lambda s: s.name)


def expected_time_to_first_failure(order: list[TestStats]) -> float:
    """Independent-failure approximation of expected detection time (ms)."""
    cumulative_time = 0.0
    survival_probability = 1.0
    expectation = 0.0

    for stats in order:
        cumulative_time += stats.avg_duration_ms
        p_fail = max(0.0, min(stats.fail_probability, 1.0))
        expectation += survival_probability * p_fail * cumulative_time
        survival_probability *= 1.0 - p_fail

    expectation += survival_probability * cumulative_time
    return expectation


def summarize(stats: list[TestStats], order: list[TestStats]) -> dict[str, Any]:
    return {
        "tests": [
            {
                "name": s.name,
                "observed_runs": s.observed_runs,
                "fail_count": s.fail_count,
                "skip_count": s.skip_count,
                "fail_probability": round(s.fail_probability, 6),
                "avg_duration_ms": round(s.avg_duration_ms, 6),
                "score": round(s.score, 9),
            }
            for s in stats
        ],
        "recommended_order": [s.name for s in order],
        "expected_time_to_first_failure_ms": round(
            expected_time_to_first_failure(order), 6
        ),
    }


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description="Optimize diagnostic test ordering")
    parser.add_argument(
        "--input",
        default="data/sample_runs/runs.jsonl",
        help="JSONL file of historical run records",
    )
    parser.add_argument("--json-out", help="Optional path for machine-readable output")
    return parser.parse_args()


def main() -> int:
    args = parse_args()
    input_path = pathlib.Path(args.input)

    if not input_path.exists():
        raise SystemExit(f"Input file not found: {input_path}")

    runs = load_runs(input_path)
    if not runs:
        raise SystemExit("No runs loaded")

    stats = collect_stats(runs)
    recommended = greedy_order(stats)
    baseline = alphabetical_order(stats)

    recommended_etf = expected_time_to_first_failure(recommended)
    baseline_etf = expected_time_to_first_failure(baseline)

    print(f"Loaded runs: {len(runs)}")
    print("Recommended order:")
    for idx, test in enumerate(recommended, start=1):
        print(
            f"{idx}. {test.name} p_fail={test.fail_probability:.3f} "
            f"avg_ms={test.avg_duration_ms:.3f} score={test.score:.6f}"
        )

    print(f"Expected time-to-first-failure (recommended): {recommended_etf:.3f} ms")
    print(f"Expected time-to-first-failure (baseline): {baseline_etf:.3f} ms")

    improvement = 0.0
    if baseline_etf > 0.0:
        improvement = (baseline_etf - recommended_etf) / baseline_etf * 100.0
    print(f"Improvement vs baseline: {improvement:.2f}%")

    if args.json_out:
        payload = {
            "recommended": summarize(stats, recommended),
            "baseline": summarize(stats, baseline),
            "improvement_percent": round(improvement, 6),
        }
        output_path = pathlib.Path(args.json_out)
        output_path.parent.mkdir(parents=True, exist_ok=True)
        with output_path.open("w", encoding="utf-8") as f:
            json.dump(payload, f, indent=2)
        print(f"Wrote optimizer JSON: {output_path}")

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
