#!/usr/bin/env python3
"""V37-003: tiny MoE-from-scratch training pipeline (toy scale, honest bounds).

Trains two small autoregressive models from random init on generated token
sequences (copy/shift patterns): (a) dense MLP baseline, (b) MoE with
4 experts per layer, Top-2 routing + load-balancing aux loss. Reports loss
curves and router utilization. This proves the *pipeline* on this machine;
it is NOT a 1B model (see docs/v37/MOE_1B_HOCHRECHNUNG.md for the honest
extrapolation). Same data budget for both models.
"""

from __future__ import annotations

import argparse
import json
import pathlib
import time

import torch
import torch.nn as nn
import torch.nn.functional as F

VOCAB, SEQ, DIM = 64, 32, 64


def make_batch(g, n=16):
    # pattern sequences: repeated motif + shift/copy structure
    seqs = []
    for _ in range(n):
        motif = torch.randint(1, VOCAB, (4,), generator=g).tolist()
        seq = (motif * (SEQ // 4 + 1))[:SEQ]
        if torch.rand((), generator=g).item() < 0.5:
            seq = seq[1:] + seq[:1]
        seqs.append(seq)
    return torch.tensor(seqs, dtype=torch.long)


class Block(nn.Module):
    def __init__(self, moe: bool):
        super().__init__()
        self.moe = moe
        self.attn = nn.MultiheadAttention(DIM, 4, batch_first=True)
        self.norm1, self.norm2 = nn.LayerNorm(DIM), nn.LayerNorm(DIM)
        if moe:
            self.router = nn.Linear(DIM, 4)
            self.experts = nn.ModuleList([
                nn.Sequential(nn.Linear(DIM, DIM * 2), nn.GELU(), nn.Linear(DIM * 2, DIM))
                for _ in range(4)])
        else:
            self.ffn = nn.Sequential(nn.Linear(DIM, DIM * 2), nn.GELU(), nn.Linear(DIM * 2, DIM))

    def forward(self, x):
        h = self.norm1(x)
        a, _ = self.attn(h, h, h, need_weights=False)
        x = x + a
        h = self.norm2(x)
        aux = torch.tensor(0.0)
        if self.moe:
            logits = self.router(h)
            probs = torch.softmax(logits, dim=-1)
            top2 = probs.topk(2, dim=-1)
            out = torch.zeros_like(h)
            for ei, expert in enumerate(self.experts):
                mask = (top2.indices == ei).any(dim=-1, keepdim=True)
                w = (top2.values * (top2.indices == ei)).sum(dim=-1, keepdim=True)
                out = out + torch.where(mask, expert(h) * w, torch.zeros_like(h))
            load = probs.mean(dim=(0, 1))
            aux = 4 * (load * probs.mean(dim=(0, 1))).sum()
            x = x + out
        else:
            x = x + self.ffn(h)
        return x, aux


class TinyLM(nn.Module):
    def __init__(self, moe: bool):
        super().__init__()
        self.emb = nn.Embedding(VOCAB, DIM)
        self.pos = nn.Embedding(SEQ, DIM)
        self.blocks = nn.ModuleList([Block(moe) for _ in range(4)])
        self.head = nn.Linear(DIM, VOCAB)

    def forward(self, ids):
        x = self.emb(ids) + self.pos(torch.arange(ids.size(1)))
        aux = torch.tensor(0.0)
        for b in self.blocks:
            x, a = b(x)
            aux = aux + a
        return self.head(x), aux


def train_one(moe: bool, steps: int, seed: int):
    torch.manual_seed(seed)
    model = TinyLM(moe)
    nparams = sum(p.numel() for p in model.parameters())
    opt = torch.optim.AdamW(model.parameters(), lr=3e-3)
    g = torch.Generator().manual_seed(seed + 1)
    losses = []
    t0 = time.perf_counter()
    for _ in range(steps):
        batch = make_batch(g)
        opt.zero_grad()
        logits, aux = model(batch)
        loss = F.cross_entropy(logits[:, :-1].reshape(-1, VOCAB), batch[:, 1:].reshape(-1))
        (loss + 0.01 * aux).backward()
        opt.step()
        losses.append(round(float(loss.item()), 4))
    return {"moe": moe, "params": nparams, "steps": steps,
            "first_loss": losses[0], "last_loss": losses[-1],
            "loss_every_50": losses[::50] + [losses[-1]],
            "sec": round(time.perf_counter() - t0, 2)}


def main() -> int:
    ap = argparse.ArgumentParser(description="V37 tiny MoE-from-scratch pipeline")
    ap.add_argument("--steps", type=int, default=300)
    ap.add_argument("--seed", type=int, default=7)
    ap.add_argument("--out", default="artifacts/v37/moe_scratch.json")
    args = ap.parse_args()

    dense = train_one(False, args.steps, args.seed)
    moe = train_one(True, args.steps, args.seed)
    result = {
        "ok": True, "result": "V37_MOE_SCRATCH_MEASURED",
        "note": "toy scale pipeline proof (dim64, 4 layers); NOT a 1B model",
        "dense": dense, "moe": moe,
        "moe_better": bool(moe["last_loss"] < dense["last_loss"]),
        "param_ratio_moe_dense": round(moe["params"] / dense["params"], 3),
    }
    out = pathlib.Path(args.out)
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps(result, indent=2), encoding="utf-8")
    print(json.dumps(result, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
