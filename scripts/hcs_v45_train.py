#!/usr/bin/env python3
"""V45-001: long slice run with cosine LR decay + periodic held-out eval (2000 iters).

Extends the V34 harness: larger generated fixture set, a teacher term
(KL toward the delta=0 base slice distribution, teacher = consented base
weights), and a true iterative sampling evaluation (all-MASK start,
confidence-ordered unmasking) measured before and after training.
Recipe pre-registered in docs/v36/TRAINING_RECIPE.md. Slice-only and
synthetic-fixture bound — not full-model training; labels say so.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import pathlib
import time

import torch
import torch.nn.functional as F
from safetensors import safe_open

VOCAB, MASK, DIM, SEQ = 33, 32, 32, 8


def make_items(n=24, seed=4242):
    g = torch.Generator().manual_seed(seed)
    items = []
    bases = [[1, 2, 3, 4, 5, 6, 7, 8], [20, 21, 20, 21, 20, 21, 20, 21],
             [22, 23, 22, 23, 22, 23, 22, 23], [24, 25, 24, 25, 24, 25, 24, 25],
             [1, 3, 5, 7, 2, 4, 6, 8], [8, 7, 6, 5, 4, 3, 2, 1]]
    for i in range(n):
        src = bases[i % len(bases)]
        shift = int(torch.randint(0, 3, (1,), generator=g).item())
        tgt = [((t - 1 + shift) % 25) + 1 if i % 3 == 2 else t for t in src]
        items.append((list(src), tgt))
    return items


HOLD_ITEMS = [
    ([2, 4, 6, 8, 1, 3, 5, 7], [2, 4, 6, 8, 1, 3, 5, 7]),
    ([20, 21, 22, 23, 24, 25, 1, 2], [10, 11, 12, 13, 14, 15, 1, 2]),
]


def load_slice(base_dir):
    path = base_dir / "model.safetensors"
    if not path.is_file():
        raise FileNotFoundError("WEIGHTS_NOT_AVAILABLE: " + str(path))
    with safe_open(str(path), framework="pt", device="cpu") as h:
        slab = h.get_slice("model.embed_tokens.weight")[:DIM, :DIM]
        base = torch.tensor(slab, dtype=torch.float32)
    t = torch.cat([base, torch.zeros(1, DIM)], dim=0)
    return t, hashlib.sha256(json.dumps(t.flatten().tolist()).encode()).hexdigest()


def corrupt(src, level, steps, g):
    p = 0.15 + 0.65 * (level / max(1, steps - 1))
    return [MASK if torch.rand((), generator=g).item() < p else x for x in src]


def logits(model, tokens):
    onehot = F.one_hot(torch.tensor(tokens), num_classes=VOCAB).float()
    return onehot @ model


def heldout_nll(model, steps, seed):
    g = torch.Generator().manual_seed(seed + 777)
    vals = [float(F.cross_entropy(logits(model, corrupt(s, steps // 2, steps, g)),
                                   torch.tensor(t)).item()) for s, t in HOLD_ITEMS]
    return sum(vals) / len(vals)


def sample_greedy(model, steps):
    """All-MASK start; repeatedly fill the highest-confidence position."""
    with torch.no_grad():
        seq = [MASK] * SEQ
        fills = max(1, steps // 8)
        per = max(1, SEQ // fills)
        for _ in range(fills):
            lg = logits(model, seq)
            probs = torch.softmax(lg, dim=-1)
            conf, tok = probs.max(dim=-1)
            masked = [i for i, x in enumerate(seq) if x == MASK]
            masked.sort(key=lambda i: -float(conf[i].item()))
            for i in masked[:per]:
                seq[i] = int(tok[i].item())
        return seq


def sampling_exact(model, steps, items):
    hits = 0
    for src, tgt in items:
        out = sample_greedy(model, steps)
        hits += 1 if out == tgt else 0
    return hits / len(items)


def main() -> int:
    ap = argparse.ArgumentParser(description="V36 sampling training")
    ap.add_argument("--steps", type=int, default=64)
    ap.add_argument("--seed", type=int, default=9501)
    ap.add_argument("--iterations", type=int, default=480)
    ap.add_argument("--lr", type=float, default=0.4)
    ap.add_argument("--teacher-weight", type=float, default=0.25)
    ap.add_argument("--fixture-set", choices=("v36", "v34"), default="v36")
    ap.add_argument("--teacher-fixtures", default="")
    ap.add_argument("--init-adapter", default="")
    ap.add_argument("--base-dir", default=r"D:\HCSUDA\models\dQwen3.5-0.8B-Base")
    ap.add_argument("--out", default=r"D:\HCSUDA\artifacts\v45")
    args = ap.parse_args()

    if args.fixture_set == "v34":
        train_items = [
            ([1, 2, 3, 4, 5, 6, 7, 8], [1, 2, 3, 4, 5, 6, 7, 8]),
            ([8, 7, 6, 5, 4, 3, 2, 1], [8, 7, 6, 5, 4, 3, 2, 1]),
            ([1, 3, 5, 7, 2, 4, 6, 8], [1, 3, 5, 7, 2, 4, 6, 8]),
            ([20, 21, 20, 21, 20, 21, 20, 21], [10, 11, 10, 11, 10, 11, 10, 11]),
            ([22, 23, 22, 23, 22, 23, 22, 23], [12, 13, 12, 13, 12, 13, 12, 13]),
            ([24, 25, 24, 25, 24, 25, 24, 25], [14, 15, 14, 15, 14, 15, 14, 15]),
        ]
    else:
        train_items = make_items()
    if args.teacher_fixtures:
        data = json.loads(pathlib.Path(args.teacher_fixtures).read_text(encoding="utf-8"))
        train_items = [(it["src"], it["tgt"]) for it in data["items"]]
    base_slice, digest = load_slice(pathlib.Path(args.base_dir))
    if args.init_adapter:
        saved = torch.load(args.init_adapter, weights_only=False)
        base_slice = base_slice + saved["delta"].detach()
        print("init from adapter", args.init_adapter)
    base_nll = heldout_nll(base_slice, args.steps, args.seed)
    base_sampling = {s: sampling_exact(base_slice, s, HOLD_ITEMS + train_items[:6])
                     for s in (8, 16, 32, 64)}

    g = torch.Generator().manual_seed(args.seed)
    torch.manual_seed(args.seed)
    delta = torch.zeros_like(base_slice, requires_grad=True)
    opt = torch.optim.SGD([delta], lr=args.lr)
    sched = torch.optim.lr_scheduler.CosineAnnealingLR(opt, T_max=args.iterations, eta_min=0.02)
    curve = []
    started = time.perf_counter()
    for it in range(args.iterations):
        src, tgt = train_items[torch.randint(0, len(train_items), (1,), generator=g).item()]
        level = int(torch.randint(0, args.steps, (1,), generator=g).item())
        noisy = corrupt(src, level, args.steps, g)
        opt.zero_grad()
        student = logits(base_slice + delta, noisy)
        loss = F.cross_entropy(student, torch.tensor(tgt))
        if args.teacher_weight > 0 and it % 2 == 1:
            with torch.no_grad():
                teacher = torch.softmax(logits(base_slice, noisy), dim=-1)
            loss = loss + args.teacher_weight * F.kl_div(
                F.log_softmax(student, dim=-1), teacher, reduction="batchmean")
        loss.backward()
        opt.step()
        sched.step()
        if (it + 1) % 250 == 0:
            hl = heldout_nll(base_slice + delta.detach(), args.steps, args.seed)
            curve.append({"iter": it + 1, "heldout_nll": round(hl, 6), "lr": round(float(sched.get_last_lr()[0]), 5)})
            print(f"iter {it+1} heldout {hl:.6f} lr {sched.get_last_lr()[0]:.5f}", flush=True)
    elapsed = round((time.perf_counter() - started) * 1000, 3)

    model = base_slice + delta.detach()
    after_nll = heldout_nll(model, args.steps, args.seed)
    after_sampling = {s: sampling_exact(model, s, HOLD_ITEMS + train_items[:6])
                      for s in (8, 16, 32, 64)}

    out = pathlib.Path(args.out) / f"v45cos-s{args.seed}-i{args.iterations}-tw{args.teacher_weight}"
    out.mkdir(parents=True, exist_ok=True)
    adapter = out / "adapter.pt"
    torch.save({"delta": delta.detach(), "real_digest": digest, "steps": args.steps,
                "seed": args.seed, "iterations": args.iterations, "lr": args.lr,
                "teacher_weight": args.teacher_weight}, str(adapter))
    result = {
        "ok": True, "result": "V45_TRAIN_MEASURED",
        "synthetic_fixture": True, "real_weight_slice": True, "full_model_training": False,
        "steps": args.steps, "seed": args.seed, "iterations": args.iterations, "lr": args.lr,
        "teacher_weight": args.teacher_weight,
        "real_slice_digest": digest,
        "checkpoint": str(adapter).replace("\\", "/"),
        "checkpoint_sha256": hashlib.sha256(adapter.read_bytes()).hexdigest(),
        "baseline_heldout_nll": round(base_nll, 6),
        "heldout_nll": round(after_nll, 6),
        "v34_heldout_nll": 1.52357, "v36_best_heldout_nll": 1.128787, "meets_v36_best": bool(after_nll <= 1.128787),
        "meets_v34_nll": bool(after_nll <= 1.52357),
        "sampling_exact_before": base_sampling,
        "sampling_exact_after": after_sampling,
        "sampling_improved_64": bool(after_sampling[64] > base_sampling[64]),
        "train_ms": elapsed,
        "curve": curve, "schedule": "cosine 0.4->0.02", "device": "cpu (bounded slice)",
    }
    (out / "metrics.json").write_text(json.dumps(result, indent=2), encoding="utf-8")
    print(json.dumps(result))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
