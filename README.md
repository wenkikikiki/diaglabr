# DiagLab

A Linux-first diagnostics framework that mirrors bring-up/qualification workflows: run hardware-facing tests, emit structured JSON, auto-triage likely failure buckets, and optimize test sequencing from historical fallout logs.

## 1. Problem It Solves

Diagnostics often stop at "pass/fail", which slows debug loops in lab, production, and customer escalations. DiagLab turns diagnostics into repeatable workflows:

- Run a reusable test suite (`cpu`, `memory`, `pcie`, `driver logs`, optional `gpu smoke`)
- Produce machine-readable JSON reports
- Generate a customer-repro bundle for handoff/debug
- Auto-triage failures into likely subsystems
- Recommend a faster test order based on historical failure economics

## 2. One-Command Demo

```bash
./run_demo.sh
```

This builds the C++ CLI, runs the `customer-repro` profile, creates a repro bundle, triages the report, and computes an optimized order from synthetic fallout logs.

## 3. Example Output

```text
[PASS] cpu-feature-topology (...) - CPU topology and flags collected
[PASS] memory-numa-sanity (...) - Memory and NUMA snapshot collected
[SKIP] pcie-topology-link-health (...) - lspci not installed
Profile: customer-repro
PASS=2 FAIL=0 SKIP=3

Primary bucket: Environment/Infra Gap
- Environment/Infra Gap (priority=40): tests=[...] patterns=[...]

Recommended order:
1. gpu-smoke p_fail=0.150 avg_ms=0.039 score=3.807812
2. pcie-topology-link-health p_fail=0.250 avg_ms=0.348 score=0.718331
...
Improvement vs baseline: 24.44%
```

## 4. Add a New Test

1. Add a plugin under `tests/plugins/` implementing `diagcore::Test`.
2. Register it with `REGISTER_DIAG_TEST(YourClassName);`.
3. Add the new `.cpp` file to the `diaglabr` executable in `CMakeLists.txt`.
4. Add the test name to a profile in `cli/main.cpp` if needed.
5. Rebuild and verify:

```bash
cmake -S . -B build
cmake --build build -j
./build/diaglabr list
./build/diaglabr run --profile default
```

## 5. What This Project Demonstrates

- Cross-layer Linux diagnostics engineering (system inventory + kernel-log signals)
- System-level C++ framework design (test interface, registry, runner, JSON output)
- Customer issue readiness (repro bundle artifacts)
- Transparent triage logic (rules + tests)
- Data-driven test-time optimization (`p_fail / time_cost`)

## Quick Start

```bash
cmake -S . -B build
cmake --build build -j
./build/diaglabr run --profile default --json out/default_report.json
python3 triage/triage.py --input out/default_report.json --json-out out/default_triage.json
python3 data/sample_runs/generate_sample_runs.py
python3 optimizer/optimize_order.py --input data/sample_runs/runs.jsonl --json-out out/optimizer.json
```

## Repository Layout

```text
.
├── cli/
├── data/sample_runs/
├── diagcore/
├── docs/
├── optimizer/
├── runner/
├── tests/plugins/
└── triage/
```
