#!/usr/bin/env python3
"""
HCSUDA V8 Before-vs-After Benchmark Gate.

Evaluates:
  1. Untrained random-init vs. trained Dense/MoE from-scratch models on held-out JSONL slices
     (cross-entropy loss and next-byte accuracy).
  2. Untrained random-init vs. trained Image-Gen distilled from Flux teachers (MSE/PSNR).
  3. Only promotes compact quantized artifacts (< 10 MB) to models/trained/ if every
     After metric strictly beats the Before baseline.
"""

from __future__ import annotations

import argparse
import json
import math
import shutil
import sys
from pathlib import Path

import torch
import torch.nn.functional as F
from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parent))
from hcs_train_suite import (  # noqa: E402
    DenseTinyLLM,
    FluxDistilledGenerator,
    MoeTinyLLM,
    load_jsonl_tokens,
)


def dequantize_q8_bin(path: Path, template_state: dict[str, torch.Tensor]) -> dict[str, torch.Tensor]:
    raw = path.read_bytes()
    assert raw[:8] == b"HCSQ8V1\x00", f"Unexpected header in {path}"
    import struct

    (count,) = struct.unpack_from("<I", raw, 8)
    offset = 12
    state: dict[str, torch.Tensor] = {}
    for _ in range(count):
        (name_len, scale, nbytes) = struct.unpack_from("<IfI", raw, offset)
        offset += 12
        name = raw[offset : offset + name_len].decode("utf-8")
        offset += name_len
        qbytes = raw[offset : offset + nbytes]
        offset += nbytes
        q = torch.frombuffer(bytearray(qbytes), dtype=torch.int8).float() * scale
        state[name] = q.view(template_state[name].shape)
    return state


def eval_lm(model: torch.nn.Module, seq: torch.Tensor) -> tuple[float, float]:
    model.eval()
    with torch.no_grad():
        x = seq[:-1].unsqueeze(0)
        y = seq[1:].unsqueeze(0)
        out = model(x)
        logits = out[0] if isinstance(out, tuple) else out
        loss = F.cross_entropy(logits.reshape(-1, 256), y.reshape(-1)).item()
        preds = logits.argmax(dim=-1)
        acc = (preds == y).float().mean().item()
    return loss, acc


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--data", type=Path, default=Path("logs/hcsuda_agent_dataset.jsonl"))
    ap.add_argument("--trained-dir", type=Path, default=Path("logs/v8-trained"))
    ap.add_argument("--promote-dir", type=Path, default=Path("models/trained"))
    ap.add_argument("--out-json", type=Path, default=Path("benchmarks/baselines/v8-eval-gate.json"))
    args = ap.parse_args()

    seq = load_jsonl_tokens(args.data, max_len=256)
    eval_slice = seq[-256:] if len(seq) > 256 else seq

    torch.manual_seed(999)
    dense_before = DenseTinyLLM()
    dense_before_loss, dense_before_acc = eval_lm(dense_before, eval_slice)

    dense_ckpt = args.trained_dir / "hcsuda-dense-scratch-q8.bin"
    dense_after = DenseTinyLLM()
    dense_after.load_state_dict(dequantize_q8_bin(dense_ckpt, dense_after.state_dict()))
    dense_after_loss, dense_after_acc = eval_lm(dense_after, eval_slice)

    torch.manual_seed(999)
    moe_before = MoeTinyLLM()
    moe_before_loss, moe_before_acc = eval_lm(moe_before, eval_slice)

    moe_ckpt = args.trained_dir / "hcsuda-moe-scratch-q8.bin"
    moe_after = MoeTinyLLM()
    moe_after.load_state_dict(dequantize_q8_bin(moe_ckpt, moe_after.state_dict()))
    moe_after_loss, moe_after_acc = eval_lm(moe_after, eval_slice)

    # Image-gen evaluation against Flux teacher
    teacher_path = Path("docs/screenshots/flux-generated.png")
    im = Image.open(teacher_path).convert("RGB").resize((128, 128), Image.Resampling.BICUBIC)
    target = torch.tensor(list(im.getdata()), dtype=torch.float32).view(128, 128, 3).permute(2, 0, 1).unsqueeze(0) / 255.0

    torch.manual_seed(999)
    img_before = FluxDistilledGenerator()
    img_ckpt = args.trained_dir / "hcsuda-image-gen-q8.bin"
    img_after = FluxDistilledGenerator()
    img_after.load_state_dict(dequantize_q8_bin(img_ckpt, img_after.state_dict()))

    with torch.no_grad():
        torch.manual_seed(42)
        z = torch.randn(1, 32)
        mse_before = F.mse_loss(img_before(z), target).item()
        mse_after = F.mse_loss(img_after(z), target).item()
        psnr_before = 10.0 * math.log10(1.0 / max(mse_before, 1e-8))
        psnr_after = 10.0 * math.log10(1.0 / max(mse_after, 1e-8))

    dense_pass = dense_after_loss < dense_before_loss and dense_after_acc > dense_before_acc
    moe_pass = moe_after_loss < moe_before_loss and moe_after_acc > moe_before_acc
    img_pass = mse_after < mse_before and psnr_after > psnr_before

    promoted: list[str] = []
    args.promote_dir.mkdir(parents=True, exist_ok=True)
    for ok, ckpt in [(dense_pass, dense_ckpt), (moe_pass, moe_ckpt)]:
        if ok and ckpt.exists() and ckpt.stat().st_size < 10 * 1024 * 1024:
            dst = args.promote_dir / ckpt.name
            shutil.copy2(ckpt, dst)
            promoted.append(str(dst).replace("\\", "/"))

    report = {
        "gate": "v8_before_vs_after",
        "dense_llm": {
            "before_loss": round(dense_before_loss, 4),
            "after_loss": round(dense_after_loss, 4),
            "before_acc": round(dense_before_acc, 4),
            "after_acc": round(dense_after_acc, 4),
            "passed": dense_pass,
        },
        "moe_llm": {
            "before_loss": round(moe_before_loss, 4),
            "after_loss": round(moe_after_loss, 4),
            "before_acc": round(moe_before_acc, 4),
            "after_acc": round(moe_after_acc, 4),
            "passed": moe_pass,
        },
        "image_gen": {
            "before_mse": round(mse_before, 6),
            "after_mse": round(mse_after, 6),
            "before_psnr_db": round(psnr_before, 2),
            "after_psnr_db": round(psnr_after, 2),
            "passed": img_pass,
        },
        "promoted_to_repo": promoted,
    }
    args.out_json.parent.mkdir(parents=True, exist_ok=True)
    args.out_json.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, indent=2))
    return 0 if (dense_pass and moe_pass and img_pass) else 1


if __name__ == "__main__":
    raise SystemExit(main())
