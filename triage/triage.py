#!/usr/bin/env python3
"""Transparent rule-based triage for DiagLab reports."""

from __future__ import annotations

import argparse
import datetime as dt
import json
import pathlib
import sys
from dataclasses import dataclass
from typing import Any


@dataclass
class Rule:
    rule_id: str
    bucket: str
    priority: int
    patterns: list[str]


def load_rules(path: pathlib.Path) -> list[Rule]:
    with path.open("r", encoding="utf-8") as f:
        payload = json.load(f)

    raw_rules = payload.get("rules", [])
    rules: list[Rule] = []
    for raw in raw_rules:
        rule_id = raw.get("id", "")
        bucket = raw.get("bucket", "")
        priority = int(raw.get("priority", 0))
        patterns = [str(p).lower() for p in raw.get("any", [])]
        if not rule_id or not bucket or not patterns:
            continue
        rules.append(Rule(rule_id=rule_id, bucket=bucket, priority=priority, patterns=patterns))
    rules.sort(key=lambda r: r.priority, reverse=True)
    return rules


def load_report(path: pathlib.Path) -> dict[str, Any]:
    with path.open("r", encoding="utf-8") as f:
        return json.load(f)


def result_text(result: dict[str, Any]) -> str:
    fields: list[str] = []
    fields.append(str(result.get("name", "")))
    fields.append(str(result.get("status", "")))
    fields.append(str(result.get("message", "")))

    metadata = result.get("metadata", {})
    if isinstance(metadata, dict):
        for key, value in metadata.items():
            fields.append(f"{key}={value}")

    return " ".join(fields).lower()


def triage_report(report: dict[str, Any], rules: list[Rule]) -> dict[str, Any]:
    matches: list[dict[str, Any]] = []

    for rule in rules:
        matched_tests: list[str] = []
        matched_patterns: set[str] = set()

        for result in report.get("results", []):
            text = result_text(result)
            for pattern in rule.patterns:
                if pattern in text:
                    matched_tests.append(str(result.get("name", "unknown")))
                    matched_patterns.add(pattern)

        if matched_tests:
            matches.append(
                {
                    "rule_id": rule.rule_id,
                    "bucket": rule.bucket,
                    "priority": rule.priority,
                    "matched_tests": sorted(set(matched_tests)),
                    "matched_patterns": sorted(matched_patterns),
                }
            )

    matches.sort(key=lambda item: int(item["priority"]), reverse=True)

    primary_bucket = "No confident bucket"
    if matches:
        primary_bucket = str(matches[0]["bucket"])

    return {
        "generated_at_utc": dt.datetime.now(dt.UTC).strftime("%Y-%m-%dT%H:%M:%SZ"),
        "profile": report.get("profile", "unknown"),
        "test_count": len(report.get("results", [])),
        "primary_bucket": primary_bucket,
        "matches": matches,
    }


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description="Auto-triage DiagLab report")
    parser.add_argument("--input", required=True, help="Path to DiagLab JSON report")
    parser.add_argument(
        "--rules",
        default="triage/rules.yaml",
        help="Path to triage rule file (YAML-compatible JSON)",
    )
    parser.add_argument("--json-out", help="Write machine-readable triage JSON")
    return parser.parse_args()


def main() -> int:
    args = parse_args()

    report_path = pathlib.Path(args.input)
    rules_path = pathlib.Path(args.rules)

    if not report_path.exists():
        print(f"Input report not found: {report_path}", file=sys.stderr)
        return 2
    if not rules_path.exists():
        print(f"Rule file not found: {rules_path}", file=sys.stderr)
        return 2

    report = load_report(report_path)
    rules = load_rules(rules_path)
    triage = triage_report(report, rules)

    print(f"Profile: {triage['profile']}")
    print(f"Primary bucket: {triage['primary_bucket']}")
    if triage["matches"]:
        for match in triage["matches"]:
            tests = ", ".join(match["matched_tests"])
            patterns = ", ".join(match["matched_patterns"])
            print(
                f"- {match['bucket']} (priority={match['priority']}): tests=[{tests}] patterns=[{patterns}]"
            )
    else:
        print("- No rule matches")

    if args.json_out:
        output_path = pathlib.Path(args.json_out)
        output_path.parent.mkdir(parents=True, exist_ok=True)
        with output_path.open("w", encoding="utf-8") as f:
            json.dump(triage, f, indent=2)
        print(f"Wrote triage JSON: {output_path}")

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
