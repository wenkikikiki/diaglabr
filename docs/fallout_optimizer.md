# Fallout Optimizer

`optimizer/optimize_order.py` ingests historical JSONL run records and recommends test ordering to reduce expected time-to-first-failure.

Scoring heuristic:

- For each test, compute:
  - `p_fail = fail_count / observed_runs`
  - `avg_duration_ms`
  - `score = p_fail / avg_duration_ms`
- Sort by descending `score`.

It also reports:

- recommended order
- baseline order (alphabetical)
- expected time-to-first-failure for both
- improvement percentage

Run with sample data:

```bash
python3 data/sample_runs/generate_sample_runs.py
python3 optimizer/optimize_order.py --input data/sample_runs/runs.jsonl
```
