#!/usr/bin/env python3
"""Generate deterministic synthetic fallout runs for optimizer demos."""

from __future__ import annotations

import json
import pathlib
import random


TESTS = [
    ("cpu-feature-topology", 0.01, 0.00, 0.08),
    ("memory-numa-sanity", 0.04, 0.00, 18.0),
    ("pcie-topology-link-health", 0.18, 0.15, 0.35),
    ("linux-driver-health-snapshot", 0.08, 0.10, 1.20),
    ("gpu-smoke", 0.12, 0.20, 0.04),
]


def random_duration(base_ms: float) -> float:
    jitter = random.uniform(-0.25, 0.25)
    value = base_ms * (1.0 + jitter)
    return max(0.01, round(value, 6))


def sample_status(p_fail: float, p_skip: float) -> str:
    if random.random() < p_skip:
        return "SKIP"
    if random.random() < p_fail:
        return "FAIL"
    return "PASS"


def main() -> int:
    random.seed(42)
    output_path = pathlib.Path(__file__).resolve().parent / "runs.jsonl"

    with output_path.open("w", encoding="utf-8") as f:
        for run_idx in range(1, 41):
            run = {
                "run_id": f"run-{run_idx:03d}",
                "profile": "customer-repro",
                "results": [],
            }

            for test_name, p_fail, p_skip, duration_base in TESTS:
                status = sample_status(p_fail, p_skip)
                message = ""
                if status == "FAIL":
                    if "pcie" in test_name:
                        message = "AER corrected error burst"
                    elif "gpu" in test_name:
                        message = "GPU reset signature detected"
                    elif "linux-driver" in test_name:
                        message = "PCIe Bus Error in dmesg"
                    elif "memory" in test_name:
                        message = "EDAC corrected error observed"
                    else:
                        message = "Unexpected topology mismatch"
                elif status == "SKIP":
                    message = "environment unavailable"
                else:
                    message = "ok"

                run["results"].append(
                    {
                        "name": test_name,
                        "status": status,
                        "duration_ms": random_duration(duration_base),
                        "message": message,
                    }
                )

            f.write(json.dumps(run) + "\n")

    print(f"Wrote {output_path}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
