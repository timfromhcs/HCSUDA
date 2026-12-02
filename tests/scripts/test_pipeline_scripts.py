"""Unit tests for scripts/hcs_vlm_sorter.py and scripts/hcs_sdturbo_distill.py."""

from __future__ import annotations

import json
import os
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[2]
SCRIPTS_DIR = ROOT / "scripts"
sys.path.insert(0, str(SCRIPTS_DIR))

import hcs_sdturbo_distill as distill  # noqa: E402
import hcs_vlm_sorter as sorter  # noqa: E402


def _make_crisp_and_blank(folder: Path) -> tuple[Path, Path]:
    crisp = folder / "crisp.png"
    im = Image.new("RGB", (128, 128), (30, 40, 55))
    draw = ImageDraw.Draw(im)
    for y in range(0, 128, 8):
        for x in range(0, 128, 8):
            if ((x // 8) + (y // 8)) % 2 == 0:
                draw.rectangle([x, y, x + 7, y + 7], fill=(220, 235, 250))
    im.save(crisp)

    blank = folder / "blank.png"
    Image.new("RGB", (128, 128), (254, 254, 254)).save(blank)
    return crisp, blank


class TestPipelineScripts(unittest.TestCase):
    def test_mtmd_cli_resolver_env_default_which_and_missing(self):
        with tempfile.TemporaryDirectory() as tmp:
            tmp_path = Path(tmp)
            fake_exe = tmp_path / "llama-mtmd-cli.exe"
            fake_exe.write_bytes(b"MZ")

            with mock.patch.dict(os.environ, {"HCS_MTMD_CLI": str(fake_exe)}, clear=False):
                resolved, found = sorter.resolve_mtmd_cli()
                self.assertEqual(resolved, fake_exe)
                self.assertTrue(found)

            missing_exe = tmp_path / "missing-mtmd.exe"
            with mock.patch.dict(os.environ, {"HCS_MTMD_CLI": str(missing_exe)}, clear=False):
                resolved, found = sorter.resolve_mtmd_cli()
                self.assertEqual(resolved, missing_exe)
                self.assertFalse(found)

            # Empty env override -> falls back to repo default or PATH, never crashes.
            with mock.patch.dict(os.environ, {"HCS_MTMD_CLI": ""}, clear=False):
                resolved, found = sorter.resolve_mtmd_cli()
                self.assertIsInstance(resolved, Path)
                self.assertEqual(found, resolved.is_file())
                if sorter.DEFAULT_MTMD.is_file():
                    self.assertEqual(resolved, sorter.DEFAULT_MTMD)
                    self.assertTrue(found)

            # Explicit PATH resolution when default absent
            bin_dir = tmp_path / "pathbin"
            bin_dir.mkdir()
            on_path_exe = bin_dir / "llama-mtmd-cli.exe"
            on_path_exe.write_bytes(b"MZ")
            with mock.patch.dict(os.environ, {"HCS_MTMD_CLI": ""}, clear=False), \
                 mock.patch.object(sorter, "DEFAULT_MTMD", tmp_path / "nope.exe"), \
                 mock.patch("shutil.which", side_effect=lambda name: str(on_path_exe) if "llama-mtmd-cli" in name else None):
                resolved, found = sorter.resolve_mtmd_cli()
                self.assertEqual(resolved, on_path_exe)
                self.assertTrue(found)

    def test_sd_cli_resolver_env_default_and_missing(self):
        with tempfile.TemporaryDirectory() as tmp:
            tmp_path = Path(tmp)
            fake_sd = tmp_path / "sd-cli.exe"
            fake_sd.write_bytes(b"MZ")

            with mock.patch.dict(os.environ, {"HCS_SD_CLI": str(fake_sd)}, clear=False):
                resolved, found = distill.resolve_sd_cli()
                self.assertEqual(resolved, fake_sd)
                self.assertTrue(found)

            missing_sd = tmp_path / "missing-sd.exe"
            with mock.patch.dict(os.environ, {"HCS_SD_CLI": str(missing_sd)}, clear=False):
                resolved, found = distill.resolve_sd_cli()
                self.assertEqual(resolved, missing_sd)
                self.assertFalse(found)

            with mock.patch.dict(os.environ, {"HCS_SD_CLI": ""}, clear=False):
                resolved, found = distill.resolve_sd_cli()
                if distill.DEFAULT_SD_CLI.is_file():
                    self.assertEqual(resolved, distill.DEFAULT_SD_CLI)
                    self.assertTrue(found)

    def test_query_local_vlm_fails_closed_when_missing_or_failing(self):
        with tempfile.TemporaryDirectory() as tmp:
            tmp_path = Path(tmp)
            crisp, _ = _make_crisp_and_blank(tmp_path)
            missing_bin = tmp_path / "no-mtmd.exe"
            missing_model = tmp_path / "no-model.gguf"
            missing_mmproj = tmp_path / "no-mmproj.gguf"

            ok, reason = sorter.query_local_vlm(crisp, missing_bin, missing_model, missing_mmproj)
            self.assertFalse(ok)
            self.assertTrue(reason.startswith("vlm_unavailable:missing_binary:"), msg=reason)

            fake_bin = tmp_path / "mtmd.exe"
            fake_bin.write_bytes(b"MZ")
            ok, reason = sorter.query_local_vlm(crisp, fake_bin, missing_model, missing_mmproj)
            self.assertFalse(ok)
            self.assertTrue(reason.startswith("vlm_unavailable:missing_model:"), msg=reason)

            fake_model = tmp_path / "model.gguf"
            fake_model.write_bytes(b"GGUF")
            ok, reason = sorter.query_local_vlm(crisp, fake_bin, fake_model, missing_mmproj)
            self.assertFalse(ok)
            self.assertTrue(reason.startswith("vlm_unavailable:missing_mmproj:"), msg=reason)

            # Even if files exist, subprocess failure / timeout must fail closed (never return True).
            fake_mmproj = tmp_path / "mmproj.gguf"
            fake_mmproj.write_bytes(b"GGUF")
            with mock.patch("subprocess.run", side_effect=subprocess.TimeoutExpired(cmd=["x"], timeout=1)):
                ok, reason = sorter.query_local_vlm(crisp, fake_bin, fake_model, fake_mmproj)
                self.assertFalse(ok)
                self.assertTrue(reason.startswith("vlm_unavailable:TimeoutExpired"), msg=reason)

    def test_vlm_sorter_cli_signal_only_vs_use_vlm_fail_closed(self):
        with tempfile.TemporaryDirectory() as tmp:
            tmp_path = Path(tmp)
            in_dir = tmp_path / "in"
            in_dir.mkdir()
            _make_crisp_and_blank(in_dir)

            # 1) Default signal-only mode (no --use-vlm) succeeds and separates crisp vs blank.
            out_sig = tmp_path / "out_sig"
            proc_sig = subprocess.run(
                [
                    sys.executable,
                    str(SCRIPTS_DIR / "hcs_vlm_sorter.py"),
                    "--input-dir", str(in_dir),
                    "--out-dir", str(out_sig),
                    "--min-score", "0.45",
                ],
                capture_output=True,
                text=True,
                check=False,
            )
            self.assertEqual(proc_sig.returncode, 0, msg=proc_sig.stderr)
            rep_sig = json.loads((out_sig / "sort_report.json").read_text(encoding="utf-8"))
            self.assertEqual(rep_sig["accepted"], 1)
            self.assertEqual(rep_sig["rejected"], 1)
            self.assertFalse(rep_sig["vlm_verified"])

            # 2) --use-vlm with missing binary fails closed (non-zero exit).
            env = os.environ.copy()
            env["HCS_MTMD_CLI"] = str(tmp_path / "absent-mtmd.exe")
            out_vlm = tmp_path / "out_vlm"
            proc_vlm = subprocess.run(
                [
                    sys.executable,
                    str(SCRIPTS_DIR / "hcs_vlm_sorter.py"),
                    "--input-dir", str(in_dir),
                    "--out-dir", str(out_vlm),
                    "--use-vlm",
                ],
                env=env,
                capture_output=True,
                text=True,
                check=False,
            )
            self.assertNotEqual(proc_vlm.returncode, 0)
            self.assertIn("vlm_unavailable", proc_vlm.stderr)

            # 3) --use-vlm --allow-vlm-skip falls back explicitly without claiming VLM verification.
            out_skip = tmp_path / "out_skip"
            proc_skip = subprocess.run(
                [
                    sys.executable,
                    str(SCRIPTS_DIR / "hcs_vlm_sorter.py"),
                    "--input-dir", str(in_dir),
                    "--out-dir", str(out_skip),
                    "--use-vlm",
                    "--allow-vlm-skip",
                ],
                env=env,
                capture_output=True,
                text=True,
                check=False,
            )
            self.assertEqual(proc_skip.returncode, 0, msg=proc_skip.stderr)
            rep_skip = json.loads((out_skip / "sort_report.json").read_text(encoding="utf-8"))
            self.assertFalse(rep_skip["vlm_verified"])
            self.assertTrue(any("skipped_unverified:vlm_unavailable:" in item["vlm_note"] for item in rep_skip["items"]))

    def test_sdturbo_distill_rejects_missing_sd_cli(self):
        with tempfile.TemporaryDirectory() as tmp:
            tmp_path = Path(tmp)
            missing_sd = tmp_path / "missing-sd-cli.exe"
            with self.assertRaises(FileNotFoundError):
                distill.render_sd_turbo("test", tmp_path / "out.png", 1, sd_cli=missing_sd)

            env = os.environ.copy()
            env["HCS_SD_CLI"] = str(missing_sd)
            proc = subprocess.run(
                [
                    sys.executable,
                    str(SCRIPTS_DIR / "hcs_sdturbo_distill.py"),
                    "--work-dir", str(tmp_path / "work"),
                    "--sorted-dir", str(tmp_path / "sorted"),
                    "--ckpt-out", str(tmp_path / "student.pt"),
                    "--img-out", str(tmp_path / "cmp.png"),
                    "--report", str(tmp_path / "report.json"),
                ],
                env=env,
                capture_output=True,
                text=True,
                check=False,
            )
            self.assertNotEqual(proc.returncode, 0)
            self.assertIn("sd_cli_not_found", proc.stderr)


if __name__ == "__main__":
    unittest.main(verbosity=2)
