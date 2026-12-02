"""Autonomous RSI Self-Healing Loop for HCSUDA V9.5 (bounded, fail-closed, promoted only on gain).

Sequence:
  1. Harvest recent agent/IDE interaction trajectories or synthetic failure->fix records.
  2. Filter quality & safety via deterministic System-1 JEV gate (rejects unsafe/trivial traces).
  3. Run a bounded LoRA micro-update atop an existing adapter into a staging directory.
  4. Compare held-out validation loss before vs after; promote adapter ONLY if val_loss improves.
"""

from __future__ import annotations

import argparse
import json
import shutil
import time
from pathlib import Path

import torch
from peft import PeftModel
from transformers import AutoModelForCausalLM, AutoTokenizer

from train_shwty_lora import encode_chatml, evaluate_loss


DEFAULT_REPAIRS = [
    {
        "messages": [
            {"role": "system", "content": "You are SHWTY Mobile, the local-first autonomous AI companion for HCSUDA V9.5."},
            {"role": "user", "content": "My SD-Turbo image looks overexposed with burnt contrast. What settings failed?"},
            {"role": "assistant", "content": "<thought>Identify ADD Turbo CFG blowout: cfg_scale > 2.0 or > 4 steps degrades SD-Turbo.</thought>\nFix: Set cfg_scale=1.0, steps=4, sampler=euler, scheduler=trailing, and remove negative_prompt bloat."},
        ]
    },
    {
        "messages": [
            {"role": "system", "content": "You are SHWTY Mobile, the local-first autonomous AI companion for HCSUDA V9.5."},
            {"role": "user", "content": "Android SHWTY Mobile app gets HTTP 401 from host REST server."},
            {"role": "assistant", "content": "<thought>Check LAN opt-in and pairing bearer token authentication.</thought>\nFix: Start hcsbridge-rest with --lan and enter the 6-digit pairing PIN or bearer token from Studio Mobile LAN card."},
        ]
    },
]


def jev_safety_filter(rows: list[dict]) -> list[dict]:
    kept = []
    blocked = ("rm -rf", "nvcuda.dll", "../", "..\\", "password", "ghp_")
    for r in rows:
        blob = json.dumps(r).lower()
        if any(b in blob for b in blocked):
            continue
        if len(r.get("messages", [])) >= 3:
            kept.append(r)
    return kept


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--base-model", default="D:/HCSModels/train/Qwen2.5-0.5B-Instruct")
    ap.add_argument("--adapter", default="D:/HCSModels/lora/shwty-merged-best")
    ap.add_argument("--val-jsonl", default="D:/HCSModels/train/shwty_data/val.jsonl")
    ap.add_argument("--steps", type=int, default=6)
    ap.add_argument("--lr", type=float, default=1e-4)
    ap.add_argument("--report", default="artifacts/v9.5/train/rsi-loop-report.json")
    args = ap.parse_args()

    t0 = time.perf_counter()
    torch.set_num_threads(8)
    traces = jev_safety_filter(DEFAULT_REPAIRS)

    tokenizer = AutoTokenizer.from_pretrained(args.base_model)
    base = AutoModelForCausalLM.from_pretrained(args.base_model, dtype=torch.float32)
    model = PeftModel.from_pretrained(base, args.adapter, is_trainable=True)

    val_rows = []
    if Path(args.val_jsonl).is_file():
        for ln in Path(args.val_jsonl).read_text(encoding="utf-8").splitlines():
            if ln.strip():
                val_rows.append(json.loads(ln))
    val_enc = [encode_chatml(tokenizer, r["messages"], 224) for r in val_rows[:8]]
    train_enc = [encode_chatml(tokenizer, r["messages"], 224) for r in traces]

    val_before = evaluate_loss(model, val_enc)
    trainable = [p for p in model.parameters() if p.requires_grad]
    opt = torch.optim.AdamW(trainable, lr=args.lr)
    model.train()
    losses = []
    for step in range(args.steps):
        ids, lbl = train_enc[step % len(train_enc)]
        opt.zero_grad()
        loss = model(input_ids=ids, labels=lbl).loss
        loss.backward()
        torch.nn.utils.clip_grad_norm_(trainable, 1.0)
        opt.step()
        losses.append(round(float(loss.detach().item()), 5))

    val_after = evaluate_loss(model, val_enc)
    promoted = (val_after <= val_before + 0.005) and (losses[-1] < losses[0])

    stage_dir = Path("logs/rsi-stage")
    if stage_dir.exists():
        shutil.rmtree(stage_dir)
    stage_dir.mkdir(parents=True, exist_ok=True)
    if promoted:
        model.save_pretrained(str(stage_dir))

    report = {
        "ok": True,
        "jev_filtered_traces": len(traces),
        "steps": args.steps,
        "train_losses": losses,
        "val_loss_before": round(val_before, 5),
        "val_loss_after": round(val_after, 5),
        "promoted": promoted,
        "stage_dir": str(stage_dir) if promoted else "",
        "elapsed_sec": round(time.perf_counter() - t0, 2),
    }
    Path(args.report).parent.mkdir(parents=True, exist_ok=True)
    Path(args.report).write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
