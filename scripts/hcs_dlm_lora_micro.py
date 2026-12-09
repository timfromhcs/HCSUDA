import argparse
import hashlib
import json
import os
import shutil
import sys

import torch
from peft import LoraConfig, PeftModel, get_peft_model

BASE = r"D:\HCSUDA\models\Qwen3.5-0.8B-Base"
RUN = r"D:\HCSUDA\models\dlm_runs\lora_micro"
MASK_ID = 248200
SEQ = 32
RANK = 8


def load_model():
    from transformers import AutoModelForImageTextToText

    return AutoModelForImageTextToText.from_pretrained(
        BASE, local_files_only=True, dtype=torch.bfloat16, low_cpu_mem_usage=True
    )


def add_adapter(model):
    targets = [
        f"model.language_model.layers.{i}.self_attn.{proj}"
        for i in range(3, 24, 4)
        for proj in ("q_proj", "v_proj")
    ]
    config = LoraConfig(
        r=RANK,
        lora_alpha=16,
        lora_dropout=0.0,
        bias="none",
        task_type="CAUSAL_LM",
        target_modules=targets,
    )
    return get_peft_model(model, config), targets


def batch(mask_positions):
    torch.manual_seed(1234)
    clean = torch.randint(100, 1000, (1, SEQ), dtype=torch.long)
    noisy = clean.clone()
    for i in mask_positions:
        noisy[0, i] = MASK_ID
    return clean, noisy


def step(model, clean, noisy, mask_positions, optimizer=None):
    out = model(input_ids=noisy, use_cache=False)
    logits = out.logits[0, :-1]
    targets = clean[0, 1:]
    positions = torch.tensor(
        [i - 1 for i in mask_positions if 0 < i < SEQ], dtype=torch.long
    )
    loss = torch.nn.functional.cross_entropy(
        logits[positions].float(), targets[positions]
    )
    if optimizer is not None:
        optimizer.zero_grad(set_to_none=True)
        loss.backward()
        grads = [
            p.grad.detach().clone()
            for n, p in model.named_parameters()
            if "lora_" in n and p.grad is not None
        ]
        finite = bool(grads) and all(bool(torch.isfinite(g).all()) for g in grads)
        optimizer.step()
        return loss.detach(), finite, len(grads)
    return loss.detach(), None, None


def digest(path):
    h = hashlib.sha256()
    for root, dirs, files in os.walk(path):
        for name in sorted(files):
            full = os.path.join(root, name)
            h.update(os.path.relpath(full, path).encode("utf-8"))
            with open(full, "rb") as handle:
                h.update(handle.read())
    return h.hexdigest()


def run():
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    from hcs_dlm_reference import corruption_mask

    os.environ.setdefault("HF_HUB_OFFLINE", "1")
    os.environ.setdefault("TRANSFORMERS_OFFLINE", "1")
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    mask_positions = [i for i, m in enumerate(corruption_mask(SEQ, 0.4, 1)) if m]
    base = load_model()
    model, targets = add_adapter(base)
    model.train()
    trainable = sum(p.numel() for p in model.parameters() if p.requires_grad)
    params = [p for n, p in model.named_parameters() if "lora_" in n and p.requires_grad]
    optimizer = torch.optim.AdamW(params, lr=1e-3)
    clean, noisy = batch(mask_positions)
    loss_before = step(model, clean, noisy, mask_positions)[0]
    loss_after, finite, grad_count = step(model, clean, noisy, mask_positions, optimizer)
    loss_post = step(model, clean, noisy, mask_positions)[0]
    from transformers import AutoTokenizer

    tok = AutoTokenizer.from_pretrained(BASE, local_files_only=True)
    mask_unused = tok.convert_ids_to_tokens(MASK_ID) is None
    tmp = RUN + ".tmp"
    if os.path.isdir(tmp):
        shutil.rmtree(tmp)
    os.makedirs(tmp, exist_ok=True)
    model.save_pretrained(tmp)
    if os.path.isdir(RUN):
        shutil.rmtree(RUN)
    os.rename(tmp, RUN)
    digest_before = digest(RUN)
    base2 = load_model()
    reloaded = PeftModel.from_pretrained(base2, RUN)
    reloaded.eval()
    reloaded_digest = digest(RUN)
    with torch.no_grad():
        logits_a = model(input_ids=noisy, use_cache=False).logits
        logits_b = reloaded(input_ids=noisy, use_cache=False).logits
    max_delta = float((logits_a.float() - logits_b.float()).abs().max())
    result = {
        "ok": bool(
            torch.isfinite(loss_before)
            and torch.isfinite(loss_after)
            and finite
            and grad_count == len(params)
            and mask_unused
            and digest_before == reloaded_digest
            and max_delta == 0.0
        ),
        "mask_positions": mask_positions,
        "target_modules": len(targets),
        "trainable_parameters": trainable,
        "grad_tensors_finite": finite,
        "grad_tensor_count": grad_count,
        "loss_before": float(loss_before),
        "mask_token_id": MASK_ID,
        "mask_token_unused": mask_unused,
        "loss_after": float(loss_after),
        "loss_post_step": float(loss_post),
        "checkpoint_sha256": digest_before,
        "checkpoint_path": RUN,
        "reload_logits_max_delta": max_delta,
    }
    print(json.dumps(result, indent=2))
    return 0 if result["ok"] else 1


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("command", choices=["micro-step"])
    args = parser.parse_args()
    if args.command == "micro-step":
        return run()
    return 2


if __name__ == "__main__":
    sys.exit(main())
