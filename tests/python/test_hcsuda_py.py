import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "python"))

import hcsuda  # noqa: E402


def test_q8_0_roundtrip():
    src = [((i % 19) - 9) * 0.125 for i in range(70)]
    q = hcsuda.quantize_q8_0(src)
    assert len(q) == 3 * 34
    dec = hcsuda.dequantize_q8_0(q, len(src))
    assert len(dec) == len(src)
    max_err = max(abs(a - b) for a, b in zip(src, dec))
    assert max_err < 0.02, f"max_err too high: {max_err}"


def test_platform_info():
    info = hcsuda.platform_info()
    assert info["package_version"] == hcsuda.__version__
    assert info["system"] != ""


if __name__ == "__main__":
    test_q8_0_roundtrip()
    test_platform_info()
    print("PYTHON_HCSUDA_TEST_PASS", hcsuda.platform_info())
