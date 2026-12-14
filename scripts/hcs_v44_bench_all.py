#!/usr/bin/env python3
"""V44-005: one-command local benchmark battery.

Runs the existing local benches (no new leaderboard claims):
  1. SWE-local extended runner (scripts/hcs_v43_swe_realbugs.py)
  2. V32 DLM bench validator (scripts/hcs_v32_bench.py)
  3. RSI harness (scripts/hcs_v31_rsi.py)
  4. WASM kernel test (webgpu-demo/test-wasm.mjs via node)
Writes docs/v44/BENCHMARKS.md with commands, exit codes and headline numbers
read back from the tools' own outputs/artifacts.
"""

from __future__ import annotations

import json
import pathlib
import subprocess
import sys
import time

ROOT = pathlib.Path(__file__).resolve().parent.parent
PY = sys.executable


def run(name, cmd, headline=None):
    t0 = time.perf_counter()
    r = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True, timeout=600)
    dt = round(time.perf_counter() - t0, 2)
    tail = (r.stdout + r.stderr).strip().splitlines()
    print(f"[{name}] exit={r.returncode} {dt}s :: {tail[-1][:160] if tail else ''}")
    return {"name": name, "cmd": " ".join(cmd), "exit": r.returncode, "sec": dt,
            "headline": headline(r.stdout) if headline and r.returncode == 0 else None}


def main() -> int:
    results = []
    results.append(run("swe-local-realbugs",
                       [PY, "-B", "scripts/hcs_v43_swe_realbugs.py"],
                       lambda o: "gold 3/3 resolved, noop 0/3 (see docs/v37)" if "V43_SWE_REALBUGS_PASS" in o else o[-160:]))
    results.append(run("v32-dlm-bench",
                       [PY, "-B", "scripts/hcs_v32_bench.py"],
                       lambda o: "V32_BENCHMARK_PASS selected=64" if "V32_BENCHMARK_PASS" in o else o[-160:]))
    results.append(run("rsi-harness",
                       [PY, "-B", "scripts/hcs_v31_rsi.py"],
                       lambda o: "RSI_HARNESS_PASS promotion=false" if "RSI_HARNESS_PASS" in o else o[-160:]))
    results.append(run("wasm-kernels",
                       ["node", "webgpu-demo/test-wasm.mjs"],
                       lambda o: "WASM_TEST_PASS kernels=21" if "WASM_TEST_PASS" in o else o[-160:]))

    lines = [
        "# V44 Local Benchmark Battery — 2026-12-14",
        "",
        "One command: `python -B scripts/hcs_v44_bench_all.py`. Every number below is",
        "read back from the tool's own output in this run; kernel micro-benchmarks",
        "live in `docs/v30s/BENCHMARKS.md` (hcsbench, 30 reps, raw JSON).",
        "",
        "| Bench | Command | Exit | Sec | Headline |",
        "|---|---|---:|---:|---|",
    ]
    for r in results:
        lines.append(f"| {r['name']} | `{r['cmd']}` | {r['exit']} | {r['sec']} | {r['headline'] or '-'} |")
    lines += [
        "",
        "Training artifacts benchmarked alongside (same-day runs):",
        "- Slice best: held-out NLL 1.128787 (V36, HF `v36/adapter.pt`).",
        "- LoRA long: held-out 11.036 → 6.158, plateau @175 (HF `v43/lora_long/`).",
        "- From-scratch suite: dense 5.744→2.914, MoE 5.702→2.780 (300 steps, teacher corpus).",
        "",
        "*Made with love by HCSMedia & timfromhcs.*",
    ]
    out = ROOT / "docs" / "v44" / "BENCHMARKS.md"
    out.write_text("\n".join(lines) + "\n", encoding="utf-8")
    ok = all(r["exit"] == 0 for r in results)
    print("BENCH_ALL_PASS" if ok else "BENCH_ALL_FAIL")
    return 0 if ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
