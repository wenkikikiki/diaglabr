#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
OUT_DIR="${ROOT_DIR}/out/demo"

mkdir -p "${OUT_DIR}"

cmake -S "${ROOT_DIR}" -B "${ROOT_DIR}/build"
cmake --build "${ROOT_DIR}/build" -j

# Test failures are expected output, not script errors — don't let set -e abort.
"${ROOT_DIR}/build/diaglabr" run \
  --profile customer-repro \
  --json "${OUT_DIR}/report.json" \
  --bundle "${OUT_DIR}/repro_bundle.tar.gz" \
  || true

python3 "${ROOT_DIR}/triage/triage.py" \
  --input "${OUT_DIR}/report.json" \
  --json-out "${OUT_DIR}/triage.json"

python3 "${ROOT_DIR}/data/sample_runs/generate_sample_runs.py"
python3 "${ROOT_DIR}/optimizer/optimize_order.py" \
  --input "${ROOT_DIR}/data/sample_runs/runs.jsonl" \
  --json-out "${OUT_DIR}/optimizer.json"

echo "Demo artifacts written to ${OUT_DIR}"
