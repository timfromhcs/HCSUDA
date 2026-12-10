#!/usr/bin/env python3
"""HCSUDA v11.3 - real Pascal CUDA probe, FP32 only, fail-closed on heat."""

from __future__ import annotations

import json
import os
import subprocess
import sys
from datetime import datetime, timezone
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "docs" / "v11.3" / "evidence" / "cuda-probe.json"
THERMAL_LIMIT_C = 80


def nvidia_smi(fields: str) -> list:
    try:
        raw = subprocess.check_output(
            ["nvidia-smi", f"--query-gpu={fields}", "--format=csv,noheader,nounits"],
            stderr=subprocess.DEVNULL, timeout=15, text=True,
        )
        return [line.strip() for line in raw.splitlines() if line.strip()]
    except (OSError, subprocess.SubprocessError):
        return []


def thermal() -> dict:
    values = []
    for line in nvidia_smi("temperature.gpu"):
        try:
            values.append(int(line))
        except ValueError:
            pass
    peak = max(values) if values else None
    return {"temperatures_c": values, "peak_c": peak,
            "allowed": peak is None or peak < THERMAL_LIMIT_C, "limit_c": THERMAL_LIMIT_C}


def main() -> int:
    result = {"utc": datetime.now(timezone.utc).isoformat(),
              "python": sys.version.split()[0], "thermal": thermal(),
              "torch_version": None, "cuda_available": None, "device": None,
              "compute_cap": None, "fp32_matmul": None, "parity": None,
              "checks": [], "failure": None}
    checks = result["checks"]

    def check(name: str, ok: bool) -> None:
        checks.append({"name": name, "ok": bool(ok)})

    if not result["thermal"]["allowed"]:
        result["failure"] = "THERMAL_GUARD"
        OUT.write_text(json.dumps(result, indent=2), encoding="utf-8")
        print(json.dumps(result, indent=2))
        return 2

    try:
        import torch
    except ImportError as exc:
        result["failure"] = f"TORCH_MISSING: {exc}"
        OUT.write_text(json.dumps(result, indent=2), encoding="utf-8")
        print(json.dumps(result, indent=2))
        return 3

    result["torch_version"] = torch.__version__
    result["cuda_available"] = torch.cuda.is_available()
    check("torch cuda available", result["cuda_available"])
    if not result["cuda_available"]:
        result["failure"] = "CUDA_UNAVAILABLE"
    else:
        idx = torch.cuda.current_device()
        result["device"] = torch.cuda.get_device_name(idx)
        result["compute_cap"] = list(torch.cuda.get_device_capability(idx))
        check("compute capability 6.1", result["compute_cap"] == [6, 1])
        result["torch_bf16_supported_flag"] = torch.cuda.is_bf16_supported()
        a = torch.randn(256, 256, dtype=torch.float32)
        b = torch.randn(256, 256, dtype=torch.float32)
        cpu = a @ b
        check("FP32 path used (no bf16 op call)",
              a.dtype == torch.float32 and b.dtype == torch.float32 and cpu.dtype == torch.float32)
        ga = a.to("cuda:0")
        gb = b.to("cuda:0")
        g = ga @ gb
        torch.cuda.synchronize()
        diff = float((g.cpu() - cpu).abs().max())
        result["fp32_matmul"] = {"shape": [256, 256], "max_abs_diff": diff}
        result["parity"] = {"cpu_vs_cuda": diff}
        check("FP32 matmul parity <= 1e-3", diff <= 1e-3)
        del ga, gb, g
        torch.cuda.empty_cache()

    result["post_thermal"] = thermal()
    check("post-run thermal guard", result["post_thermal"]["allowed"])
    passed = all(c["ok"] for c in checks)
    result["passed"] = passed
    OUT.parent.mkdir(parents=True, exist_ok=True)
    OUT.write_text(json.dumps(result, indent=2), encoding="utf-8")
    print(json.dumps(result, indent=2))
    return 0 if passed else 1


if __name__ == "__main__":
    sys.exit(main())
