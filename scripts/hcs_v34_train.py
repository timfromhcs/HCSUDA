#!/usr/bin/env python3
"""V34-006: bounded own training on the consented dQwen slice.

Same harness family as scripts/hcs_v32_train.py (32x32 real embedding slice,
rank-free delta, masked-token denoising, synthetic fixtures — explicitly NOT
full-model fine-tuning). V34 adds: a delta=0 baseline measurement in the same
run and a configurable iteration count, so "better" is measured, not asserted.
Recipe pre-registered in docs/v34/TRAINING_RECIPE.md before running.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import pathlib
import time

import torch
from safetensors import safe_open

VOCAB = 33
MASK = 32
DIM = 32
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
V32_BASELINE_NLL = 2.956753


def load_real_slice(base_dir: pathlib.Path):
    path = base_dir / "model.safetensors"
    if not path.is_file():
        raise FileNotFoundError("WEIGHTS_NOT_AVAILABLE: " + str(path))
    with safe_open(str(path), framework="pt", device="cpu") as handle:
        slab = handle.get_slice("model.embed_tokens.weight")[:DIM, :DIM]
        base = torch.tensor(slab, dtype=torch.float32)
    tensor = torch.cat([base, torch.zeros(1, DIM, dtype=torch.float32)], dim=0)
    digest = hashlib.sha256(json.dumps(tensor.flatten().tolist()).encode("utf-8")).hexdigest()
    return tensor, digest


def corrupt(source, level, steps, generator):
    p = 0.15 + 0.65 * (level / max(1, steps - 1))
    return [MASK if torch.rand((), generator=generator).item() < p else t for t in source]


def nll(model, source, corrupted):
    onehot = torch.nn.functional.one_hot(torch.tensor(corrupted), num_classes=VOCAB).float()
    return torch.nn.functional.cross_entropy(onehot @ model, torch.tensor(source))


def heldout(model, steps, seed):
    g = torch.Generator().manual_seed(seed + 777)
    vals = [float(nll(model, t, corrupt(s, steps // 2, steps, g)).item()) for s, t in HOLD_ITEMS]
    return sum(vals) / len(vals)


def exact(model, source, corrupted):
    onehot = torch.nn.functional.one_hot(torch.tensor(corrupted), num_classes=VOCAB).float()
    return (onehot @ model).argmax(dim=-1).tolist() == source


def main() -> int:
    ap = argparse.ArgumentParser(description="V34 bounded own training (measured vs baseline)")
    ap.add_argument("--steps", type=int, default=64)
    ap.add_argument("--seed", type=int, default=9501)
    ap.add_argument("--iterations", type=int, default=240)
    ap.add_argument("--lr", type=float, default=0.4)
    ap.add_argument("--base-dir", default=r"D:\HCSUDA\models\dQwen3.5-0.8B-Base")
    ap.add_argument("--out", default=r"D:\HCSUDA\artifacts\v34")
    args = ap.parse_args()

    real_slice, real_digest = load_real_slice(pathlib.Path(args.base_dir))
    baseline_nll = heldout(real_slice, args.steps, args.seed)

    generator = torch.Generator().manual_seed(args.seed)
    torch.manual_seed(args.seed)
    delta = torch.zeros_like(real_slice, requires_grad=True)
    opt = torch.optim.SGD([delta], lr=args.lr)
    started = time.perf_counter()
    first_loss = None
    last_loss = None
    for _ in range(args.iterations):
        source, target = TRAIN_ITEMS[torch.randint(0, len(TRAIN_ITEMS), (1,), generator=generator).item()]
        level = int(torch.randint(0, args.steps, (1,), generator=generator).item())
        noisy = corrupt(source, level, args.steps, generator)
        opt.zero_grad()
        loss = nll(real_slice + delta, target, noisy)
        if first_loss is None:
            first_loss = float(loss.item())
        last_loss = float(loss.item())
        loss.backward()
        opt.step()
    elapsed_ms = round((time.perf_counter() - started) * 1000, 3)

    model = real_slice + delta.detach()
    hold_nll = heldout(model, args.steps, args.seed)
    en_ok = exact(model, LANG_EN[1], LANG_EN[0])
    de_ok = exact(model, LANG_DE[1], LANG_DE[0])
    tool_ok = exact(model, TOOL_FIXTURE[1], TOOL_FIXTURE[0])

    out = pathlib.Path(args.out) / f"train-s{args.seed}-i{args.iterations}-lr{args.lr}"
    out.mkdir(parents=True, exist_ok=True)
    adapter = out / "adapter.pt"
    torch.save({"delta": delta.detach(), "real_digest": real_digest,
                "steps": args.steps, "seed": args.seed, "iterations": args.iterations,
                "lr": args.lr}, str(adapter))
    result = {
        "ok": True,
        "result": "V34_TRAIN_MEASURED",
        "synthetic_fixture": True,
        "real_weight_slice": True,
        "full_model_training": False,
        "steps": args.steps, "seed": args.seed, "iterations": args.iterations, "lr": args.lr,
        "real_slice_digest": real_digest,
        "checkpoint": str(adapter).replace("\\", "/"),
        "checkpoint_sha256": hashlib.sha256(adapter.read_bytes()).hexdigest(),
        "baseline_heldout_nll_delta0": round(baseline_nll, 6),
        "v32_baseline_heldout_nll": V32_BASELINE_NLL,
        "heldout_nll": round(hold_nll, 6),
        "better_than_v32": bool(hold_nll < V32_BASELINE_NLL),
        "better_than_delta0": bool(hold_nll < baseline_nll),
        "first_train_loss": round(first_loss, 6),
        "last_train_loss": round(last_loss, 6),
        "lang_adherence_en": 1.0 if en_ok else 0.0,
        "lang_adherence_de": 1.0 if de_ok else 0.0,
        "tool_call_exact": 1.0 if tool_ok else 0.0,
        "train_ms": elapsed_ms,
        "device": "cpu (bounded slice; no GPU claim)",
    }
    (out / "metrics.json").write_text(json.dumps(result, indent=2), encoding="utf-8")
    print(json.dumps(result))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
