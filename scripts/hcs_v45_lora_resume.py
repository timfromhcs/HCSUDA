#!/usr/bin/env python3
"""V45-002 LoRA resume: continue the published V43 adapter at half LR (100 steps).

Loads DiffuQwen35 via trust_remote_code, adds a small LoRA (r=8) on
self_attn q/v projections if present, runs a few fixture steps, and
reports loss before/after. Hard time budget inside; any failure is a
structured result, never a hang or a fake success.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import pathlib
import time

import torch


def main() -> int:
    ap = argparse.ArgumentParser(description="V36 bounded LoRA attempt")
    ap.add_argument("--base-dir", default=r"D:\HCSUDA\models\dQwen3.5-0.8B-Base")
    ap.add_argument("--steps", type=int, default=300)
    ap.add_argument("--seq", type=int, default=16)
    ap.add_argument("--out", default=r"D:\HCSUDA\artifacts\v45\lora_resume")
    ap.add_argument("--init-adapter", default=r"D:\HCSUDA\artifacts\v43\lora_long")
    ap.add_argument("--lr", type=float, default=5e-4)
    args = ap.parse_args()
    result = {"ok": False, "result": "V45_LORA_RESUME"}

    torch.set_num_threads(4)
    from transformers import AutoModel

    t0 = time.perf_counter()
    # Attempt 2 (attempt 1: AutoModelForCausalLM rejects the custom config):
    # the repo auto_map registers AutoModel -> DiffuQwen35.
    model = AutoModel.from_pretrained(
        args.base_dir, trust_remote_code=True, dtype=torch.float32,
        local_files_only=True, low_cpu_mem_usage=True)
    result["load_sec"] = round(time.perf_counter() - t0, 2)
    result["arch"] = model.config.architectures

    from peft import LoraConfig, get_peft_model

    names = [n for n, _ in model.named_modules()]
    targets = [n.rsplit(".", 2)[0] + "." + n.rsplit(".", 1)[-1]
               for n in names if n.endswith(("q_proj", "v_proj"))]
    # peft wants short module names; collect unique suffixes present
    suffixes = sorted({n.rsplit(".", 1)[-1] for n in names if n.endswith(("q_proj", "v_proj"))})
    result["lora_target_suffixes"] = suffixes
    if not suffixes:
        result["error"] = "NO_QV_PROJECTIONS_FOUND"
        print(json.dumps(result))
        return 2
    from peft import PeftModel

    model = PeftModel.from_pretrained(model, args.init_adapter, is_trainable=True)
    model.train()

    g = torch.Generator().manual_seed(9501)
    if args.seq == 16:
        batch = torch.tensor([[1000, 1001, 1002, 1003, 1004, 1005, 1006, 1007,
                               1000, 1001, 1002, 1003, 1004, 1005, 1006, 1007]])
        heldout = torch.tensor([[2000, 2001, 2002, 2003, 2004, 2005, 2006, 2007,
                                 2000, 2001, 2002, 2003, 2004, 2005, 2006, 2007]])
    else:
        batch = torch.randint(0, 1000, (1, args.seq), generator=g)
        heldout = torch.randint(0, 1000, (1, args.seq), generator=g)

    def pattern_loss(ids):
        import torch.nn.functional as F

        with torch.no_grad():
            logits = model(input_ids=ids).logits.float()
        return round(float(F.cross_entropy(
            logits[:, :-1].reshape(-1, logits.size(-1)), ids[:, 1:].reshape(-1)).item()), 6)

    result["heldout_loss_before"] = pattern_loss(heldout)
    opt = torch.optim.SGD([p for p in model.parameters() if p.requires_grad], lr=args.lr)
    losses = []
    curve = []
    step_t0 = time.perf_counter()
    for i in range(args.steps):
        if time.perf_counter() - step_t0 > 600:
            result["error"] = "TIME_BUDGET_EXCEEDED"
            print(json.dumps(result))
            return 3
        opt.zero_grad()
        out = model(input_ids=batch)
        loss_obj = getattr(out, "loss", None)
        if loss_obj is None:
            # Attempt 3: DiffuQwen35 returns logits without a causal loss;
            # compute next-token CE manually (shifted) for the LoRA step.
            import torch.nn.functional as F

            logits = out.logits.float()
            loss_obj = F.cross_entropy(
                logits[:, :-1].reshape(-1, logits.size(-1)), batch[:, 1:].reshape(-1))
        loss_obj.backward()
        opt.step()
        losses.append(round(float(loss_obj.item()), 6))
        if (i + 1) % 25 == 0 or i == 0:
            hl = pattern_loss(heldout)
            curve.append({"step": i + 1, "train_loss": losses[-1], "heldout_loss": hl})
            print(f"step {i+1} train {losses[-1]} heldout {hl} elapsed {round(time.perf_counter()-step_t0,1)}s", flush=True)
            if len(curve) >= 3:
                prev, cur = curve[-3]["heldout_loss"], hl
                if prev > 0 and (prev - cur) / prev < 0.01:
                    print("PLATEAU_STOP")
                    break

    result["heldout_loss_after"] = pattern_loss(heldout)
    result["heldout_improved"] = bool(result["heldout_loss_after"] < result["heldout_loss_before"])
    out_dir = pathlib.Path(args.out)
    out_dir.mkdir(parents=True, exist_ok=True)
    model.save_pretrained(str(out_dir))
    adapter_file = out_dir / "adapter_model.safetensors"
    result.update({
        "ok": True,
        "steps": args.steps,
        "seq": args.seq,
        "losses": losses,
        "improved": bool(len(losses) > 1 and losses[-1] < losses[0]),
        "adapter_dir": str(out_dir).replace("\\", "/"),
        "adapter_sha256": hashlib.sha256(adapter_file.read_bytes()).hexdigest()
        if adapter_file.is_file() else None,
        "curve": curve, "device": "cpu fp32 (bounded)",
        "note": "fixture batch only; not a quality claim",
    })
    (out_dir / "lora_result.json").write_text(json.dumps(result, indent=2), encoding="utf-8")
    print(json.dumps(result))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
