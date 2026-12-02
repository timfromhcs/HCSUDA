"""Unit and integration tests for scripts/hcs_upscale_onnx.py (stdlib + numpy + onnxruntime)."""

import os
import struct
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[2]
SCRIPT = ROOT / "scripts" / "hcs_upscale_onnx.py"
sys.path.insert(0, str(ROOT / "scripts"))

import hcs_upscale_onnx as up  # noqa: E402


def _pb_varint(value: int) -> bytes:
    out = bytearray()
    v = int(value)
    while v > 0x7F:
        out.append((v & 0x7F) | 0x80)
        v >>= 7
    out.append(v & 0x7F)
    return bytes(out)


def _pb_key(field_num: int, wire_type: int) -> bytes:
    return _pb_varint((field_num << 3) | wire_type)


def _pb_int(field_num: int, value: int) -> bytes:
    return _pb_key(field_num, 0) + _pb_varint(value)


def _pb_bytes(field_num: int, data: bytes) -> bytes:
    return _pb_key(field_num, 2) + _pb_varint(len(data)) + data


def _pb_str(field_num: int, text: str) -> bytes:
    return _pb_bytes(field_num, text.encode("utf-8"))


def build_resize_4x_onnx_bytes() -> bytes:
    """Build a minimal valid opset-13 ONNX Resize (4x nearest) graph in pure stdlib protobuf."""
    def make_dim(val=None, param=None) -> bytes:
        if val is not None:
            return _pb_int(1, val)
        return _pb_str(2, param)

    def make_value_info(name: str, dims) -> bytes:
        shape = b"".join(_pb_bytes(1, make_dim(*d)) for d in dims)
        tensor_type = _pb_int(1, 1) + _pb_bytes(2, shape)  # elem_type=FLOAT(1)
        type_proto = _pb_bytes(1, tensor_type)
        return _pb_str(1, name) + _pb_bytes(2, type_proto)

    scales_raw = struct.pack("<4f", 1.0, 1.0, 4.0, 4.0)
    scales_init = (
        _pb_int(1, 4)          # dims: [4]
        + _pb_int(2, 1)        # data_type: FLOAT
        + _pb_str(8, "scales") # name
        + _pb_bytes(9, scales_raw)
    )

    attr_mode = _pb_str(1, "mode") + _pb_bytes(4, b"nearest") + _pb_int(20, 3)  # STRING=3
    node = (
        _pb_str(1, "x")
        + _pb_str(1, "")
        + _pb_str(1, "scales")
        + _pb_str(2, "y")
        + _pb_str(3, "resize_4x")
        + _pb_str(4, "Resize")
        + _pb_bytes(5, attr_mode)
    )

    x_info = make_value_info("x", [(1, None), (3, None), (None, "h"), (None, "w")])
    y_info = make_value_info("y", [(1, None), (3, None), (None, "oh"), (None, "ow")])

    graph = (
        _pb_bytes(1, node)
        + _pb_str(2, "upscale4x_test")
        + _pb_bytes(5, scales_init)
        + _pb_bytes(11, x_info)
        + _pb_bytes(12, y_info)
    )
    opset = _pb_int(2, 13)
    return _pb_int(1, 7) + _pb_bytes(7, graph) + _pb_bytes(8, opset)


class TestUpscaleOnnx(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls._tmp = tempfile.TemporaryDirectory()
        cls.tmp_dir = Path(cls._tmp.name)
        cls.model_path = cls.tmp_dir / "synth_4x.onnx"
        cls.model_path.write_bytes(build_resize_4x_onnx_bytes())

        # Deterministic 24x18 RGB gradient image (non-square, exercises multi-tile overlap).
        yy, xx = np.mgrid[0:18, 0:24]
        cls.sample_rgb = np.stack(
            [
                ((xx * 10 + 15) % 256).astype(np.uint8),
                ((yy * 13 + 20) % 256).astype(np.uint8),
                (((xx + yy) * 7 + 40) % 256).astype(np.uint8),
            ],
            axis=2,
        )

    @classmethod
    def tearDownClass(cls):
        cls._tmp.cleanup()

    def _run(self, *args: str) -> subprocess.CompletedProcess:
        return subprocess.run(
            [sys.executable, str(SCRIPT), *args],
            capture_output=True,
            text=True,
            check=False,
        )

    def test_fail_closed_missing_model(self):
        in_png = self.tmp_dir / "in_miss_model.png"
        up.write_png_rgb(str(in_png), self.sample_rgb)
        res = self._run(
            "--model", str(self.tmp_dir / "does_not_exist.onnx"),
            "--input", str(in_png),
            "--output", str(self.tmp_dir / "out.png"),
        )
        self.assertNotEqual(res.returncode, 0)
        self.assertIn("not found", res.stderr.lower())

    def test_fail_closed_missing_input(self):
        res = self._run(
            "--model", str(self.model_path),
            "--input", str(self.tmp_dir / "missing.png"),
            "--output", str(self.tmp_dir / "out.png"),
        )
        self.assertNotEqual(res.returncode, 0)
        self.assertIn("not found", res.stderr.lower())

    def test_fail_closed_invalid_tile_and_overlap(self):
        in_png = self.tmp_dir / "in_tile.png"
        up.write_png_rgb(str(in_png), self.sample_rgb)
        res = self._run(
            "--model", str(self.model_path),
            "--input", str(in_png),
            "--output", str(self.tmp_dir / "out.png"),
            "--tile", "8",
            "--overlap", "100",
        )
        self.assertEqual(res.returncode, 2)

    def test_fail_closed_corrupt_image(self):
        bad_img = self.tmp_dir / "corrupt.png"
        bad_img.write_bytes(b"NOT_A_VALID_PNG_OR_BMP")
        res = self._run(
            "--model", str(self.model_path),
            "--input", str(bad_img),
            "--output", str(self.tmp_dir / "out.png"),
        )
        self.assertNotEqual(res.returncode, 0)

    def test_4x_png_tiled_upscale_exact_pixels(self):
        in_png = self.tmp_dir / "sample.png"
        out_png = self.tmp_dir / "sample_4x.png"
        up.write_png_rgb(str(in_png), self.sample_rgb)

        res = self._run(
            "--model", str(self.model_path),
            "--input", str(in_png),
            "--output", str(out_png),
            "--tile", "16",
            "--overlap", "4",
        )
        self.assertEqual(res.returncode, 0, msg=res.stderr)
        self.assertIn("UPSCALE_ONNX_OK", res.stdout)
        self.assertTrue(out_png.is_file())

        out_rgb = up.load_image_rgb(str(out_png))
        self.assertEqual(out_rgb.shape, (18 * 4, 24 * 4, 3))
        expected = np.repeat(np.repeat(self.sample_rgb, 4, axis=0), 4, axis=1)
        np.testing.assert_array_equal(out_rgb, expected)

    def test_4x_bmp_tiled_upscale_exact_pixels(self):
        in_bmp = self.tmp_dir / "sample.bmp"
        out_bmp = self.tmp_dir / "sample_4x.bmp"
        up.write_bmp_rgb(str(in_bmp), self.sample_rgb)

        res = self._run(
            "--model", str(self.model_path),
            "--input", str(in_bmp),
            "--output", str(out_bmp),
            "--tile", "16",
            "--overlap", "4",
        )
        self.assertEqual(res.returncode, 0, msg=res.stderr)
        self.assertIn("UPSCALE_ONNX_OK", res.stdout)
        self.assertTrue(out_bmp.is_file())

        out_rgb = up.load_image_rgb(str(out_bmp))
        self.assertEqual(out_rgb.shape, (18 * 4, 24 * 4, 3))
        expected = np.repeat(np.repeat(self.sample_rgb, 4, axis=0), 4, axis=1)
        np.testing.assert_array_equal(out_rgb, expected)

    def test_optional_local_real_esrgan_smoke(self):
        real_model = Path(r"D:\HCSModels\upscale\real_esrgan_x4.onnx")
        if not real_model.is_file():
            self.skipTest(f"optional local model absent: {real_model}")
        in_png = self.tmp_dir / "real_in.png"
        out_png = self.tmp_dir / "real_out.png"
        up.write_png_rgb(str(in_png), self.sample_rgb[:16, :16, :])

        res = self._run(
            "--model", str(real_model),
            "--input", str(in_png),
            "--output", str(out_png),
            "--tile", "16",
            "--overlap", "4",
        )
        self.assertEqual(res.returncode, 0, msg=res.stderr)
        out_rgb = up.load_image_rgb(str(out_png))
        self.assertEqual(out_rgb.shape, (64, 64, 3))


if __name__ == "__main__":
    unittest.main(verbosity=2)
