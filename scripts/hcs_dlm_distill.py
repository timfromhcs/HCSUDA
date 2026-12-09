import argparse
import hashlib
import json
import os
import sys

import torch
from peft import LoraConfig, get_peft_model
from transformers import AutoModelForImageTextToText, AutoTokenizer

BASE = r"D:\HCSUDA\models\Qwen3.5-0.8B-Base"
CACHE = r"D:\HCSUDA\models\dlm_runs\teacher_logits.jsonl"
RUN = r"D:\HCSUDA\models\dlm_runs\distill_baseline"
TARGETS = [
    f"model.language_model.layers.{i}.self_attn.{proj}"
    for i in range(3, 24, 4)
    for proj in ("q_proj", "v_proj")
]


def load_records():
    records = []
    with open(CACHE, "r", encoding="utf-8") as handle:
        for line in handle:
            if line.strip():
                item = json.loads(line)
                if item.get("mode") == "cpu_logits_topk":
                    records.append(item)
    if not records:
        raise ValueError("NO_TEACHER_RECORDS")
    return records


def directory_digest(path):
    h = hashlib.sha256()
    for root, dirs, files in os.walk(path):
        for name in sorted(files):
            full = os.path.join(root, name)
            h.update(os.path.relpath(full, path).encode("utf-8"))
            with open(full, "rb") as handle:
                h.update(handle.read())
    return h.hexdigest()


def evaluate(model, tokenizer, records):
    total = 0.0
    lengths = []
    with torch.no_grad():
        for record in records:
            ids = tokenizer(record["prompt"], add_special_tokens=False, return_tensors="pt")
            input_ids = ids["input_ids"]
            lengths.append(int(input_ids.shape[1]))
            logits = model(input_ids=input_ids, use_cache=False).logits[0, -1].float()
            top = record["top_logprobs"]
            teacher_ids = torch.tensor([item["id"] for item in top], dtype=torch.long)
            teacher = torch.tensor([item["logprob"] for item in top], dtype=torch.float32)
            target = torch.softmax(teacher, dim=0)
            student = torch.log_softmax(logits[teacher_ids], dim=0)
            total += float(-(target * student).sum())
    return total / len(records), lengths


def run():
    os.environ.setdefault("HF_HUB_OFFLINE", "1")
    os.environ.setdefault("TRANSFORMERS_OFFLINE", "1")
    records = load_records()
    tokenizer = AutoTokenizer.from_pretrained(BASE, local_files_only=True)
    base = AutoModelForImageTextToText.from_pretrained(
        BASE, local_files_only=True, dtype=torch.bfloat16, low_cpu_mem_usage=True
    )
    config = LoraConfig(
        r=8,
        lora_alpha=16,
        lora_dropout=0.0,
        bias="none",
        task_type="CAUSAL_LM",
        target_modules=TARGETS,
    )
    model = get_peft_model(base, config)
    model.train()
    params = [p for n, p in model.named_parameters() if "lora_" in n and p.requires_grad]
    optimizer = torch.optim.AdamW(params, lr=1e-3)
    before, lengths = evaluate(model, tokenizer, records)
    losses = []
    finite = True
    for record in records:
        ids = tokenizer(record["prompt"], add_special_tokens=False, return_tensors="pt")
        logits = model(input_ids=ids["input_ids"], use_cache=False).logits[0, -1].float()
        top = record["top_logprobs"]
        teacher_ids = torch.tensor([item["id"] for item in top], dtype=torch.long)
        teacher = torch.tensor([item["logprob"] for item in top], dtype=torch.float32)
        target = torch.softmax(teacher, dim=0)
        student = torch.log_softmax(logits[teacher_ids], dim=0)
        loss = -(target * student).sum()
        optimizer.zero_grad(set_to_none=True)
        loss.backward()
        grads = [p.grad for p in params if p.grad is not None]
        finite = finite and bool(grads) and all(bool(torch.isfinite(g).all()) for g in grads)
        optimizer.step()
        losses.append(float(loss.detach()))
    after, _ = evaluate(model, tokenizer, records)
    tmp = RUN + ".tmp"
    if os.path.isdir(tmp):
        import shutil

        shutil.rmtree(tmp)
    os.makedirs(tmp, exist_ok=True)
    model.save_pretrained(tmp)
    import shutil

    if os.path.isdir(RUN):
        shutil.rmtree(RUN)
    os.rename(tmp, RUN)
    result = {
        "ok": bool(finite and after < before),
        "teacher_label": "Qwen3.5-9B-Abliterated Q4_K_M, llama.cpp b13099 CPU top-20 logprobs",
        "distillation": "top-k distribution matching, not full-vocab OPD",
        "records": len(records),
        "prompt_token_lengths": lengths,
        "teacher_tokens_evaluated": [r["tokens_evaluated"] for r in records],
        "kl_before": before,
        "kl_after": after,
        "step_losses": losses,
        "all_gradients_finite": finite,
        "checkpoint_sha256": directory_digest(RUN),
    }
    print(json.dumps(result, indent=2))
    return 0 if result["ok"] else 1


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("command", choices=["baseline"])
    args = parser.parse_args()
    return run() if args.command == "baseline" else 2


if __name__ == "__main__":
    sys.exit(main())
