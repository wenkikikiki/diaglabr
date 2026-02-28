import unittest

from triage.triage import Rule, triage_report


class TriageRuleTests(unittest.TestCase):
    def test_pcie_bucket_selected(self) -> None:
        report = {
            "profile": "customer-repro",
            "results": [
                {
                    "name": "pcie-topology-link-health",
                    "status": "FAIL",
                    "message": "AER corrected error storm detected",
                    "metadata": {},
                }
            ],
        }
        rules = [
            Rule(
                rule_id="pcie",
                bucket="PCIe Link Stability",
                priority=100,
                patterns=["aer", "pcie error"],
            )
        ]

        triage = triage_report(report, rules)
        self.assertEqual("PCIe Link Stability", triage["primary_bucket"])
        self.assertEqual(1, len(triage["matches"]))

    def test_gpu_bucket_beats_environment_when_priority_higher(self) -> None:
        report = {
            "profile": "default",
            "results": [
                {
                    "name": "gpu-smoke",
                    "status": "FAIL",
                    "message": "GPU reset and amdgpu timeout",
                    "metadata": {"runtime": "rocminfo"},
                },
                {
                    "name": "pcie-topology-link-health",
                    "status": "SKIP",
                    "message": "lspci not installed",
                    "metadata": {},
                },
            ],
        }
        rules = [
            Rule(
                rule_id="env",
                bucket="Environment/Infra Gap",
                priority=10,
                patterns=["not installed", "unavailable"],
            ),
            Rule(
                rule_id="gpu",
                bucket="GPU/Driver Reset",
                priority=50,
                patterns=["gpu reset", "amdgpu"],
            ),
        ]

        triage = triage_report(report, rules)
        self.assertEqual("GPU/Driver Reset", triage["primary_bucket"])
        self.assertEqual(2, len(triage["matches"]))

    def test_no_matches_returns_default_bucket(self) -> None:
        report = {
            "profile": "quick",
            "results": [
                {
                    "name": "cpu-feature-topology",
                    "status": "PASS",
                    "message": "CPU topology collected",
                    "metadata": {},
                }
            ],
        }
        rules = [
            Rule(
                rule_id="mce",
                bucket="Memory/CPU Reliability",
                priority=90,
                patterns=["machine check"],
            )
        ]

        triage = triage_report(report, rules)
        self.assertEqual("No confident bucket", triage["primary_bucket"])
        self.assertEqual([], triage["matches"])


if __name__ == "__main__":
    unittest.main()
