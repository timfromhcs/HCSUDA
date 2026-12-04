#!/usr/bin/env python3
"""Generate verified Markdown benchmark table directly from raw hcsbench JSON files."""

from __future__ import annotations

import json
from pathlib import Path


def load_last_entries(path: Path, backend: str) -> dict[str, dict]:
    raw = path.read_text(encoding="utf-8-sig").strip()
    entries = {}
    for line in raw.splitlines():
        line = line.strip()
        if not line.startswith("["):
            continue
        arr = json.loads(line)
        for item in arr:
            if item.get("backend") == backend:
                entries[item["kernel"]] = item
    return entries


def main() -> int:
    vk_path = Path("benchmarks/baselines/radeon680m-2026-12-04-v10rc4.json")
    cpu_path = Path("benchmarks/baselines/ryzen7735hs-cpu-2026-12-04-v10rc4.json")
    vk = load_last_entries(vk_path, "Vulkan")
    cpu = load_last_entries(cpu_path, "CPU")

    kernels = [
        "vecadd_f32",
        "scale_f32",
        "reduce_sum_f32",
        "dot_f32",
        "matmul_f32",
        "gemm_f32",
        "scan_f32",
        "transpose_f32",
    ]
    print("| Kernel | Shape | Radeon 680M (Vulkan submit+wait) | Ryzen 7 7735HS (CPU) | Speedup (CPU / Vulkan) |")
    print("|---|---|---|---|---|")
    for k in kernels:
        v = vk[k]
        c = cpu[k]
        speedup = c["median_ms"] / v["median_ms"] if v["median_ms"] > 0 else 0.0
        print(
            f"| `{k}` | `{v['shape']}` | **{v['median_ms']:.4f} ms** ({v['gb_per_s']:.2f} GB/s) "
            f"| {c['median_ms']:.4f} ms ({c['gb_per_s']:.2f} GB/s) | **{speedup:.2f}x** |"
        )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
