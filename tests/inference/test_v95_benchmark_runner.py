"""Regression checks for scoring failed processes and incomplete compute runs."""

import importlib.util
from pathlib import Path
import unittest
from unittest.mock import patch


RUNNER = Path(__file__).resolve().parents[2] / "scripts" / "run_v95_benchmarks.py"
SPEC = importlib.util.spec_from_file_location("run_v95_benchmarks", RUNNER)
bench = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(bench)


class BenchmarkRunnerTests(unittest.TestCase):
    def test_failed_or_empty_model_reply_has_no_score(self):
        for result in (
            {"rc": 1, "stdout": "SHWTY LAN", "stderr": ""},
            {"rc": 0, "stdout": "[end of text]", "stderr": "SHWTY LAN"},
            {"error": "timeout"},
        ):
            with self.subTest(result=result), patch.object(bench, "run_command", return_value=result) as run:
                report = bench.eval_model(RUNNER, "synthetic", RUNNER)
                self.assertFalse(report["ok"])
                self.assertIsNone(report["keyword_hits"])
                self.assertIsNone(report["items"][0]["passed"])
                self.assertEqual(run.call_count, 1)

    def test_stderr_cannot_satisfy_keyword_checks(self):
        result = {"rc": 0, "stdout": "wrong", "stderr": "SHWTY LAN"}
        with patch.object(bench, "run_command", return_value=result):
            report = bench.eval_model(RUNNER, "synthetic", RUNNER)
        self.assertTrue(report["ok"])
        self.assertEqual(report["keyword_hits"], 0)

    def test_empty_compute_rows_fail_even_on_exit_zero(self):
        result = {"rc": 0, "stdout": "[]", "stderr": ""}
        with patch.object(bench, "run_command", return_value=result):
            report = bench.run_compute(RUNNER)
        self.assertFalse(report["ok"])


if __name__ == "__main__":
    unittest.main()
