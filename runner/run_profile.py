#!/usr/bin/env python3
"""Profile orchestrator for DiagLab CLI."""

from __future__ import annotations

import argparse
import json
import pathlib
import subprocess
import sys


def load_profiles(path: pathlib.Path) -> dict:
    with path.open("r", encoding="utf-8") as f:
        return json.load(f)


def build_command(args: argparse.Namespace, repo_root: pathlib.Path) -> list[str]:
    binary = pathlib.Path(args.binary)
    if not binary.is_absolute():
        binary = (repo_root / binary).resolve()

    command = [str(binary), "run", "--profile", args.profile]
    if args.json:
        command += ["--json", args.json]
    if args.bundle:
        command += ["--bundle", args.bundle]
    if args.only:
        command += ["--only", args.only]

    return command


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description="Run DiagLab profile")
    parser.add_argument("--profile", default="default", help="Profile name")
    parser.add_argument(
        "--binary",
        default="build/diaglabr",
        help="Path to diaglabr binary (absolute or relative to repo root)",
    )
    parser.add_argument("--json", help="Optional JSON report output path")
    parser.add_argument("--bundle", help="Optional repro bundle tar.gz output path")
    parser.add_argument("--only", help="Optional comma-separated test override")
    return parser.parse_args()


def main() -> int:
    args = parse_args()
    repo_root = pathlib.Path(__file__).resolve().parents[1]

    profiles = load_profiles(repo_root / "runner" / "profiles.json")
    if args.profile not in profiles:
        print(f"Unknown profile: {args.profile}", file=sys.stderr)
        print(f"Known profiles: {', '.join(sorted(profiles.keys()))}", file=sys.stderr)
        return 2

    command = build_command(args, repo_root)
    print(f"Running profile '{args.profile}': {profiles[args.profile]['description']}")
    print("$", " ".join(command))

    completed = subprocess.run(command, cwd=repo_root)
    return completed.returncode


if __name__ == "__main__":
    raise SystemExit(main())
