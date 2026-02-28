# Architecture

DiagLab is split into four layers:

1. `diagcore/` (C++)
- `Test` interface for diagnostics plugins
- Static registry and runner
- JSON report serialization
- Shell/file helpers used by plugins and bundle capture

2. `tests/plugins/` (C++)
- Hardware-facing diagnostics modules
- Read-only host checks intended to be safe on developer and CI machines

3. `runner/` (Python)
- Profile-aware command wrapper around `diaglabr`
- Supports explicit JSON report and repro bundle outputs

4. `triage/` + `optimizer/` (Python)
- Rule-based symptom-to-bucket mapping
- Historical run analytics to optimize test order

Data flow:

`diaglabr run` -> JSON report -> `triage.py` + `optimize_order.py` -> actionable triage + run-order recommendation.
