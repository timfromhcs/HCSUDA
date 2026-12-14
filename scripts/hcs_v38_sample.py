#!/usr/bin/env python3
"""V38-001: full-model masked-diffusion sampling evaluation on DiffuQwen35.

Loads the consented dQwen backbone (CPU fp32), then for each fixture runs
greedy confidence-ordered iterative unmasking from all-MASK: every round,
fill the highest-confidence masked positions from the model logits.
Reports exact-match / token accuracy per step budget, plus a one-shot
(all-at-once) baseline. This is the backbone-level sampling measurement
the slice model in V36/V37 structurally could not provide.
"""

from __future__ import annotations

import argparse
import json
import pathlib
import time

import torch

MASK_ID = 248061


def sample(model, target, steps):
    seq = [MASK_ID] * len(target)
    fills = max(1, steps)
    per = max(1, (len(target) + fills - 1) // fills)
    with torch.no_grad():
        for _ in range(fills):
            ids = torch.tensor([seq], dtype=torch.long)
            logits = model(input_ids=ids).logits[0].float()
            probs = torch.softmax(logits, dim=-1)
            conf, tok = probs.max(dim=-1)
            masked = [i for i, x in enumerate(seq) if x == MASK_ID]
            if not masked:
                break
            masked.sort(key=lambda i: -float(conf[i].item()))
            for i in masked[:per]:
                seq[i] = int(tok[i].item())
    exact = 1.0 if seq == target else 0.0
    acc = sum(1 for a, b in zip(seq, target) if a == b) / len(target)
    return exact, acc, seq


def oneshot(model, target):
    seq = [MASK_ID] * len(target)
    with torch.no_grad():
        logits = model(input_ids=torch.tensor([seq])).logits[0].float()
        pred = logits.argmax(dim=-1).tolist()
    acc = sum(1 for a, b in zip(pred, target) if a == b) / len(target)
    return (1.0 if pred == target else 0.0), acc


def main() -> int:
    ap = argparse.ArgumentParser(description="V38 full-model diffusion sampling eval")
    ap.add_argument("--base-dir", default=r"D:\HCSUDA\models\dQwen3.5-0.8B-Base")
    ap.add_argument("--seq", type=int, default=16)
    ap.add_argument("--out", default="artifacts/v38/sampling.json")
    args = ap.parse_args()

    from transformers import AutoModel

    t0 = time.perf_counter()
    model = AutoModel.from_pretrained(
        args.base_dir, trust_remote_code=True, dtype=torch.float32,
        local_files_only=True, low_cpu_mem_usage=True)
    model.eval()
    load_sec = round(time.perf_counter() - t0, 2)

    fixtures = [
        [100, 101, 102, 103, 104, 105, 106, 107, 100, 101, 102, 103, 104, 105, 106, 107],
        [500, 501, 502, 503, 500, 501, 502, 503, 500, 501, 502, 503, 500, 501, 502, 503],
        [42, 42, 42, 7, 7, 7, 42, 42, 42, 7, 7, 7, 42, 42, 42, 7],
    ]
    fixtures = [f[: args.seq] for f in fixtures]

    rows = []
    for fx in fixtures:
        row = {"target": fx}
        oe, oa = oneshot(model, fx)
        row["oneshot"] = {"exact": oe, "token_acc": round(oa, 4)}
        for steps in (4, 8, 16):
            t1 = time.perf_counter()
            e, a, seq = sample(model, fx, steps)
            row[f"steps_{steps}"] = {
                "exact": e, "token_acc": round(a, 4),
                "sec": round(time.perf_counter() - t1, 2), "output": seq}
        rows.append(row)

    result = {
        "ok": True, "result": "V38_FULLMODEL_SAMPLING",
        "model": "DiffuQwen35 (consented dQwen3.5-0.8B-Base, CPU fp32)",
        "load_sec": load_sec, "mask_token_id": MASK_ID,
        "method": "greedy confidence-ordered unmasking from all-MASK",
        "rows": [{k: v for k, v in r.items() if k != "target"} | {"target_head": r["target"][:6]}
                 for r in rows],
        "note": "untrained backbone sampling probe; copy-pattern fixtures only",
    }
    out = pathlib.Path(args.out)
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps(result, indent=2), encoding="utf-8")
    print(json.dumps(result, indent=2)[:2000])
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
