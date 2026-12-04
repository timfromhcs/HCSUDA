"""Tests for the LoopCD reference math and fail-closed capability gate (V11-1-1)."""

import importlib.util
from pathlib import Path
import unittest


MODULE = Path(__file__).resolve().parents[2] / "scripts" / "hcs_loopcd.py"
SPEC = importlib.util.spec_from_file_location("hcs_loopcd", MODULE)
loopcd = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(loopcd)


class LoopCDMathTests(unittest.TestCase):
    def test_hidden_and_logit_identity_at_zero(self):
        final = [1.0, -2.0, 3.5]
        ref = [0.0, 1.0, 2.0]
        self.assertEqual(loopcd.contrast_hidden(final, ref, 0.0), final)
        self.assertEqual(loopcd.contrast_logits(final, ref, 0.0), final)

    def test_contrast_extrapolates_away_from_reference(self):
        final = [0.1, 2.0, 0.4]
        ref = [0.2, 0.5, 0.3]
        out = loopcd.contrast_logits(final, ref, 0.5)
        self.assertGreater(out[1], final[1])
        self.assertLess(out[0], final[0])
        hidden = loopcd.contrast_hidden([1.0, 2.0], [0.5, 1.0], 0.4)
        self.assertEqual([round(v, 6) for v in hidden], [1.2, 2.4])

    def test_adaptive_omega_uses_top2_margin(self):
        confident = [0.96, 0.02, 0.02]
        uncertain = [0.34, 0.33, 0.33]
        self.assertAlmostEqual(loopcd.adaptive_omega(confident, 0.5), 0.03, places=6)
        self.assertAlmostEqual(loopcd.adaptive_omega(uncertain, 0.5), 0.495, places=5)
        with self.assertRaises(ValueError):
            loopcd.adaptive_omega([0.5, -0.5], 0.5)

    def test_plausibility_mask_and_masked_decode(self):
        p = [0.02, 0.90, 0.08]
        mask = loopcd.plausibility_mask(p, epsilon=0.05)
        self.assertEqual(mask, [False, True, True])
        top = loopcd.plausibility_mask(p, top_k=1)
        self.assertEqual(top, [False, True, False])
        out = loopcd.guided_logits([0.1, 2.0, 0.4], [0.2, 0.5, 0.3], 0.5, top_k=1)
        self.assertFalse(out["kept"][0])
        self.assertEqual(out["token_id"], 1)
        self.assertTrue(all(v >= 0.0 for v in out["probs"]))

    def test_guided_hidden_optional_readout(self):
        out = loopcd.guided_hidden([1.0, 2.0], [0.5, 1.0], 0.4)
        self.assertEqual(out["hidden"], [1.2, 2.4])
        self.assertNotIn("token_id", out)
        full = loopcd.guided_hidden(
            [1.0, 2.0], [0.5, 1.0], 0.4, coda=lambda h: h, lm_head=lambda h: h
        )
        self.assertEqual(full["token_id"], 1)
        with self.assertRaises(ValueError):
            loopcd.guided_hidden([1.0], [0.5], 0.4, coda=lambda h: h)

    def test_mask_excludes_tokens_even_below_serialized_sentinel(self):
        out = loopcd.guided_logits([-1e31, -2e31], [-1e31, -2e31], 0.0, top_k=1)
        self.assertEqual(out["token_id"], 0)
        self.assertEqual(out["probs"], [1.0, 0.0])

    def test_invalid_inputs_fail_closed(self):
        for args in ((-1.0,), (float("nan"),), (float("inf"),)):
            with self.subTest(omega=args[0]), self.assertRaises(ValueError):
                loopcd.contrast_logits([1.0], [0.5], args[0])
        with self.assertRaises(ValueError):
            loopcd.contrast_logits([1.0, 2.0], [0.5], 0.5)
        with self.assertRaises(ValueError):
            loopcd.contrast_hidden([float("nan")], [1.0], 0.5)
        with self.assertRaises(ValueError):
            loopcd.softmax([])


class LoopCDCapabilityTests(unittest.TestCase):
    def test_capable_backend_reports_supported_modes(self):
        out = loopcd.capability_probe(
            {"loop_states": True, "hidden_access": True, "logits_access": True, "loop_ref": 1, "loop_final": 8}
        )
        self.assertTrue(out["supported"])
        self.assertEqual(out["modes"], ["logits", "hidden"])
        self.assertEqual(out["unsupported"], ["none"])

    def test_external_cli_without_loop_states_is_unsupported(self):
        out = loopcd.capability_probe({"loop_states": False, "hidden_access": False, "logits_access": False})
        self.assertFalse(out["supported"])
        self.assertEqual(out["modes"], [])
        self.assertIn("model has no exposed recurrent loop states", out["unsupported"])

    def test_missing_or_malformed_capabilities_fail_closed(self):
        for bad in (
            {},
            {"loop_states": "yes", "hidden_access": False, "logits_access": False},
            {"loop_states": True, "hidden_access": True, "logits_access": True, "loop_ref": 0},
            {"loop_states": True, "hidden_access": True, "logits_access": True, "loop_ref": 4, "loop_final": 4},
        ):
            with self.subTest(bad=bad), self.assertRaises(ValueError):
                loopcd.capability_probe(bad)

    def test_self_test_report_is_green(self):
        report = loopcd.self_test()
        self.assertTrue(report["ok"])
        self.assertTrue(report["extrapolates"])
        self.assertTrue(report["probe"]["supported"])


if __name__ == "__main__":
    unittest.main()
