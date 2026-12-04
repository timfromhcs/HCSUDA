"""Tests for training-free image candidate recycling (V11-4-1)."""

import importlib.util
import json
from pathlib import Path
import sys
import tempfile
import unittest

from PIL import Image, ImageFilter


MODULE = Path(__file__).resolve().parents[2] / "scripts" / "hcs_image_recycle.py"
SPEC = importlib.util.spec_from_file_location("hcs_image_recycle", MODULE)
recycle = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(recycle)


def patterned(path: Path, offset: int) -> None:
    data = bytes(((x * 3 + y * 5 + offset) % 256) for y in range(128) for x in range(128))
    Image.frombytes("L", (128, 128), data).convert("RGB").save(path)


class ImageRecycleTests(unittest.TestCase):
    def test_dhash_detects_identical_and_different(self):
        with tempfile.TemporaryDirectory() as td:
            a, b = Path(td) / "a.png", Path(td) / "b.png"
            patterned(a, 0)
            patterned(b, 70)
            self.assertEqual(recycle.dhash(a), recycle.dhash(a))
            self.assertGreater(recycle.hamming(recycle.dhash(a), recycle.dhash(b)), 4)

    def test_selects_sharp_rejects_blank_blur_and_duplicates(self):
        with tempfile.TemporaryDirectory() as td:
            d = Path(td)
            sharp, sharp2 = d / "sharp.png", d / "sharp2.png"
            blank, blur, dup = d / "blank.png", d / "blur.png", d / "dup.png"
            patterned(sharp, 0)
            patterned(sharp2, 70)
            Image.new("RGB", (128, 128), (254, 254, 254)).save(blank)
            Image.new("RGB", (128, 128), (18, 22, 28)).filter(ImageFilter.GaussianBlur(12)).save(blur)
            dup.write_bytes(sharp.read_bytes())

            report = recycle.select_recycled([sharp, sharp2, blank, blur, dup], min_score=0.2, min_diversity=4)
            names = {r["file"] for r in report["selected"]}
            self.assertIn("sharp.png", names)
            self.assertIn("sharp2.png", names)
            reasons = {r["file"]: r["reason"] for r in report["rejected"]}
            self.assertEqual(reasons.get("dup.png"), "near_duplicate")
            self.assertIn("blank.png", reasons)
            self.assertIn("blur.png", reasons)
            self.assertFalse(report["collapse_detected"])

    def test_collapse_detected_when_only_one_family_survives(self):
        with tempfile.TemporaryDirectory() as td:
            sharp = Path(td) / "sharp.png"
            patterned(sharp, 0)
            report = recycle.select_recycled([sharp], min_score=0.2, min_diversity=4)
            self.assertTrue(report["collapse_detected"])
            self.assertEqual(report["chosen_path"], str(sharp))

    def test_fail_closed_on_empty_and_invalid_inputs(self):
        with self.assertRaises(ValueError):
            recycle.select_recycled([])
        with self.assertRaises(ValueError):
            recycle.select_recycled([Path("missing.png")])
        with tempfile.TemporaryDirectory() as td:
            sharp = Path(td) / "sharp.png"
            patterned(sharp, 0)
            with self.assertRaises(ValueError):
                recycle.select_recycled([sharp], min_score=2.0)
            with self.assertRaises(ValueError):
                recycle.select_recycled([sharp], min_diversity=-1)

    def test_cli_writes_report(self):
        with tempfile.TemporaryDirectory() as td:
            d = Path(td)
            sharp = d / "sharp.png"
            patterned(sharp, 0)
            report_path = d / "report.json"
            spec = importlib.util.spec_from_file_location("cli_mod", MODULE)
            mod = importlib.util.module_from_spec(spec)
            spec.loader.exec_module(mod)
            argv = ["--candidates", str(sharp), "--report", str(report_path), "--min-score", "0.2"]
            old = sys.argv
            sys.argv = ["hcs_image_recycle.py"] + argv
            try:
                self.assertEqual(mod.main(), 0)
            finally:
                sys.argv = old
            data = json.loads(report_path.read_text(encoding="utf-8"))
            self.assertTrue(data["ok"])
            self.assertEqual(data["candidates"], 1)


if __name__ == "__main__":
    unittest.main()
