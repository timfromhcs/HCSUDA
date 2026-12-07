"""
HCSUDA Python Package (V4.1)

Cross-platform Python bindings for the HCSUDA C ABI (Vulkan 1.4 / CPU AVX2)
with automatic shared-library discovery and pure-Python Q8_0/Q4_0/F16 fallback.
"""

from __future__ import annotations

import ctypes
import math
import os
import platform
import struct
from pathlib import Path
from typing import Dict, List, Optional, Tuple

__version__ = "10.2.0-rc.3"


def _find_shared_lib() -> Optional[Path]:
    system = platform.system()
    names = {
        "Windows": ["hcsuda.dll", "hcsuda_shared.dll"],
        "Linux": ["libhcsuda.so", "libhcsuda_shared.so"],
        "Darwin": ["libhcsuda.dylib", "libhcsuda_shared.dylib"],
    }.get(system, ["libhcsuda.so"])

    env_path = os.environ.get("HCSUDA_LIB")
    if env_path and Path(env_path).is_file():
        return Path(env_path)

    pkg_dir = Path(__file__).resolve().parent
    repo_root = pkg_dir.parent.parent
    search_dirs = [
        pkg_dir,
        repo_root / "build" / "windows-tests" / "RelWithDebInfo",
        repo_root / "build" / "windows-release" / "Release",
        repo_root / "build" / "windows-cpu-only" / "Release",
        repo_root / "build" / "linux-cpu",
    ]
    for d in search_dirs:
        for name in names:
            cand = d / name
            if cand.is_file():
                return cand
    return None


class HcsudaRuntime:
    """Thin ctypes wrapper over the HCSUDA stable C ABI v1."""

    def __init__(self, lib_path: Optional[Path] = None) -> None:
        self.lib_path = lib_path or _find_shared_lib()
        self._lib = None
        if self.lib_path is not None:
            self._lib = ctypes.CDLL(str(self.lib_path))
            self._lib.hcsGetVersionString.restype = ctypes.c_char_p
            self._lib.hcsGetApiVersion.restype = ctypes.c_uint32

    @property
    def has_native(self) -> bool:
        return self._lib is not None

    def version(self) -> str:
        if self._lib is not None:
            raw = self._lib.hcsGetVersionString()
            return raw.decode("utf-8") if raw else __version__
        return __version__

    def api_version(self) -> int:
        if self._lib is not None:
            return int(self._lib.hcsGetApiVersion())
        return 1


def _f32_to_f16(val: float) -> int:
    packed = struct.pack("<e", max(-65504.0, min(65504.0, val)))
    return struct.unpack("<H", packed)[0]


def _f16_to_f32(bits: int) -> float:
    return float(struct.unpack("<e", struct.pack("<H", bits))[0])


def quantize_q8_0(values: List[float]) -> bytes:
    """Quantize FP32 floats into GGUF-compatible Q8_0 blocks (34 bytes per 32 weights)."""
    out = bytearray()
    for base in range(0, len(values), 32):
        chunk = values[base : base + 32]
        amax = max((abs(v) for v in chunk), default=0.0)
        d = amax / 127.0
        inv_d = (1.0 / d) if d != 0.0 else 0.0
        out.extend(struct.pack("<H", _f32_to_f16(d)))
        for i in range(32):
            v = chunk[i] if i < len(chunk) else 0.0
            q = max(-127, min(127, int(round(v * inv_d))))
            out.extend(struct.pack("<b", q))
    return bytes(out)


def dequantize_q8_0(raw: bytes, count: int) -> List[float]:
    """Dequantize GGUF-compatible Q8_0 blocks back into FP32 floats."""
    out: List[float] = []
    blocks = (count + 31) // 32
    for b in range(blocks):
        off = b * 34
        d = _f16_to_f32(struct.unpack("<H", raw[off : off + 2])[0])
        for i in range(32):
            if len(out) >= count:
                break
            q = struct.unpack("<b", raw[off + 2 + i : off + 3 + i])[0]
            out.append(q * d)
    return out


def platform_info() -> Dict[str, str]:
    rt = HcsudaRuntime()
    return {
        "package_version": __version__,
        "native_loaded": str(rt.has_native),
        "native_version": rt.version(),
        "system": platform.system(),
        "machine": platform.machine(),
    }
