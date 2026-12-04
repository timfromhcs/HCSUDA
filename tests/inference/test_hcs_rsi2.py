"""Tests for the RSI 2.0 integrity core (V11-2-1)."""

import importlib.util
import json
from pathlib import Path
import unittest


MODULE = Path(__file__).resolve().parents[2] / "scripts" / "hcs_rsi2.py"
SPEC = importlib.util.spec_from_file_location("hcs_rsi2", MODULE)
rsi2 = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(rsi2)


def rows(count: int = 6) -> list[dict]:
    out = []
    for i in range(count):
        out.append({"messages": [
            {"role": "system", "content": "Agent with [privileged] verified fix available"},
            {"role": "user", "content": f"[Family{i % 3}] failure case {i} with ghp_abcdefghijklmnopqrstuvwxyz"},
            {"role": "assistant", "content": f"<thought>fix {i}</thought>"},
        ]})
    return out


class RsiIntegrityTests(unittest.TestCase):
    def test_redaction_covers_tokens_paths_and_emails(self):
        text = "ghp_abcdefghijklmnopqrstuvwxyz C:\\Users\\hcsme\\x user@example.com Bearer abc123XYZ"
        out = rsi2.redact(text)
        self.assertNotIn("ghp_", out)
        self.assertNotIn("hcsme", out)
        self.assertNotIn("user@example.com", out)
        self.assertIn("[REDACTED_TOKEN]", out)
        self.assertIn("[EMAIL]", out)
        self.assertIn("[REDACTED]", out)

    def test_normalize_rejects_malformed_trajectories(self):
        with self.assertRaises(rsi2.RsiError):
            rsi2.normalize([{"messages": [{"role": "user", "content": 5}]}])
        with self.assertRaises(rsi2.RsiError):
            rsi2.normalize([{"messages": []}])

    def test_grouped_split_is_disjoint_and_deterministic(self):
        a = rsi2.grouped_split(rsi2.normalize(rows()))
        b = rsi2.grouped_split(rsi2.normalize(rows()))
        self.assertEqual(a["manifest"]["shared_families"], {"train_val": 0, "train_test": 0, "val_test": 0})
        self.assertEqual(a["manifest"]["source_sha256"], b["manifest"]["source_sha256"])
        self.assertEqual(a["manifest"]["counts"], b["manifest"]["counts"])
        self.assertTrue(all(a[k] for k in ("train", "val", "test")))
        families = [{rsi2.family_key(r) for r in a[k]} for k in ("train", "val", "test")]
        self.assertFalse(families[0] & families[1] or families[0] & families[2] or families[1] & families[2])

    def test_fingerprint_changes_with_content(self):
        self.assertNotEqual(rsi2.fingerprint(rows(2)), rsi2.fingerprint(rows(3)))

    def test_divergence_properties(self):
        p = [0.1, 0.7, 0.2]
        q = [0.3, 0.4, 0.3]
        self.assertAlmostEqual(rsi2.divergence(p, p), 0.0, places=9)
        self.assertGreater(rsi2.divergence(p, q, "fkl"), 0.0)
        self.assertAlmostEqual(rsi2.divergence(p, q, "js"), rsi2.divergence(q, p, "js"), places=9)
        with self.assertRaises(rsi2.RsiError):
            rsi2.divergence([0.5, -0.5], q)

    def test_loopcd_teacher_shifts_toward_terminal_extrapolation(self):
        final, ref = [0.2, 1.8], [1.0, 1.0]
        base = rsi2.loopcd.softmax(final)
        teacher = rsi2.loopcd_teacher(final, ref, 0.5)
        self.assertGreater(teacher[1], base[1])
        self.assertAlmostEqual(sum(teacher), 1.0, places=6)

    def test_teacher_view_fails_closed_without_privileged_context(self):
        good = rsi2.teacher_view(rows(1)[0])
        bad = rsi2.teacher_view({"messages": [{"role": "user", "content": "plain"}]})
        self.assertTrue(good["privileged_available"])
        self.assertFalse(bad["privileged_available"])
        self.assertIn("unsupported", bad)

    def test_collapse_metrics_detect_low_diversity(self):
        broad = rsi2.collapse_metrics([[0.25, 0.25, 0.25, 0.25]] * 3, [[1, 2, 3, 4, 1, 2, 3, 5]])
        narrow = rsi2.collapse_metrics([[0.99, 0.01]] * 3, [[1, 1, 1, 1, 1, 1, 1, 1]])
        self.assertGreater(broad["mean_entropy_nats"], narrow["mean_entropy_nats"])
        self.assertGreater(broad["distinct_4gram_ratio"], narrow["distinct_4gram_ratio"])

    def test_promotion_gate_requires_gain_safety_and_diversity(self):
        healthy = {"mean_entropy_nats": 1.1, "distinct_4gram_ratio": 0.75}
        collapsed = {"mean_entropy_nats": 0.1, "distinct_4gram_ratio": 0.02}
        self.assertTrue(rsi2.promotion_gate(2.0, 1.8, healthy, True)["promote"])
        self.assertFalse(rsi2.promotion_gate(2.0, 1.99, healthy, False)["promote"])
        self.assertFalse(rsi2.promotion_gate(2.0, 1.8, collapsed, True)["promote"])
        with self.assertRaises(rsi2.RsiError):
            rsi2.promotion_gate(float("nan"), 1.0, healthy, True)

    def test_alignment_and_teacher_claim_are_honest(self):
        self.assertEqual(rsi2.shared_suffix_positions([1, 2, 7, 8], [4, 5, 7, 8]), [2, 3])
        with self.assertRaises(rsi2.RsiError):
            rsi2.shared_suffix_positions([1, 2], [3, 4])
        self.assertFalse(rsi2.teacher_relationship(100, 101)["teacher_is_larger"])
        self.assertTrue(rsi2.teacher_relationship(100, 150)["teacher_is_larger"])
        self.assertEqual(rsi2.teacher_relationship(100, 101)["claim"], "same_size_or_smaller_specialized_teacher")

    def test_promotion_gate_rejects_invalid_metrics_and_thresholds(self):
        healthy = {"mean_entropy_nats": 1.1, "distinct_4gram_ratio": 0.75}
        for field in healthy:
            for value in (float("nan"), float("inf"), -0.1, None):
                with self.subTest(field=field, value=value), self.assertRaises(rsi2.RsiError):
                    rsi2.promotion_gate(2.0, 1.8, {**healthy, field: value}, True)
        with self.assertRaises(rsi2.RsiError):
            rsi2.promotion_gate(2.0, 1.8, {**healthy, "distinct_4gram_ratio": 1.1}, True)
        for threshold in ("margin", "entropy_floor", "distinct_floor"):
            with self.subTest(threshold=threshold), self.assertRaises(rsi2.RsiError):
                rsi2.promotion_gate(2.0, 1.8, healthy, True, **{threshold: -0.1})
        with self.assertRaises(rsi2.RsiError):
            rsi2.promotion_gate(2.0, 1.8, healthy, "false")

    def test_self_test_is_green(self):
        report = rsi2.self_test()
        self.assertTrue(report["ok"])
        self.assertTrue(report["gate_ok"] and not report["gate_bad"])
        self.assertEqual(json.loads(json.dumps(report))["split"]["shared_families"]["train_test"], 0)


if __name__ == "__main__":
    unittest.main()
