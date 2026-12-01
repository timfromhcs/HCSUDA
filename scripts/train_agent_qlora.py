"""Run a real local PEFT LoRA fine-tuning pass on the synthetic HCSUDA agentic dataset."""

from __future__ import annotations

import argparse
import json
import time
from pathlib import Path

import torch
from peft import LoraConfig, TaskType, get_peft_model
from transformers import AutoModelForCausalLM, AutoTokenizer


def load_texts(dataset_path: Path, limit: int) -> list[str]:
    texts = []
    with dataset_path.open("r", encoding="utf-8") as f:
        for line in f:
            if not line.strip():
                continue
            row = json.loads(line)
            msgs = row.get("messages", [])
            text = "\n".join(f"{m['role']}: {m['content']}" for m in msgs)
            texts.append(text)
            if len(texts) >= limit:
                break
    return texts


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--model", default="models/train")
    ap.add_argument("--dataset", default="logs/hcsuda_agent_dataset.jsonl")
    ap.add_argument("--out", default="logs/hcsuda-agent-lora-peft")
    ap.add_argument("--steps", type=int, default=24)
    ap.add_argument("--rank", type=int, default=8)
    ap.add_argument("--lr", type=float, default=2e-4)
    args = ap.parse_args()

    t0 = time.perf_counter()
    tokenizer = AutoTokenizer.from_pretrained(args.model)
    if tokenizer.pad_token is None:
        tokenizer.pad_token = tokenizer.eos_token

    base = AutoModelForCausalLM.from_pretrained(args.model, dtype=torch.float32)
    lora_cfg = LoraConfig(
        task_type=TaskType.CAUSAL_LM,
        r=args.rank,
        lora_alpha=args.rank * 2,
        lora_dropout=0.05,
        target_modules=["q_proj", "v_proj"],
    )
    model = get_peft_model(base, lora_cfg)
    model.train()

    texts = load_texts(Path(args.dataset), max(args.steps, 16))
    opt = torch.optim.AdamW(model.parameters(), lr=args.lr)

    losses: list[float] = []
    for step in range(args.steps):
        sample = texts[step % len(texts)]
        enc = tokenizer(sample, return_tensors="pt", truncation=True, max_length=160)
        opt.zero_grad()
        out = model(**enc, labels=enc["input_ids"])
        loss = out.loss
        loss.backward()
        opt.step()
        losses.append(float(loss.detach().item()))

    out_dir = Path(args.out)
    out_dir.mkdir(parents=True, exist_ok=True)
    model.save_pretrained(str(out_dir))
    tokenizer.save_pretrained(str(out_dir))

    elapsed_ms = (time.perf_counter() - t0) * 1000.0
    trainable = sum(p.numel() for p in model.parameters() if p.requires_grad)
    total = sum(p.numel() for p in model.parameters())
    print(json.dumps({
        "ok": True,
        "model": args.model,
        "dataset_examples_used": len(texts),
        "steps": args.steps,
        "rank": args.rank,
        "trainable_params": trainable,
        "total_params": total,
        "initial_loss": round(losses[0], 6),
        "final_loss": round(losses[-1], 6),
        "min_loss": round(min(losses), 6),
        "elapsed_ms": round(elapsed_ms, 2),
        "adapter_dir": str(out_dir),
    }))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
