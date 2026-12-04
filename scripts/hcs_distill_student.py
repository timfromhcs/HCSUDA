"""First distilled student model for HCSUDA V11 (V11-3, experimental).

Bounded forward-KL distillation from a locally available teacher. The script
never claims a larger teacher unless the measured parameter count proves it,
never downloads weights, and writes only to an explicit output directory.
"""

from __future__ import annotations

import argparse
import hashlib
import importlib.util
import json
import sys
import time
from pathlib import Path
from typing import Any

import torch
import torch.nn.functional as F
from peft import PeftModel
from transformers import AutoModelForCausalLM, AutoTokenizer

SCRIPTS = Path(__file__).resolve().parent
sys.path.insert(0, str(SCRIPTS))
from train_shwty_lora import encode_chatml  # noqa: E402

SPEC = importlib.util.spec_from_file_location("hcs_rsi2", SCRIPTS / "hcs_rsi2.py")
rsi2 = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(rsi2)


def param_count(model: torch.nn.Module) -> int:
    return sum(p.numel() for p in model.parameters())


def file_sha(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def load_rows(path: Path) -> list[dict[str, Any]]:
    if not path.is_file():
        raise SystemExit(f"--data not found: {path}")
    rows = []
    for line in path.read_text(encoding="utf-8").splitlines():
        if line.strip():
            rows.append(json.loads(line))
    return rsi2.normalize(rows)


def train(
    base_model: str,
    teacher_adapter: str,
    rows: list[dict[str, Any]],
    out_dir: Path,
    steps: int,
    lr: float,
    alpha: float,
    max_length: int,
) -> dict[str, Any]:
    t0 = time.perf_counter()
    tokenizer = AutoTokenizer.from_pretrained(base_model)
    student = AutoModelForCausalLM.from_pretrained(base_model, dtype=torch.float32)
    teacher = AutoModelForCausalLM.from_pretrained(base_model, dtype=torch.float32)
    if teacher_adapter:
        teacher = PeftModel.from_pretrained(teacher, teacher_adapter, is_trainable=False)
    teacher.eval()
    for p in teacher.parameters():
        p.requires_grad_(False)

    relationship = rsi2.teacher_relationship(param_count(student), param_count(teacher))
    if student.config.vocab_size != teacher.config.vocab_size:
        raise SystemExit("teacher/student vocabulary mismatch")

    encoded = [encode_chatml(tokenizer, r["messages"], max_length) for r in rows]
    if len(encoded) < 2:
        raise SystemExit("need at least two records for train/held-out split")
    train_rows, held = encoded[:-1], encoded[-1:]

    def heldout_loss() -> float:
        student.eval()
        with torch.no_grad():
            value = float(student(input_ids=held[0][0], labels=held[0][1]).loss.item())
        student.train()
        return value

    before = heldout_loss()
    trainable = [p for p in student.parameters() if p.requires_grad]
    optimizer = torch.optim.AdamW(trainable, lr=lr)
    losses: list[float] = []
    kls: list[float] = []
    student.train()
    for step in range(steps):
        ids, lbl = train_rows[step % len(train_rows)]
        with torch.no_grad():
            t_logits = teacher(input_ids=ids).logits[0]
        out = student(input_ids=ids, labels=lbl)
        positions = [i for i in range(ids.shape[1]) if int(lbl[0, i]) != -100]
        if not positions:
            raise SystemExit("record has no supervised assistant tokens")
        s = out.logits[0][positions].float()
        t = t_logits[positions].float()
        kl = F.kl_div(F.log_softmax(s, dim=-1), F.softmax(t, dim=-1), reduction="batchmean")
        loss = out.loss + alpha * kl
        optimizer.zero_grad()
        loss.backward()
        torch.nn.utils.clip_grad_norm_(trainable, 1.0)
        optimizer.step()
        losses.append(round(float(out.loss.item()), 5))
        kls.append(round(float(kl.item()), 5))

    after = heldout_loss()
    out_dir.mkdir(parents=True, exist_ok=True)
    student.save_pretrained(str(out_dir))
    tokenizer.save_pretrained(str(out_dir))
    report = {
        "ok": True,
        "schema_version": 1,
        "status": "experimental-demo",
        "claim": relationship,
        "teacher": {"base": base_model, "adapter": teacher_adapter or ""},
        "student": {"base": base_model, "output": str(out_dir)},
        "data": {"records": len(rows), "train": len(train_rows), "heldout": len(held)},
        "hyperparameters": {"steps": steps, "lr": lr, "alpha": alpha, "max_length": max_length},
        "losses": losses,
        "kl_values": kls,
        "heldout_loss_before": round(before, 5),
        "heldout_loss_after": round(after, 5),
        "elapsed_sec": round(time.perf_counter() - t0, 2),
    }
    (out_dir / "distill-report.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    return report


def main() -> int:
    ap = argparse.ArgumentParser(description="Bounded forward-KL student distillation (local only)")
    ap.add_argument("--base-model", default="D:/HCSModels/train/Qwen2.5-0.5B-Instruct")
    ap.add_argument("--teacher-adapter", default="D:/HCSModels/lora/shwty-merged-best")
    ap.add_argument("--data", type=Path, default=Path("D:/HCSModels/train/shwty_data/train.jsonl"))
    ap.add_argument("--out", type=Path, default=Path("artifacts/v11/distill/student-smoke"))
    ap.add_argument("--steps", type=int, default=2)
    ap.add_argument("--lr", type=float, default=1e-5)
    ap.add_argument("--alpha", type=float, default=0.5)
    ap.add_argument("--max-length", type=int, default=224)
    args = ap.parse_args()
    if args.steps < 1 or args.alpha < 0.0 or args.lr <= 0.0:
        raise SystemExit("steps >= 1, alpha >= 0 and lr > 0 are required")
    report = train(
        args.base_model, args.teacher_adapter, load_rows(args.data), args.out,
        args.steps, args.lr, args.alpha, args.max_length,
    )
    print(json.dumps(report))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
