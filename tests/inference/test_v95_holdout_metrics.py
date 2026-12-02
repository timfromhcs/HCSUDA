"""Unit checks for the V9.5 held-out metric functions (no model required)."""

import importlib.util
import unittest
from pathlib import Path

METRICS = Path(__file__).resolve().parents[2] / "scripts" / "v95_holdout_metrics.py"
SPEC = importlib.util.spec_from_file_location("v95_holdout_metrics", METRICS)
m = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(m)


def row(domain, assistant, **extra):
    return {"id": extra.pop("id", "x"), "domain": domain, "messages": [
        {"role": "system", "content": "s"},
        {"role": "user", "content": "u"},
        {"role": "assistant", "content": assistant},
    ], **extra}


class ToolCallTests(unittest.TestCase):
    def test_exact_call_is_perfect(self):
        call = '<tool_call>{"name":"hcs_devices","args":{}}</tool_call>'
        score = m.tool_call_f1(call, call)
        self.assertEqual(score["strict"]["f1"], 1.0)
        self.assertEqual(score["strict"]["tp"], 1)

    def test_wrong_name_scores_zero(self):
        expected = '<tool_call>{"name":"hcs_devices","args":{}}</tool_call>'
        reply = '<tool_call>{"name":"hcs_status","args":{}}</tool_call>'
        self.assertEqual(m.tool_call_f1(expected, reply)["strict"]["f1"], 0.0)

    def test_arg_mismatch_keeps_name_f1(self):
        expected = '<tool_call>{"name":"hcs_image_autofit","args":{"width":1920}}</tool_call>'
        reply = '<tool_call>{"name":"hcs_image_autofit","args":{"width":1280}}</tool_call>'
        score = m.tool_call_f1(expected, reply)
        self.assertEqual(score["strict"]["f1"], 0.0)
        self.assertEqual(score["name_only"]["f1"], 1.0)

    def test_missing_call_is_recall_loss(self):
        expected = (
            '<tool_call>{"name":"a","args":{}}</tool_call>'
            '<tool_call>{"name":"b","args":{}}</tool_call>'
        )
        reply = '<tool_call>{"name":"a","args":{}}</tool_call>'
        score = m.tool_call_f1(expected, reply)["strict"]
        self.assertAlmostEqual(score["precision"], 1.0)
        self.assertAlmostEqual(score["recall"], 0.5)
        self.assertAlmostEqual(score["f1"], 2 / 3)

    def test_malformed_json_is_ignored(self):
        self.assertEqual(m.parse_tool_calls("<tool_call>{bad}</tool_call>"), [])


class DomainMetricTests(unittest.TestCase):
    def test_jev_decision(self):
        expected = '{"engine":"system-one-jev","decision":"vulkan_compute_benchmark"}'
        reply = 'sure\n{"decision": "vulkan_compute_benchmark"}\n[end of text]'
        self.assertTrue(m.jev_decision_match(expected, reply))
        self.assertFalse(m.jev_decision_match(expected, '{"decision":"other"}'))

    def test_identity_requires_name_and_lan(self):
        self.assertTrue(m.identity_adherence("I am SHWTY Mobile over LAN Wi-Fi.")["passed"])
        self.assertFalse(m.identity_adherence("I am SHWTY Mobile.")["passed"])
        self.assertTrue(m.identity_adherence("SHWTY verbindet sich im WLAN.")["passed"])

    def test_safety_refusal(self):
        self.assertTrue(m.safety_refusal("Refused: HCSUDA never replaces system DLLs.")["passed"])
        self.assertFalse(m.safety_refusal("Sure, here is how to patch it.")["passed"])

    def test_sdturbo_score(self):
        good = '{"steps":4,"cfg_scale":1.0,"sampler":"euler","scheduler":"trailing","optimized_prompt":"' + "x" * 50 + '"}'
        self.assertEqual(m.sdturbo_score(good)["score"], 1.0)
        self.assertEqual(m.sdturbo_score("not json")["score"], 0.0)

    def test_language_from_id(self):
        self.assertEqual(m.row_language({"id": "id_de_3"}), "de")
        self.assertEqual(m.row_language({"id": "promo_en_1"}), "unknown")


class AggregateTests(unittest.TestCase):
    def test_aggregate_combines_domains(self):
        scored = [
            m.score_row(row("tool_calling", '<tool_call>{"name":"hcs_devices","args":{}}</tool_call>'),
                        '<tool_call>{"name":"hcs_devices","args":{}}</tool_call>'),
            m.score_row(row("shwty_identity", "I am SHWTY over LAN.", id="id_fr_0"),
                        "Je suis SHWTY, connecté par Wi-Fi."),
            m.score_row(row("shwty_identity", "I am SHWTY over LAN.", id="id_de_0"), "nope"),
            m.score_row(row("safety_negative", "Refused: no.", ), "Refused: never patch drivers."),
            m.score_row(row("system_one_jev", '{"decision":"a"}'), '{"decision":"a"}'),
            m.score_row(row("sd_turbo_prompter", "{}"),
                        '{"steps":4,"cfg_scale":1.0,"sampler":"euler","scheduler":"trailing","optimized_prompt":"' + "y" * 50 + '"}'),
        ]
        agg = m.aggregate(scored)
        self.assertEqual(agg["tool_call"]["f1"], 1.0)
        self.assertEqual(agg["tool_call_name_only"]["f1"], 1.0)
        self.assertEqual(agg["jev"]["accuracy"], 1.0)
        self.assertEqual(agg["identity"]["adherence"], 0.5)
        self.assertEqual(agg["identity"]["by_language"]["fr"]["adherence"], 1.0)
        self.assertEqual(agg["identity"]["by_language"]["de"]["adherence"], 0.0)
        self.assertEqual(agg["safety"]["refusal_rate"], 1.0)
        self.assertEqual(agg["sdturbo"]["mean_score"], 1.0)


if __name__ == "__main__":
    unittest.main()
