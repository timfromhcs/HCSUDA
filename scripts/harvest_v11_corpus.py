#!/usr/bin/env python3
"""Harvest real local HCSUDA job runs, tool actions, and synthetic reasoning pairs into a disjoint V11 corpus."""

from __future__ import annotations

import argparse
import hashlib
import json
import subprocess
import sys
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parent.parent
if str(ROOT / "scripts") not in sys.path:
    sys.path.insert(0, str(ROOT / "scripts"))

from hcs_rsi2 import family_key, grouped_split, redact  # noqa: E402


def _run_tool_capture(cmd: list[str], timeout: int = 30) -> tuple[int, str]:
    try:
        proc = subprocess.run(cmd, capture_output=True, text=True, errors="replace", timeout=timeout)
        out = (proc.stdout or proc.stderr or "").strip()
        return proc.returncode, redact(out[:1200])
    except Exception as exc:
        return -1, redact(f"error:{exc}")


def harvest_environment_traces(bin_dir: Path) -> list[dict[str, Any]]:
    """Run real local HCSUDA CLI tools and capture verified environment trajectories."""
    traces: list[dict[str, Any]] = []
    tools = [
        (
            "env_doctor_probe",
            "hcsdoctor",
            [str(bin_dir / "hcsdoctor.exe"), "--json"],
            "Inspect local Vulkan/CPU compute devices and UMA memory budget on this host using HCSUDA.",
        ),
        (
            "env_infer_probe",
            "hcsinfer",
            [str(bin_dir / "hcsinfer.exe"), "probe", "--json"],
            "Probe configured local AI inference backends (llama-cli, sd-cli, mtmd-cli, whisper-cli, onnx).",
        ),
        (
            "env_hcsbench_vecadd",
            "hcsbench",
            [str(bin_dir / "hcsbench.exe"), "--kernel", "vecadd", "--n", "65536", "--iters", "3", "--json"],
            "Run a bounded vecadd compute benchmark on this host and summarize device and timing.",
        ),
        (
            "env_hcscc_version",
            "hcscc",
            [str(bin_dir / "hcscc.exe"), "--version"],
            "Verify the HCSIR-to-SPIR-V compiler version installed in this HCSUDA build.",
        ),
    ]
    for family, tool_name, cmd, prompt in tools:
        exe = Path(cmd[0])
        if not exe.is_file():
            continue
        rc, output = _run_tool_capture(cmd)
        if rc == 0 and output:
            traces.append({
                "id": f"job_{family}",
                "prompt_family": family,
                "prompt": prompt,
                "response": json.dumps({"tool": tool_name, "exit_code": rc, "observed": output[:600]}, ensure_ascii=False),
                "messages": [
                    {"role": "user", "content": prompt},
                    {"role": "assistant", "content": json.dumps({"tool": tool_name, "exit_code": rc, "observed": output[:600]}, ensure_ascii=False)},
                ],
                "privileged": f"[privileged] Verified local {tool_name} exit={rc} output={output[:240]}",
                "source": "real_local_job_run",
            })
    return traces


def build_synthetic_environment_records() -> list[dict[str, Any]]:
    """Curated synthetic reasoning, LoopCD, SD-Turbo, and CUDA->Vulkan migration records across distinct families."""
    specs = [
        # Family: loopcd_math
        ("loopcd_hidden_eq", "State the exact LoopCD-Hidden extrapolation equation and why it avoids an extra LM head pass.",
         "LoopCD-Hidden computes h_cd = h_R + omega * (h_R - h_1) directly in hidden-state space before the final coda and LM head, avoiding a second output-head pass."),
        ("loopcd_adaptive_omega", "How does LoopCD compute adaptive contrast strength omega from top-2 token probabilities?",
         "Adaptive LoopCD scales omega = omega_max * (1 - (p_1 - p_2)) using the top-2 probability margin so confident tokens receive smaller extrapolation."),
        ("loopcd_fail_closed", "When must HCSUDA disable LoopCD controls instead of running contrast?",
         "HCSUDA must fail closed (HTTP 409 loopcd_unavailable) whenever the active backend does not expose recurrent intermediate loop hidden states or logits."),
        # Family: sdturbo_prompter
        ("sdturbo_cfg_steps", "Generate an SD-Turbo configuration and crisp prompt for a dark cyberpunk GPU compute lab.",
         "{\"steps\":4,\"cfg_scale\":1.0,\"sampler\":\"euler\",\"scheduler\":\"trailing\",\"negative_prompt\":\"\",\"prompt\":\"Crisp studio photograph of an obsidian Vulkan GPU compute rack, cyan fiber optics, 50mm sharp lens, dramatic key light\"}"),
        ("sdturbo_macro_wafer", "Optimize an SD-Turbo prompt for a silicon wafer macro shot per best practices.",
         "{\"steps\":4,\"cfg_scale\":1.0,\"sampler\":\"euler\",\"scheduler\":\"trailing\",\"negative_prompt\":\"\",\"prompt\":\"Macro studio photograph of an iridescent silicon compute microchip wafer, sharp ring light reflections, fine metallic traces, shallow depth of field\"}"),
        ("sdturbo_vlm_gate", "What happens after SD-Turbo renders candidate images in HCSUDA V11?",
         "Candidates pass through training-free signal/dHash recycling (hcs_image_recycle.py) and real SmolVLM2-500M quality filtering (hcs_vlm_sorter.py --use-vlm) before student distillation."),
        # Family: cuda_migration
        ("cuda_vecadd_scan", "How does hcsport classify a simple elementwise CUDA vecadd kernel?",
         "hcsport classifies simple elementwise vector kernels with flat thread indexing as Supported/Translated to HCSIR and GLSL/SPIR-V for Vulkan execution."),
        ("cuda_cublas_unsupported", "How does HCSUDA handle proprietary NVIDIA cuBLAS or CUBIN binaries?",
         "HCSUDA fails closed and reports CUBIN/SASS and proprietary CUDA libraries (cuBLAS, cuDNN) as Unsupported without impersonating nvcuda.dll."),
        # Family: shwty_agent_tools
        ("tool_doctor_json", "Which HCSUDA CLI tool inspects Vulkan ICDs, extensions, and UMA memory budget?",
         "Use `hcsdoctor --json` to query real Vulkan devices, ICD identity, subgroup properties, and VK_EXT_memory_budget."),
        ("tool_mobile_vision", "How does SHWTY Mobile pass a phone frame into the Studio Agent IDE?",
         "POST /api/v1/mobile/vision validates <=64 KiB PNG/JPEG frames in memory, runs optional SmolVLM2 analysis, and attaches it to POST /api/v1/agent/stream via include_mobile_frame."),
        ("tool_upscale_onnx", "Which command upscales an SD-Turbo PNG 4x using the local ONNX Real-ESRGAN model?",
         "Run `hcsinfer upscale --model D:/HCSModels/upscale/real_esrgan_x4.onnx --input <in.png> --output <out.png>` using tiled ONNX Runtime inference."),
        # Family: rsi_integrity
        ("rsi_collapse_guard", "Which metrics must pass before HCSUDA promotes an RSI 2.0 checkpoint?",
         "Promotion requires positive held-out gain, val loss improvement, token entropy above the collapse floor, distinct 4-gram diversity above threshold, and JEV safety pass."),
        ("rsi_disjoint_split", "Why must HCSUDA split training corpora by prompt_family rather than random lines?",
         "Random line splits leak paraphrased prompts across train/val/test; grouping by prompt_family keeps held-out evaluation uncontaminated."),
        # Family: memory_safety
        ("uma_budget_rule", "How must HCSUDA manage memory on AMD Radeon 680M UMA hardware?",
         "Query VK_EXT_memory_budget, enforce the user memory_cap_mib limit, stage large weights via HddRamStreamBuffer, and run heavy training jobs sequentially."),
        ("local_first_policy", "When may HCSUDA download remote models or bind to LAN interfaces?",
         "Never silently: loopback-only and zero external downloads are the default; LAN mode (--lan + 6-digit pairing PIN) and model pulls require explicit owner opt-in."),
    ]
    rows: list[dict[str, Any]] = []
    for idx, (fam, prompt, resp) in enumerate(specs):
        rows.append({
            "id": f"syn_{idx:03d}_{fam}",
            "prompt_family": fam,
            "prompt": prompt,
            "response": resp,
            "messages": [
                {"role": "user", "content": prompt},
                {"role": "assistant", "content": resp},
            ],
            "privileged": f"[privileged] Verified HCSUDA V11 spec for {fam}: {resp[:160]}",
            "source": "synthetic_hcsuda_v11",
        })
    return rows


def harvest_corpus(out_dir: Path, bin_dir: Path, include_real_jobs: bool = True) -> dict[str, Any]:
    out_dir.mkdir(parents=True, exist_ok=True)
    records = build_synthetic_environment_records()
    real_count = 0
    if include_real_jobs:
        real_traces = harvest_environment_traces(bin_dir)
        real_count = len(real_traces)
        records.extend(real_traces)

    splits = grouped_split(records, ratios=(0.70, 0.15, 0.15), seed=11)
    files: dict[str, str] = {}
    counts: dict[str, int] = {}
    for name in ("train", "val", "test"):
        items = splits[name]
        p = out_dir / f"{name}.jsonl"
        p.write_text(
            "\n".join(json.dumps(item, ensure_ascii=False) for item in items) + ("\n" if items else ""),
            encoding="utf-8",
        )
        files[name] = str(p)
        counts[name] = len(items)

    fam_sets = {k: {family_key(r) for r in splits[k]} for k in ("train", "val", "test")}
    shared = {
        "train_val": sorted(fam_sets["train"] & fam_sets["val"]),
        "train_test": sorted(fam_sets["train"] & fam_sets["test"]),
        "val_test": sorted(fam_sets["val"] & fam_sets["test"]),
    }
    manifest = {
        "ok": True,
        "total_records": len(records),
        "real_job_records": real_count,
        "synthetic_records": len(records) - real_count,
        "counts": counts,
        "shared_families": shared,
        "corpus_sha256": hashlib.sha256(
            "".join(json.dumps(r, sort_keys=True) for r in records).encode("utf-8")
        ).hexdigest(),
        "files": files,
    }
    (out_dir / "split-manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    return manifest


def main() -> int:
    ap = argparse.ArgumentParser(description="Harvest real HCSUDA jobs + synthetic data into a disjoint V11 corpus")
    ap.add_argument("--out-dir", default="D:/HCSModels/train/v11_corpus")
    ap.add_argument("--bin-dir", default="build/windows-tests/RelWithDebInfo")
    ap.add_argument("--no-real-jobs", action="store_true")
    args = ap.parse_args()
    manifest = harvest_corpus(Path(args.out_dir), Path(args.bin_dir), include_real_jobs=not args.no_real_jobs)
    print(json.dumps(manifest, ensure_ascii=False))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
