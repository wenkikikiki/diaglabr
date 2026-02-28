# Triage Rules

Rules live in `triage/rules.yaml`.

- File format is YAML-compatible JSON to keep dependencies minimal.
- Each rule defines:
  - `id`: stable identifier
  - `bucket`: subsystem category
  - `priority`: higher wins when multiple buckets match
  - `any`: case-insensitive substrings matched against test name/status/message/metadata

Example:

```json
{
  "id": "pcie_link_stability",
  "bucket": "PCIe Link Stability",
  "priority": 95,
  "any": ["aer", "pcie bus error", "link down"]
}
```

Validate rules by running unit tests:

```bash
python3 -m unittest discover -s triage/tests -v
```
