"""Tests for the unified inference adapter contract (V11-1-2)."""

import importlib.util
import os
from pathlib import Path
import unittest
from unittest.mock import patch


MODULE = Path(__file__).resolve().parents[2] / "scripts" / "hcs_inference_adapters.py"
SPEC = importlib.util.spec_from_file_location("hcs_inference_adapters", MODULE)
adapters = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(adapters)


class AdapterRegistryTests(unittest.TestCase):
    def test_contract_covers_every_local_backend(self):
        cat = adapters.catalog()
        self.assertEqual(cat["schema_version"], 1)
        self.assertEqual(cat["count"], len(adapters.ADAPTERS))
        self.assertGreaterEqual(cat["count"], 7)
        names = {a["name"] for a in cat["adapters"]}
        self.assertTrue({"llama", "llama-mtmd", "sd", "whisper", "onnx-upscale", "tts"} <= names)
        for row in cat["adapters"]:
            self.assertEqual(set(row["capabilities"]), set(adapters.CAPABILITY_FIELDS))
            self.assertTrue(row["unsupported"])

    def test_env_override_resolves_and_fails_closed_when_missing(self):
        adapter = adapters.BY_NAME["llama"]
        fake = Path(__file__).resolve()
        with patch.dict(os.environ, {"HCS_LLAMA_CLI": str(fake)}):
            self.assertTrue(adapter.resolve()["available"])
            self.assertEqual(adapter.describe()["resolved"]["path"], str(fake))
        with patch.dict(os.environ, {"HCS_LLAMA_CLI": str(fake.parent / "does-not-exist.exe")}):
            self.assertFalse(adapter.resolve()["available"])
            self.assertIn("backend not found", " ".join(adapter.describe()["unsupported"]))

    def test_loopcd_is_rejected_for_external_cli_backends(self):
        for name in ("llama", "llama-mtmd", "sd", "whisper", "onnx-upscale", "tts"):
            row = adapters.BY_NAME[name].describe()
            self.assertFalse(row["loopcd"]["capability_supported"])
            self.assertFalse(row["loopcd"]["supported"])
            self.assertTrue(any("loop states" in u for u in row["unsupported"]))

    def test_loop_capable_adapter_is_eligible_by_capability(self):
        row = adapters.BY_NAME["loopcd-looped"].describe()
        self.assertTrue(row["loopcd"]["capability_supported"])
        self.assertEqual(row["loopcd"]["modes"], [] if not row["loopcd"]["supported"] else ["logits", "hidden"])
        self.assertTrue(row["capabilities"]["hidden_access"])

    def test_unknown_adapter_fails_closed(self):
        with self.assertRaises(adapters.AdapterError):
            adapters.resolve_adapter("nvidia-cubin-emulator")

    def test_existing_candidate_does_not_establish_loopcd_support(self):
        adapter = adapters.BY_NAME["loopcd-looped"]
        candidate = Path(__file__).resolve()
        for path in (candidate, candidate.parent):
            with self.subTest(path=path), patch.dict(os.environ, {"HCS_LOOPED_CLI": str(path)}):
                row = adapter.describe()
                self.assertEqual(row["resolved"]["available"], path.is_file())
                self.assertFalse(row["loopcd"]["supported"])
                self.assertEqual(row["loopcd"]["modes"], [])
                self.assertNotIn("loopcd-looped", adapters.catalog()["loopcd_eligible"])

    def test_self_test_is_green(self):
        report = adapters.self_test()
        self.assertTrue(report["ok"])
        self.assertFalse(report["llama_loopcd_supported"])
        self.assertTrue(report["llama_unsupported_has_reason"])
        self.assertTrue(report["looped_capability_supported"])


if __name__ == "__main__":
    unittest.main()
