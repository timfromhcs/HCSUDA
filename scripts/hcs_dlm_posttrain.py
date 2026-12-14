import argparse
import hashlib
import json
import os
import shutil
import sys

import torch
from peft import LoraConfig, PeftModel, get_peft_model
from transformers import AutoModelForImageTextToText

# V37-002: prefer an explicit env base; fall back to whichever consented
# 0.8B weights actually exist on disk (fail closed in run() if neither).
BASE = os.environ.get(
    "HCSUDA_DLM_BASE",
    r"D:\HCSUDA\models\dQwen3.5-0.8B-Base"
    if os.path.isdir(r"D:\HCSUDA\models\dQwen3.5-0.8B-Base")
    else r"D:\HCSUDA\models\Qwen3.5-0.8B-Base",
)
RUN = r"D:\HCSUDA\models\dlm_runs\posttrain"
MASK_ID = 248200
SEQ = 32
STEPS = 4
LR = 1e-3
TARGETS = [
    f"model.language_model.layers.{i}.self_attn.{proj}"
    for i in range(3, 24, 4)
    for proj in ("q_proj", "v_proj")
]


def make_examples(count, seed):
    generator = torch.Generator().manual_seed(seed)
    examples = []
    for _ in range(count):
        first = int(torch.randint(100, 900, (1,), generator=generator).item())
        ids = [first]
        for _ in range(SEQ - 1):
            ids.append(100 + ((ids[-1] - 100 + 3) % 800))
        examples.append(torch.tensor(ids, dtype=torch.long).unsqueeze(0))
    return examples


def split_digest(examples):
    h = hashlib.sha256()
    for item in examples:
        h.update(item.numpy().tobytes())
    return h.hexdigest()


def mask_positions(seq_len, probability):
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    from hcs_dlm_reference import corruption_mask

    return [i for i, m in enumerate(corruption_mask(seq_len, probability, 1)) if m]


def masked_batch(clean, positions):
    noisy = clean.clone()
    for index in positions:
        noisy[0, index] = MASK_ID
    return noisy


def loss_for(model, clean, positions):
    noisy = masked_batch(clean, positions)
    logits = model(input_ids=noisy, use_cache=False).logits[0, :-1]
    targets = clean[0, 1:]
    idx = torch.tensor([i - 1 for i in positions if 0 < i < SEQ], dtype=torch.long)
    return torch.nn.functional.cross_entropy(logits[idx].float(), targets[idx])


def eval_loss(model, examples, positions):
    total = 0.0
    with torch.no_grad():
        for clean in examples:
            total += float(loss_for(model, clean, positions))
    return total / len(examples)


def directory_digest(path):
    h = hashlib.sha256()
    for root, dirs, files in os.walk(path):
        for name in sorted(files):
            full = os.path.join(root, name)
            h.update(os.path.relpath(full, path).encode("utf-8"))
            with open(full, "rb") as handle:
                h.update(handle.read())
    return h.hexdigest()


def run():
    os.environ.setdefault("HF_HUB_OFFLINE", "1")
    os.environ.setdefault("TRANSFORMERS_OFFLINE", "1")
    positions = mask_positions(SEQ, 0.35)
    train = make_examples(8, 11)
    heldout = make_examples(4, 99)
    try:
        base = AutoModelForImageTextToText.from_pretrained(
            BASE, local_files_only=True, dtype=torch.float32, low_cpu_mem_usage=True,
            trust_remote_code=True,
        )
        targets = TARGETS
    except Exception:
        # V37-002: custom-arch fallbacks (e.g. DiffuQwen35) load via AutoModel.
        from transformers import AutoModel

        base = AutoModel.from_pretrained(
            BASE, local_files_only=True, dtype=torch.float32, low_cpu_mem_usage=True,
            trust_remote_code=True,
        )
        targets = ["q_proj", "v_proj"]
    config = LoraConfig(
        r=8,
        lora_alpha=16,
        lora_dropout=0.0,
        bias="none",
        task_type="CAUSAL_LM",
        target_modules=targets,
    )
    model = get_peft_model(base, config)
    model.train()
    params = [p for n, p in model.named_parameters() if "lora_" in n and p.requires_grad]
    optimizer = torch.optim.AdamW(params, lr=LR)
    before = eval_loss(model, heldout, positions)
    losses = []
    finite = True
    for step in range(STEPS):
        clean = train[step % len(train)]
        loss = loss_for(model, clean, positions)
        optimizer.zero_grad(set_to_none=True)
        loss.backward()
        grads = [p.grad for p in params if p.grad is not None]
        finite = finite and bool(grads) and all(bool(torch.isfinite(g).all()) for g in grads)
        optimizer.step()
        losses.append(float(loss.detach()))
    after = eval_loss(model, heldout, positions)
    tmp = RUN + ".tmp"
    if os.path.isdir(tmp):
        shutil.rmtree(tmp)
    os.makedirs(tmp, exist_ok=True)
    model.save_pretrained(tmp)
    if os.path.isdir(RUN):
        shutil.rmtree(RUN)
    os.rename(tmp, RUN)
    digest = directory_digest(RUN)
    try:
        base2 = AutoModelForImageTextToText.from_pretrained(
            BASE, local_files_only=True, dtype=torch.float32, low_cpu_mem_usage=True,
            trust_remote_code=True,
        )
    except Exception:
        from transformers import AutoModel

        base2 = AutoModel.from_pretrained(
            BASE, local_files_only=True, dtype=torch.float32, low_cpu_mem_usage=True,
            trust_remote_code=True,
        )
    reloaded = PeftModel.from_pretrained(base2, RUN)
    reloaded.eval()
    reload_after = eval_loss(reloaded, heldout, positions)
    ok = bool(
        finite
        and all(torch.isfinite(torch.tensor(v)) for v in losses)
        and after < before
        and abs(reload_after - after) < 1e-4
    )
    result = {
        "ok": ok,
        "fixture": "deterministic increment-by-3 token rule, synthetic only",
        "train_fingerprint": split_digest(train),
        "heldout_fingerprint": split_digest(heldout),
        "target_modules": len(TARGETS),
        "trainable_parameters": sum(p.numel() for p in params),
        "steps": STEPS,
        "sequence_length": SEQ,
        "masked_positions": len(positions),
        "losses_first_last": [losses[0], losses[-1]],
        "heldout_nll_before": before,
        "heldout_nll_after": after,
        "heldout_nll_reloaded": reload_after,
        "all_gradients_finite": finite,
        "checkpoint_sha256": digest,
        "checkpoint_path": RUN,
    }
    print(json.dumps(result, indent=2))
    return 0 if ok else 1


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("command", choices=["posttrain"])
    args = parser.parse_args()
    return run() if args.command == "posttrain" else 2


if __name__ == "__main__":
    sys.exit(main())
