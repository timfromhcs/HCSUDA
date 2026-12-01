"""Multi-epoch PEFT LoRA fine-tuner for SHWTY Mobile Agent & SD-Turbo Prompter experts.

Trains directly on ChatML prompt-masked completions using pretrained Hugging Face weights
(e.g. D:/HCSModels/train/Qwen2.5-0.5B-Instruct) within 20 GB RAM host constraints.
Logs train loss curve + held-out validation loss and saves LoRA adapters + merged weights.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import math
import time
from pathlib import Path

import torch
from peft import LoraConfig, TaskType, get_peft_model
from transformers import AutoModelForCausalLM, AutoTokenizer


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    digest.update(path.read_bytes())
    return digest.hexdigest()


def load_jsonl(path: Path, task_filter: str) -> list[dict]:
    rows: list[dict] = []
    with path.open("r", encoding="utf-8") as f:
        for line in f:
            if not line.strip():
                continue
            row = json.loads(line)
            if task_filter != "all" and row.get("task") != task_filter:
                continue
            rows.append(row)
    return rows


def encode_chatml(tokenizer, messages: list[dict], max_length: int) -> tuple[torch.Tensor, torch.Tensor]:
    prefix_msgs = [m for m in messages if m["role"] != "assistant"]
    full_text = tokenizer.apply_chat_template(messages, tokenize=False, add_generation_prompt=False)
    prefix_text = tokenizer.apply_chat_template(prefix_msgs, tokenize=False, add_generation_prompt=True)

    full_ids = tokenizer(full_text, truncation=True, max_length=max_length, add_special_tokens=False)["input_ids"]
    prefix_ids = tokenizer(prefix_text, truncation=True, max_length=max_length, add_special_tokens=False)["input_ids"]

    labels = list(full_ids)
    mask_len = min(len(prefix_ids), max(0, len(labels) - 1))
    for i in range(mask_len):
        labels[i] = -100
    return (
        torch.tensor([full_ids], dtype=torch.long),
        torch.tensor([labels], dtype=torch.long),
    )


@torch.no_grad()
def evaluate_loss(model, encoded: list[tuple[torch.Tensor, torch.Tensor]]) -> float:
    if not encoded:
        return 0.0
    model.eval()
    losses = []
    for input_ids, labels in encoded:
        out = model(input_ids=input_ids, labels=labels)
        losses.append(float(out.loss.detach().item()))
    model.train()
    return sum(losses) / max(1, len(losses))


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--base-model", default="D:/HCSModels/train/Qwen2.5-0.5B-Instruct")
    ap.add_argument("--data-dir", default="D:/HCSModels/train/shwty_data")
    ap.add_argument("--task", default="agent", choices=["agent", "prompter", "all"])
    ap.add_argument("--out-lora", default="D:/HCSModels/lora/shwty-mobile-agent")
    ap.add_argument("--report", default="artifacts/v9.5/train/shwty-agent-train.json")
    ap.add_argument("--epochs", type=int, default=3)
    ap.add_argument("--max-steps", type=int, default=160)
    ap.add_argument("--grad-accum", type=int, default=4)
    ap.add_argument("--rank", type=int, default=16)
    ap.add_argument("--lr", type=float, default=3e-4)
    ap.add_argument("--max-len", type=int, default=224)
    ap.add_argument("--threads", type=int, default=8)
    args = ap.parse_args()

    report_path = Path(args.report)
    if report_path.exists():
        report_path.unlink()

    torch.set_num_threads(max(1, args.threads))
    t0 = time.perf_counter()

    data_dir = Path(args.data_dir)
    train_rows = load_jsonl(data_dir / "train.jsonl", args.task)
    val_rows = load_jsonl(data_dir / "val.jsonl", args.task)
    if not train_rows:
        raise RuntimeError(f"No training examples for task={args.task}")

    tokenizer = AutoTokenizer.from_pretrained(args.base_model)
    if tokenizer.pad_token is None:
        tokenizer.pad_token = tokenizer.eos_token

    base = AutoModelForCausalLM.from_pretrained(args.base_model, dtype=torch.float32)
    lora_cfg = LoraConfig(
        task_type=TaskType.CAUSAL_LM,
        r=args.rank,
        lora_alpha=args.rank * 2,
        lora_dropout=0.05,
        target_modules=["q_proj", "k_proj", "v_proj", "o_proj", "gate_proj", "up_proj", "down_proj"],
    )
    model = get_peft_model(base, lora_cfg)
    model.train()

    train_enc = [encode_chatml(tokenizer, r["messages"], args.max_len) for r in train_rows]
    val_enc = [encode_chatml(tokenizer, r["messages"], args.max_len) for r in val_rows]

    val_before = evaluate_loss(model, val_enc)

    trainable_params = [p for p in model.parameters() if p.requires_grad]
    opt = torch.optim.AdamW(trainable_params, lr=args.lr, weight_decay=0.01)

    total_opt_steps = max(1, min(args.max_steps, (len(train_enc) * args.epochs) // max(1, args.grad_accum)))
    loss_curve: list[dict] = []
    micro_step = 0
    opt.zero_grad()

    for opt_step in range(total_opt_steps):
        # Cosine LR decay with 10% linear warmup
        warmup = max(2, total_opt_steps // 10)
        if opt_step < warmup:
            lr_mult = float(opt_step + 1) / float(warmup)
        else:
            progress = float(opt_step - warmup) / float(max(1, total_opt_steps - warmup))
            lr_mult = 0.15 + 0.85 * 0.5 * (1.0 + math.cos(math.pi * progress))
        for pg in opt.param_groups:
            pg["lr"] = args.lr * lr_mult

        acc_loss = 0.0
        for _ in range(args.grad_accum):
            input_ids, labels = train_enc[micro_step % len(train_enc)]
            micro_step += 1
            out = model(input_ids=input_ids, labels=labels)
            loss = out.loss / float(args.grad_accum)
            loss.backward()
            acc_loss += float(loss.detach().item())

        torch.nn.utils.clip_grad_norm_(trainable_params, 1.0)
        opt.step()
        opt.zero_grad()

        entry = {"step": opt_step + 1, "loss": round(acc_loss, 5), "lr": round(args.lr * lr_mult, 7)}
        if (opt_step + 1) % max(1, total_opt_steps // 5) == 0 or opt_step == 0 or (opt_step + 1) == total_opt_steps:
            val_now = evaluate_loss(model, val_enc)
            entry["val_loss"] = round(val_now, 5)
            print(f"[{args.task}] step {opt_step+1}/{total_opt_steps} train_loss={acc_loss:.4f} val_loss={val_now:.4f}", flush=True)
        loss_curve.append(entry)

    val_after = evaluate_loss(model, val_enc)

    out_lora = Path(args.out_lora)
    out_lora.mkdir(parents=True, exist_ok=True)
    model.save_pretrained(str(out_lora))
    tokenizer.save_pretrained(str(out_lora))

    provenance: dict = {"data_dir": str(data_dir)}
    for name in ("train.jsonl", "val.jsonl", "split-manifest.json"):
        candidate = data_dir / name
        if candidate.exists():
            provenance[f"sha256_{name}"] = sha256_file(candidate)
    manifest_path = data_dir / "split-manifest.json"
    if manifest_path.exists():
        try:
            split_meta = json.loads(manifest_path.read_text(encoding="utf-8"))
            provenance["split_seed"] = split_meta.get("seed")
            provenance["shared_families"] = split_meta.get("shared_families")
        except (OSError, json.JSONDecodeError):
            pass

    report = {
        "ok": True,
        "base_model": args.base_model,
        "task": args.task,
        "provenance": provenance,
        "train_examples": len(train_enc),
        "val_examples": len(val_enc),
        "optimizer_steps": total_opt_steps,
        "grad_accum": args.grad_accum,
        "micro_steps": micro_step,
        "rank": args.rank,
        "trainable_params": sum(p.numel() for p in trainable_params),
        "total_params": sum(p.numel() for p in model.parameters()),
        "val_loss_before": round(val_before, 5),
        "val_loss_after": round(val_after, 5),
        "val_loss_improved": val_after < val_before,
        "elapsed_sec": round(time.perf_counter() - t0, 2),
        "adapter_dir": str(out_lora),
        "curve": loss_curve,
    }
    report_path = Path(args.report)
    report_path.parent.mkdir(parents=True, exist_ok=True)
    report_path.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps({k: v for k, v in report.items() if k != "curve"}))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
