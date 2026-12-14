"""Merge multiple PEFT LoRA adapters (Linear / SLERP / TIES-DARE), evaluate on validation set,
export merged HF weights, and convert to GGUF Q8_0 for Vulkan llama-server/llama-cli inference.
"""

from __future__ import annotations

import argparse
import gc
import json
import shutil
import subprocess
import time
from pathlib import Path

import torch
from peft import PeftModel
from transformers import AutoModelForCausalLM, AutoTokenizer

from train_shwty_lora import encode_chatml, evaluate_loss, load_jsonl, sha256_file


def _resolve_tool(env_name: str, candidates) -> Path:
    """V35-001: locate an external tool by env var or pinned-tree default.

    Fail-closed: raises with an actionable message instead of silently
    pointing at a machine-specific absolute path that may not exist.
    """
    import os

    override = os.environ.get(env_name)
    if override:
        p = Path(override)
        if p.is_file():
            return p
        raise FileNotFoundError(f"{env_name}={override} does not exist or is not a file")
    for c in candidates:
        if c.is_file():
            return c
    raise FileNotFoundError(
        f"external tool not found ({env_name} unset and pinned-tree defaults missing): "
        + ", ".join(str(c) for c in candidates)
        + " — clone ggml-org/llama.cpp at the pinned commit (see AGENTS_HCSUDA_V35.md V35-002) or set "
        + env_name
    )


def convert_hf_path() -> Path:
    root = Path(__file__).resolve().parent.parent
    return _resolve_tool(
        "HCSUDA_CONVERT_HF",
        [root / "external" / "llama.cpp" / "convert_hf_to_gguf.py"],
    )


def llama_quantize_path() -> Path:
    root = Path(__file__).resolve().parent.parent
    return _resolve_tool(
        "HCSUDA_LLAMA_QUANTIZE",
        [
            root / "external" / "llama.cpp" / "build" / "bin" / "Release" / "llama-quantize.exe",
            root / "external" / "llama.cpp" / "build" / "bin" / "llama-quantize",
        ],
    )


def load_adapter_tensors(adapter_dir: Path) -> tuple[dict[str, torch.Tensor], dict]:
    from safetensors.torch import load_file

    cfg = json.loads((adapter_dir / "adapter_config.json").read_text(encoding="utf-8"))
    weights = load_file(str(adapter_dir / "adapter_model.safetensors"))
    return weights, cfg


def ties_dare_merge(w_a: dict[str, torch.Tensor], w_b: dict[str, torch.Tensor],
                    weight_a: float, weight_b: float, density: float = 0.7) -> dict[str, torch.Tensor]:
    merged: dict[str, torch.Tensor] = {}
    all_keys = sorted(set(w_a.keys()) | set(w_b.keys()))
    for k in all_keys:
        if k not in w_b:
            merged[k] = w_a[k].clone()
            continue
        if k not in w_a:
            merged[k] = w_b[k].clone()
            continue
        ta = w_a[k].float()
        tb = w_b[k].float()
        # Trim lowest (1-density) magnitudes, resolve sign conflicts via weighted vote
        if density < 1.0:
            for tensor_ref_name, tensor_val in (("a", ta), ("b", tb)):
                flat = tensor_val.abs().flatten()
                kth = max(1, int(flat.numel() * (1.0 - density)))
                if kth < flat.numel():
                    thresh = torch.kthvalue(flat, kth).values
                    mask = (tensor_val.abs() >= thresh).float()
                    if tensor_ref_name == "a":
                        ta = ta * mask
                    else:
                        tb = tb * mask
        elected_sign = torch.sign(weight_a * ta + weight_b * tb)
        ta_aligned = torch.where(torch.sign(ta) == elected_sign, ta, torch.zeros_like(ta))
        tb_aligned = torch.where(torch.sign(tb) == elected_sign, tb, torch.zeros_like(tb))
        denom = (weight_a * (ta_aligned != 0).float() + weight_b * (tb_aligned != 0).float()).clamp(min=1e-6)
        out = (weight_a * ta_aligned + weight_b * tb_aligned) / denom
        out = torch.where((ta_aligned == 0) & (tb_aligned == 0), 0.5 * (ta + tb), out)
        merged[k] = out.to(w_a[k].dtype)
    return merged


def slerp_merge(w_a: dict[str, torch.Tensor], w_b: dict[str, torch.Tensor], t: float = 0.35) -> dict[str, torch.Tensor]:
    merged: dict[str, torch.Tensor] = {}
    for k in sorted(set(w_a.keys()) | set(w_b.keys())):
        if k not in w_b:
            merged[k] = w_a[k].clone()
            continue
        if k not in w_a:
            merged[k] = w_b[k].clone()
            continue
        v0 = w_a[k].float().flatten()
        v1 = w_b[k].float().flatten()
        n0 = torch.linalg.norm(v0)
        n1 = torch.linalg.norm(v1)
        if n0 < 1e-8 or n1 < 1e-8:
            merged[k] = ((1.0 - t) * w_a[k].float() + t * w_b[k].float()).to(w_a[k].dtype)
            continue
        u0 = v0 / n0
        u1 = v1 / n1
        dot = torch.clamp(torch.dot(u0, u1), -0.9995, 0.9995)
        omega = torch.acos(dot)
        sin_omega = torch.sin(omega)
        if sin_omega.abs() < 1e-4:
            res = (1.0 - t) * v0 + t * v1
        else:
            s0 = torch.sin((1.0 - t) * omega) / sin_omega
            s1 = torch.sin(t * omega) / sin_omega
            res = s0 * v0 + s1 * v1
        merged[k] = res.view_as(w_a[k]).to(w_a[k].dtype)
    return merged


def linear_merge(w_a: dict[str, torch.Tensor], w_b: dict[str, torch.Tensor], t: float = 0.35) -> dict[str, torch.Tensor]:
    merged: dict[str, torch.Tensor] = {}
    for k in sorted(set(w_a.keys()) | set(w_b.keys())):
        if k not in w_b:
            merged[k] = w_a[k].clone()
        elif k not in w_a:
            merged[k] = w_b[k].clone()
        else:
            merged[k] = ((1.0 - t) * w_a[k].float() + t * w_b[k].float()).to(w_a[k].dtype)
    return merged


def main() -> int:
    from safetensors.torch import save_file

    ap = argparse.ArgumentParser()
    ap.add_argument("--base-model", default="D:/HCSModels/train/Qwen2.5-0.5B-Instruct")
    ap.add_argument("--adapter-a", default="D:/HCSModels/lora/shwty-mobile-agent")
    ap.add_argument("--adapter-b", default="D:/HCSModels/lora/shwty-sdturbo-prompter")
    ap.add_argument("--data-dir", default="D:/HCSModels/train/shwty_data")
    ap.add_argument("--out-merged-lora", default="D:/HCSModels/lora/shwty-merged-best")
    ap.add_argument("--out-hf-merged", default="D:/HCSModels/train/Qwen2.5-0.5B-SHWTY-Merged")
    ap.add_argument("--out-gguf", default="D:/HCSModels/llm/Qwen2.5-0.5B/Qwen2.5-0.5B-SHWTY-Mobile-Q8_0.gguf")
    ap.add_argument("--report", default="artifacts/v9.5/train/merge-comparison.json")
    args = ap.parse_args()

    report_path = Path(args.report)
    if report_path.exists():
        report_path.unlink()

    t0 = time.perf_counter()
    tokenizer = AutoTokenizer.from_pretrained(args.base_model)
    val_rows = load_jsonl(Path(args.data_dir) / "val.jsonl", "all")
    val_enc = [encode_chatml(tokenizer, r["messages"], 224) for r in val_rows]

    w_a, cfg_a = load_adapter_tensors(Path(args.adapter_a))
    w_b, _ = load_adapter_tensors(Path(args.adapter_b))

    candidates = {
        "linear": linear_merge(w_a, w_b, 0.35),
        "slerp": slerp_merge(w_a, w_b, 0.35),
        "ties_dare": ties_dare_merge(w_a, w_b, 0.65, 0.35, density=0.75),
    }
    del w_a, w_b
    gc.collect()

    tmp_dir = Path("logs/tmp-merge-eval")
    tmp_dir.mkdir(parents=True, exist_ok=True)
    eval_dirs: dict[str, Path] = {}
    for name, weights in candidates.items():
        sub = tmp_dir / name
        sub.mkdir(parents=True, exist_ok=True)
        (sub / "adapter_config.json").write_text(json.dumps(cfg_a, indent=2), encoding="utf-8")
        save_file(weights, str(sub / "adapter_model.safetensors"))
        eval_dirs[name] = sub
    # Free the in-memory merge tensors before loading the base model; the host is
    # memory-constrained and holding three candidate dicts while loading a fresh
    # float32 base model triggered an allocator abort (V9.5-F-003).
    del candidates
    gc.collect()

    best_name = None
    best_loss = 1e9
    scores: dict[str, float] = {}
    for name, sub in eval_dirs.items():
        base = AutoModelForCausalLM.from_pretrained(args.base_model, dtype=torch.float32)
        pm = PeftModel.from_pretrained(base, str(sub))
        vloss = evaluate_loss(pm, val_enc)
        scores[name] = round(vloss, 5)
        if vloss < best_loss:
            best_loss = vloss
            best_name = name
        del pm, base
        gc.collect()

    out_lora = Path(args.out_merged_lora)
    out_lora.mkdir(parents=True, exist_ok=True)
    (out_lora / "adapter_config.json").write_text(json.dumps(cfg_a, indent=2), encoding="utf-8")
    shutil.copyfile(eval_dirs[best_name] / "adapter_model.safetensors",
                    out_lora / "adapter_model.safetensors")

    base = AutoModelForCausalLM.from_pretrained(args.base_model, dtype=torch.float32)
    pm = PeftModel.from_pretrained(base, str(out_lora))
    merged_model = pm.merge_and_unload()
    out_hf = Path(args.out_hf_merged)
    out_hf.mkdir(parents=True, exist_ok=True)
    merged_model.save_pretrained(str(out_hf))
    tokenizer.save_pretrained(str(out_hf))

    gguf_path = Path(args.out_gguf)
    gguf_path.parent.mkdir(parents=True, exist_ok=True)
    gguf_ok = False
    gguf_error = ""
    try:
        converter = convert_hf_path()
    except FileNotFoundError as exc:
        gguf_error = str(exc)
        print(f"GGUF conversion skipped: {gguf_error}")
    else:
        import sys

        subprocess.run([
            sys.executable, str(converter), str(out_hf),
            "--outfile", str(gguf_path), "--outtype", "q8_0",
        ], check=True)
        gguf_ok = gguf_path.is_file()

    report = {
        "ok": True,
        "strategies_val_loss": scores,
        "winner": best_name,
        "winner_val_loss": scores[best_name],
        "merged_lora_dir": str(out_lora),
        "merged_hf_dir": str(out_hf),
        "merged_gguf": str(gguf_path) if gguf_ok else "",
        "merged_gguf_error": gguf_error,
        "merged_gguf_bytes": gguf_path.stat().st_size if gguf_ok else 0,
        "provenance": {
            "data_dir": str(args.data_dir),
            "sha256_val.jsonl": sha256_file(Path(args.data_dir) / "val.jsonl"),
            "adapter_a": str(args.adapter_a),
            "adapter_a_sha256": sha256_file(Path(args.adapter_a) / "adapter_model.safetensors"),
            "adapter_b": str(args.adapter_b),
            "adapter_b_sha256": sha256_file(Path(args.adapter_b) / "adapter_model.safetensors"),
            "merged_gguf_sha256": sha256_file(gguf_path) if gguf_ok else None,
        },
        "elapsed_sec": round(time.perf_counter() - t0, 2),
    }
    Path(args.report).parent.mkdir(parents=True, exist_ok=True)
    Path(args.report).write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
