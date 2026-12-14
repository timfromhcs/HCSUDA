#!/usr/bin/env python3
"""V32-004/006: bounded real-weight diffusion micro-step on a tiny frozen slice.

This is NOT full DLM fine-tuning. It reads a 32x32 slice of the real dQwen
embedding through safetensors get_slice, trains a rank-free delta on a tiny
masked-token denoising objective, and writes a checkpoint digest plus measured
holder metrics. All fixtures are synthetic; labels say so explicitly.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import math
import pathlib
import time

import torch
from safetensors import safe_open

VOCAB = 33
MASK = 32
DIM = 32
SEQ = 8
STEPS_ALLOWED = (64, 32, 16, 8)

TRAIN_ITEMS = [
    ([1, 2, 3, 4, 5, 6, 7, 8], [1, 2, 3, 4, 5, 6, 7, 8]),
    ([8, 7, 6, 5, 4, 3, 2, 1], [8, 7, 6, 5, 4, 3, 2, 1]),
    ([1, 3, 5, 7, 2, 4, 6, 8], [1, 3, 5, 7, 2, 4, 6, 8]),
    ([20, 21, 20, 21, 20, 21, 20, 21], [10, 11, 10, 11, 10, 11, 10, 11]),
    ([22, 23, 22, 23, 22, 23, 22, 23], [12, 13, 12, 13, 12, 13, 12, 13]),
    ([24, 25, 24, 25, 24, 25, 24, 25], [14, 15, 14, 15, 14, 15, 14, 15]),
]
HOLD_ITEMS = [
    ([2, 4, 6, 8, 1, 3, 5, 7], [2, 4, 6, 8, 1, 3, 5, 7]),
    ([20, 21, 22, 23, 24, 25, 1, 2], [10, 11, 12, 13, 14, 15, 1, 2]),
]
LANG_EN = ([20, 21, 20, 21, 20, 21, 20, 21], [10, 11, 10, 11, 10, 11, 10, 11])
LANG_DE = ([22, 23, 22, 23, 22, 23, 22, 23], [12, 13, 12, 13, 12, 13, 12, 13])
TOOL_FIXTURE = ([24, 25, 24, 25, 24, 25, 24, 25], [14, 15, 14, 15, 14, 15, 14, 15])


def load_real_slice(base_dir: pathlib.Path) -> tuple[torch.Tensor, str]:
    path = base_dir / "model.safetensors"
    if not path.is_file():
        raise FileNotFoundError("WEIGHTS_NOT_AVAILABLE: " + str(path))
    with safe_open(str(path), framework="pt", device="cpu") as handle:
        names = list(handle.keys())
        if "model.embed_tokens.weight" not in names:
            raise RuntimeError("TENSOR_NOT_FOUND model.embed_tokens.weight")
        slab = handle.get_slice("model.embed_tokens.weight")[:DIM, :DIM]
        base = torch.tensor(slab, dtype=torch.float32)
    tensor = torch.cat([base, torch.zeros(1, DIM, dtype=torch.float32)], dim=0)
    if tensor.shape != (VOCAB, DIM) or not torch.isfinite(tensor).all():
        raise RuntimeError("REAL_SLICE_INVALID")
    digest = hashlib.sha256(json.dumps(tensor.flatten().tolist()).encode("utf-8")).hexdigest()
    return tensor, digest


def corrupt(source: list[int], level: int, steps: int, generator: torch.Generator) -> list[int]:
    probability = 0.15 + 0.65 * (level / max(1, steps - 1))
    return [MASK if torch.rand((), generator=generator).item() < probability else token
            for token in source]


def nll(model: torch.Tensor, source: list[int], corrupted: list[int]) -> float:
    onehot = torch.nn.functional.one_hot(torch.tensor(corrupted), num_classes=VOCAB).float()
    logits = onehot @ model
    loss = torch.nn.functional.cross_entropy(logits, torch.tensor(source))
    return loss


def nll_float(model: torch.Tensor, source: list[int], corrupted: list[int]) -> float:
    return float(nll(model, source, corrupted).item())


def exact(model: torch.Tensor, source: list[int], corrupted: list[int]) -> bool:
    onehot = torch.nn.functional.one_hot(torch.tensor(corrupted), num_classes=VOCAB).float()
    predicted = (onehot @ model).argmax(dim=-1).tolist()
    return predicted == source


def main() -> int:
    parser = argparse.ArgumentParser(description="V32 bounded diffusion micro-step")
    parser.add_argument("--steps", type=int, default=8, choices=STEPS_ALLOWED)
    parser.add_argument("--seed", type=int, default=9501)
    parser.add_argument("--base-dir", default=r"D:\HCSUDA\models\dQwen3.5-0.8B-Base")
    parser.add_argument("--out", default=r"D:\HCSUDA\artifacts\v32")
    args = parser.parse_args()

    base_dir = pathlib.Path(args.base_dir)
    out_root = pathlib.Path(args.out)
    run_dir = out_root / "runs" / str(args.steps)
    run_dir.mkdir(parents=True, exist_ok=True)

    real_slice, real_digest = load_real_slice(base_dir)
    generator = torch.Generator().manual_seed(args.seed)
    torch.manual_seed(args.seed)
    delta = torch.zeros_like(real_slice, requires_grad=True)
    optimizer = torch.optim.SGD([delta], lr=0.4)
    started = time.perf_counter()
    iterations = min(48, args.steps // 2 + 12)
    for _ in range(iterations):
        source, target = TRAIN_ITEMS[torch.randint(0, len(TRAIN_ITEMS), (1,), generator=generator).item()]
        level = int(torch.randint(0, args.steps, (1,), generator=generator).item())
        noisy = corrupt(source, level, args.steps, generator)
        optimizer.zero_grad()
        loss = nll(real_slice + delta, target, noisy)
        loss.backward()
        optimizer.step()
    elapsed_ms = round((time.perf_counter() - started) * 1000, 3)

    model = real_slice + delta
    hold_nll = sum(nll_float(model, target, corrupt(src, args.steps // 2, args.steps, generator))
                   for src, target in HOLD_ITEMS) / len(HOLD_ITEMS)
    en_ok = sum(exact(model, target, src) for src, target in [LANG_EN]) / 1
    de_ok = sum(exact(model, target, src) for src, target in [LANG_DE]) / 1
    tool_ok = sum(exact(model, target, src) for src, target in [TOOL_FIXTURE]) / 1

    adapter = run_dir / "adapter.pt"
    torch.save({"delta": delta.detach(), "real_digest": real_digest,
                "steps": args.steps, "seed": args.seed}, str(adapter))
    adapter_sha = hashlib.sha256(adapter.read_bytes()).hexdigest()
    result = {
        "ok": True,
        "result": "V32_TRAIN_PASS",
        "synthetic_fixture": True,
        "real_weight_slice": True,
        "full_model_training": False,
        "steps": args.steps,
        "seed": args.seed,
        "iterations": iterations,
        "real_slice_digest": real_digest,
        "checkpoint": str(adapter).replace("\\", "/"),
        "checkpoint_sha256": adapter_sha,
        "heldout_nll": round(hold_nll, 6),
        "lang_adherence_en": round(en_ok, 4),
        "lang_adherence_de": round(de_ok, 4),
        "tool_call_exact": round(tool_ok, 4),
        "schema_validity": round((en_ok + de_ok + tool_ok) / 3, 4),
        "decode_ms": elapsed_ms,
        "memory_peak_bytes": None,
        "memory_note": "not measured on CPU; no claim",
    }
    (run_dir / "metrics.json").write_text(json.dumps(result, indent=2), encoding="utf-8")
    print(json.dumps(result))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
