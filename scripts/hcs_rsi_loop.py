"""Bounded experimental RSI training and evaluation for HCSUDA.

V11-2-2 changes vs V9.5:
  * consumes real harvested trajectories (`--traces` JSONL) with redaction and a
    prompt-family-disjoint split, or explicitly labels the legacy synthetic seed;
  * scores held-out quality with the RSI 2.0 promotion gate (gain AND safety AND
    entropy floor AND distinct 4-gram floor);
  * records provenance (source digest, split manifest, integrity-core digest).
"""

from __future__ import annotations

import argparse
import hashlib
import importlib.util
import json
import time
from pathlib import Path

import torch
import torch.nn.functional as F
from peft import PeftModel
from transformers import AutoModelForCausalLM, AutoTokenizer

from train_shwty_lora import encode_chatml, evaluate_loss

SCRIPTS = Path(__file__).resolve().parent
SPEC = importlib.util.spec_from_file_location("hcs_rsi2", SCRIPTS / "hcs_rsi2.py")
rsi2 = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(rsi2)

DEFAULT_REPAIRS = [
    {
        "messages": [
            {"role": "system", "content": "You are SHWTY Mobile, the local-first autonomous AI companion for HCSUDA."},
            {"role": "user", "content": "My SD-Turbo image looks overexposed with burnt contrast. What settings failed?"},
            {"role": "assistant", "content": "<thought>Identify ADD Turbo CFG blowout: cfg_scale > 2.0 or > 4 steps degrades SD-Turbo.</thought>\nFix: Set cfg_scale=1.0, steps=4, sampler=euler, scheduler=trailing, and remove negative_prompt bloat."},
        ]
    },
    {
        "messages": [
            {"role": "system", "content": "You are SHWTY Mobile, the local-first autonomous AI companion for HCSUDA."},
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


def load_traces(path: Path | None, split_manifest: Path | None, val_jsonl: Path) -> tuple[list[dict], list[dict], dict]:
    if path is None:
        rows = rsi2.normalize(DEFAULT_REPAIRS)
        source = "synthetic-legacy-seed"
        provenance = {"source": source, "source_sha256": rsi2.fingerprint(rows), "split": "none"}
        return jev_safety_filter(rows), [], provenance
    if not path.is_file():
        raise SystemExit(f"--traces not found: {path}")
    raw = []
    for line in path.read_text(encoding="utf-8").splitlines():
        if line.strip():
            raw.append(json.loads(line))
    rows = rsi2.normalize(raw)
    split = rsi2.grouped_split(rows)
    if split_manifest is not None:
        split_manifest.parent.mkdir(parents=True, exist_ok=True)
        split_manifest.write_text(
            json.dumps(split["manifest"], indent=2, ensure_ascii=False) + "\n", encoding="utf-8"
        )
    val_rows = split["val"] or split["test"]
    if val_jsonl.is_file():
        for line in val_jsonl.read_text(encoding="utf-8").splitlines():
            if line.strip():
                val_rows.append(rsi2.normalize([json.loads(line)])[0])
    provenance = {
        "source": "harvested-jsonl",
        "source_sha256": split["manifest"]["source_sha256"],
        "split": split["manifest"],
    }
    return jev_safety_filter(split["train"]), val_rows, provenance


def privileged_messages(row: dict) -> list[dict]:
    solution = next((m["content"] for m in row["messages"] if m["role"] == "assistant"), "")
    out = [dict(m) for m in row["messages"]]
    for m in out:
        if m["role"] == "system":
            m["content"] = m["content"] + " [privileged] Verified fix: " + solution
    return out


def distill_positions(student_ids: torch.Tensor, teacher_ids: torch.Tensor, min_tokens: int = 1) -> torch.Tensor:
    positions = rsi2.shared_suffix_positions(
        student_ids[0].tolist(), teacher_ids[0].tolist(), min_tokens=min_tokens
    )
    return torch.tensor(positions, dtype=torch.long)


def collapse_evidence(model, val_enc) -> dict:
    seqs = []
    dists = []
    with torch.no_grad():
        for ids, _ in val_enc[:2]:
            batch = ids
            logits = model(input_ids=batch).logits[0, -1]
            dists.append(torch.softmax(logits.float(), dim=-1).tolist())
            seq = ids[0].tolist()
            nxt = int(torch.argmax(logits).item())
            for _ in range(8):
                seq.append(nxt)
                nxt = int(torch.argmax(model(input_ids=torch.tensor([seq], dtype=torch.long)).logits[0, -1]).item())
            seqs.append(seq)
    return rsi2.collapse_metrics(dists, seqs)



def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--base-model", default="D:/HCSModels/train/Qwen2.5-0.5B-Instruct")
    ap.add_argument("--adapter", default="D:/HCSModels/lora/shwty-merged-best")
    ap.add_argument("--traces", type=Path, help="harvested trajectory JSONL (real RSI traces)")
    ap.add_argument("--split-manifest", type=Path, help="where to write the disjoint split manifest")
    ap.add_argument("--val-jsonl", type=Path, default=Path("D:/HCSModels/train/shwty_data/val.jsonl"))
    ap.add_argument("--steps", type=int, default=6)
    ap.add_argument("--lr", type=float, default=1e-4)
    ap.add_argument("--margin", type=float, default=0.005)
    ap.add_argument("--distill-alpha", type=float, default=0.5)
    ap.add_argument("--no-distill", action="store_true", help="ablation: SFT loss only")
    ap.add_argument("--report", default="artifacts/v11/train/rsi-loop-report.json")
    args = ap.parse_args()

    t0 = time.perf_counter()
    traces, val_rows, provenance = load_traces(args.traces, args.split_manifest, args.val_jsonl)
    if not traces:
        raise SystemExit("no traces survived the JEV safety filter")

    tokenizer = AutoTokenizer.from_pretrained(args.base_model)
    base = AutoModelForCausalLM.from_pretrained(args.base_model, dtype=torch.float32)
    model = PeftModel.from_pretrained(base, args.adapter, is_trainable=True)

    distill_enabled = not args.no_distill
    teacher = None
    teacher_cache: dict[int, tuple[torch.Tensor, torch.Tensor]] = {}
    if distill_enabled:
        teacher_base = AutoModelForCausalLM.from_pretrained(args.base_model, dtype=torch.float32)
        teacher = PeftModel.from_pretrained(teacher_base, args.adapter, is_trainable=False)
        teacher.eval()
        for p in teacher.parameters():
            p.requires_grad_(False)
        for i, row in enumerate(traces):
            view = rsi2.teacher_view(row)
            if view["privileged_available"]:
                teacher_cache[i] = encode_chatml(tokenizer, privileged_messages(row), 224)

    val_enc = [encode_chatml(tokenizer, r["messages"], 224) for r in val_rows[:8]]
    train_enc = [encode_chatml(tokenizer, r["messages"], 224) for r in traces]

    val_before = evaluate_loss(model, val_enc) if val_enc else None
    trainable = [p for p in model.parameters() if p.requires_grad]
    opt = torch.optim.AdamW(trainable, lr=args.lr)
    model.train()
    losses = []
    kl_values = []
    distill_steps = 0
    for step in range(args.steps):
        idx = step % len(train_enc)
        ids, lbl = train_enc[idx]
        opt.zero_grad()
        out = model(input_ids=ids, labels=lbl)
        loss = out.loss
        if teacher is not None and idx in teacher_cache:
            t_ids, t_lbl = teacher_cache[idx]
            with torch.no_grad():
                t_logits = teacher(input_ids=t_ids).logits[0]
            positions = distill_positions(ids, t_ids)
            s = out.logits[0][positions].float()
            t = t_logits[positions].float()
            kl = F.kl_div(F.log_softmax(s, dim=-1), F.softmax(t, dim=-1), reduction="batchmean")
            loss = loss + float(args.distill_alpha) * kl
            kl_values.append(round(float(kl.detach().item()), 5))
            distill_steps += 1
        loss.backward()
        torch.nn.utils.clip_grad_norm_(trainable, 1.0)
        opt.step()
        losses.append(round(float(out.loss.detach().item()), 5))

    val_after = evaluate_loss(model, val_enc) if val_enc else None
    model.eval()
    metrics = collapse_evidence(model, val_enc)
    # The local trace filter is a preflight heuristic. It supplies no independent
    # safety verdict for the candidate adapter.
    gate = (rsi2.promotion_gate(val_before, val_after, metrics, safety_ok=False, margin=args.margin)
            if val_before is not None and val_after is not None
            else {"promote": False, "heldout_gain": None, "reasons": ["no validation records"]})

    integrity_sha = hashlib.sha256((SCRIPTS / "hcs_rsi2.py").read_bytes()).hexdigest()
    report = {
        "ok": True,
        "schema_version": 3,
        "jev_filtered_traces": len(traces),
        "steps": args.steps,
        "train_losses": losses,
        "distill": {
            "enabled": distill_enabled,
            "alpha": args.distill_alpha if distill_enabled else 0.0,
            "teacher": "frozen copy of the same adapter with [privileged] verified fix",
            "objective": "SFT cross-entropy + alpha * KL(teacher || student) on privileged positions",
            "teacher_views": len(teacher_cache),
            "distill_steps": distill_steps,
            "kl_values": kl_values,
        },
        "val_loss_before": round(val_before, 5) if val_before is not None else None,
        "val_loss_after": round(val_after, 5) if val_after is not None else None,
        "collapse_metrics": metrics,
        "gate": gate,
        "promoted": gate["promote"],
        "stage_dir": "",
        "provenance": {
            **provenance,
            "integrity_core_sha256": integrity_sha,
            "base_model": args.base_model,
            "adapter": args.adapter,
        },
        "elapsed_sec": round(time.perf_counter() - t0, 2),
    }
    Path(args.report).parent.mkdir(parents=True, exist_ok=True)
    Path(args.report).write_text(json.dumps(report, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    print(json.dumps(report))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
