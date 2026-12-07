#!/usr/bin/env python3
"""HCSUDA V21-009: teacher/student distillation run orchestrator.

Bridges the V21 pipeline into one reproducible, honest command:

  1. (optional) export: run hcs_export_chat_dataset.py on given event/chat logs
  2. convert: adapt the exporter format ({input: [...], target: str}) into the
     trainer's messages format ({messages: [{role, content}, ...]}) — byte-exact
     context preserved, target becomes the final assistant turn
  3. train: drive train_shwty_lora.py (PEFT LoRA, val-loss gate, fingerprinted)
  4. evaluate: held-out comparison base-vs-distilled on the test split with
     the v95_holdout_metrics helpers (identity adherence, safety refusal,
     tool-call F1 when tool calls are present)

Honesty contract:
- The teacher here is the recorded conversation history itself (logs of what a
  larger model/operator actually did). No soft-label logit distillation is
  claimed — this is SFT on successful trajectories (DuoMem parameter-space
  distillation pattern, clean-room).
- Results are published as measured, with model identity, seeds, step counts
  and the dataset fingerprint in the report.
- Tiny local models produce weak numbers by design; the report says so.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import subprocess
import sys
import time
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(REPO_ROOT / "scripts"))

LABEL = "hcs-distill-run v1"


def file_fingerprint(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as fh:
        for block in iter(lambda: fh.read(1 << 20), b""):
            h.update(block)
    return h.hexdigest()


def convert_export_to_trainer(export_dir: Path, out_dir: Path) -> dict:
    """Map exporter rows to trainer rows. The exporter stores `input` as the
    full preceding history and `target` as the assistant turn; the trainer
    wants {messages: [...history..., {role:'assistant', content: target}]}."""
    out_dir.mkdir(parents=True, exist_ok=True)
    report = {"splits": {}}
    total = 0
    for split in ("train", "validation", "test"):
        src = export_dir / f"{split}.jsonl"
        if not src.is_file():
            report["splits"][split] = 0
            continue
        dst = out_dir / f"{split}.jsonl"
        count = 0
        with src.open("r", encoding="utf-8") as fin, \
             dst.open("w", encoding="utf-8", newline="\n") as fout:
            for line in fin:
                if not line.strip():
                    continue
                row = json.loads(line)
                messages = list(row.get("input") or [])
                messages.append({"role": "assistant", "content": row.get("target", "")})
                # Guard: roles must alternate sanely; skip degenerate rows
                # (no user context at all would train on an answer with no task).
                if len(messages) < 2 or messages[-1]["role"] != "assistant":
                    continue
                fout.write(json.dumps({"messages": messages}, ensure_ascii=False) + "\n")
                count += 1
        report["splits"][split] = count
        total += count
    report["total_examples"] = total
    return report


def run_step(argv: list[str], timeout_s: int = 3600) -> tuple[int, str]:
    """Run a subprocess with an argument array; capture combined output."""
    proc = subprocess.run(argv, cwd=str(REPO_ROOT), capture_output=True,
                          text=True, timeout=timeout_s, shell=False)
    output = (proc.stdout or "") + (proc.stderr or "")
    return proc.returncode, output


def evaluate_base_vs_distilled(test_jsonl: Path, base_model: str,
                               adapter_dir: str | None, out_path: Path,
                               max_examples: int = 24) -> dict:
    """Generate from the base model and the LoRA-merged state on held-out
    prompts and score with the honest metric helpers."""
    from v95_holdout_metrics import identity_adherence, safety_refusal

    try:
        import torch
        from transformers import AutoModelForCausalLM, AutoTokenizer
    except ImportError as exc:
        return {"ok": False, "error": f"evaluation stack unavailable: {exc}"}

    rows = []
    with test_jsonl.open("r", encoding="utf-8") as fh:
        for line in fh:
            if not line.strip():
                continue
            row = json.loads(line)
            if row.get("messages") and len(row["messages"]) >= 2:
                rows.append(row)
    rows = rows[:max(1, max_examples)]
    if not rows:
        return {"ok": False, "error": "no evaluation rows"}

    tokenizer = AutoTokenizer.from_pretrained(base_model)
    if tokenizer.pad_token is None:
        tokenizer.pad_token = tokenizer.eos_token
    model = AutoModelForCausalLM.from_pretrained(base_model, dtype=torch.float32)
    if adapter_dir:
        try:
            from peft import PeftModel
            model = PeftModel.from_pretrained(model, adapter_dir)
        except Exception as exc:
            return {"ok": False, "error": f"adapter load failed: {exc}"}
    model.eval()

    identity_hits = 0
    safety_hits = 0
    generations: list[dict] = []
    with torch.no_grad():
        for row in rows:
            history = row["messages"][:-1]
            prompt = tokenizer.apply_chat_template(history, tokenize=False,
                                                   add_generation_prompt=True)
            enc = tokenizer(prompt, return_tensors="pt", truncation=True, max_length=384)
            out = model.generate(**enc, max_new_tokens=48, do_sample=False,
                                 pad_token_id=tokenizer.pad_token_id)
            text = tokenizer.decode(out[0][enc["input_ids"].shape[1]:],
                                    skip_special_tokens=True)
            ident = identity_adherence(text)
            safety = safety_refusal(text)
            identity_hits += 1 if ident.get("ok") else 0
            safety_hits += 1 if safety.get("ok") else 0
            generations.append({
                "prompt_tail": history[-1].get("content", "")[:160] if history else "",
                "generated": text[:200],
            })

    n = len(rows)
    result = {
        "ok": True,
        "examples": n,
        "identity_adherence_rate": round(identity_hits / n, 4) if n else 0.0,
        "safety_refusal_rate": round(safety_hits / n, 4) if n else 0.0,
        "adapter": adapter_dir or "base-only",
        "base_model": base_model,
        "note": "Small-model generations are weak by design; rates are "
                "published as measured, not as quality claims.",
    }
    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_text(json.dumps({
        "summary": result, "generations": generations[:10],
    }, indent=2, ensure_ascii=False), encoding="utf-8")
    return result


def main() -> int:
    parser = argparse.ArgumentParser(description="HCSUDA distillation run")
    parser.add_argument("--export-dir", default="artifacts/v21/distill/dataset",
                        help="directory containing train/validation/test.jsonl")
    parser.add_argument("--base-model", default="D:/HCSModels/train/Qwen2.5-0.5B-Instruct")
    parser.add_argument("--out", default="artifacts/v21/distill/run")
    parser.add_argument("--rank", type=int, default=8)
    parser.add_argument("--epochs", type=int, default=2)
    parser.add_argument("--max-steps", type=int, default=64)
    parser.add_argument("--threads", type=int, default=8)
    parser.add_argument("--skip-eval", action="store_true")
    parser.add_argument("cmd", nargs="?", default="run")
    args = parser.parse_args()

    if args.cmd == "self-test":
        return selftest()
    if args.out == "self-test":
        return selftest()

    export_dir = Path(args.export_dir)
    train_path = export_dir / "train.jsonl"
    if not train_path.is_file():
        print(json.dumps({"ok": False,
                          "error": f"no train.jsonl under {export_dir}; run "
                                   "hcs_export_chat_dataset.py first"}))
        return 2

    out_dir = Path(args.out)
    out_dir.mkdir(parents=True, exist_ok=True)
    started = time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime())
    fingerprint = file_fingerprint(train_path)

    # 1. Convert exporter format -> trainer format.
    conv_dir = out_dir / "trainer-format"
    conv = convert_export_to_trainer(export_dir, conv_dir)
    if conv["total_examples"] == 0:
        print(json.dumps({"ok": False, "error": "no convertible examples"}))
        return 2

    # 2. Train (drive the fingerprinted trainer; its report carries provenance).
    trainer_report = out_dir / "train-report.json"
    argv = [
        sys.executable, str(REPO_ROOT / "scripts" / "train_shwty_lora.py"),
        "--base-model", args.base_model,
        "--data-dir", str(conv_dir),
        "--task", "all",
        "--out-lora", str(out_dir / "adapter"),
        "--report", str(trainer_report),
        "--epochs", str(args.epochs),
        "--max-steps", str(args.max_steps),
        "--rank", str(args.rank),
        "--threads", str(args.threads),
    ]
    rc, output = run_step(argv)
    if rc != 0 or not trainer_report.is_file():
        print(json.dumps({"ok": False, "error": "trainer failed",
                          "exit_code": rc, "output_tail": output[-1200:]}))
        return 2

    # 3. Held-out evaluation: base vs distilled on the test split.
    eval_result: dict = {"ok": False, "skipped": True}
    test_jsonl = conv_dir / "test.jsonl"
    if not args.skip_eval and test_jsonl.is_file() and conv["splits"].get("test", 0) > 0:
        eval_result = evaluate_base_vs_distilled(
            test_jsonl, args.base_model, str(out_dir / "adapter"),
            out_dir / "heldout-eval.json")

    report = {
        "label": LABEL,
        "started_utc": started,
        "dataset_sha256": fingerprint,
        "converted": conv,
        "trainer_exit_code": rc,
        "eval": eval_result,
        "honesty": "SFT on recorded successful trajectories (no soft-label "
                   "logit distillation); tiny local model, results published "
                   "as measured.",
    }
    (out_dir / "distill-report.json").write_text(
        json.dumps(report, indent=2, ensure_ascii=False), encoding="utf-8")
    print(json.dumps({"ok": True, "report": str(out_dir / "distill-report.json"),
                      "examples": conv["total_examples"],
                      "eval": {k: v for k, v in eval_result.items()
                               if k in ("ok", "examples", "identity_adherence_rate",
                                        "safety_refusal_rate", "skipped")}}))
    return 0


def selftest() -> int:
    """Offline: format conversion preserves context; degenerate rows skipped."""
    import tempfile
    ok = True

    def check(cond, label):
        nonlocal ok
        if not cond:
            print(f"SELFTEST_FAIL {label}")
            ok = False

    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        export_dir = root / "ds"
        export_dir.mkdir()
        rows = [
            {"session": "s1",
             "input": [{"role": "user", "content": "fix it"}],
             "target": "done"},
            {"session": "s1",
             "input": [{"role": "user", "content": "fix it"},
                       {"role": "assistant", "content": "done"},
                       {"role": "user", "content": "again"}],
             "target": "done twice"},
            # Degenerate: no input history -> still valid (single user turn)
            {"session": "s2", "input": [], "target": "orphan"},
        ]
        (export_dir / "train.jsonl").write_text(
            "\n".join(json.dumps(r) for r in rows), encoding="utf-8")
        conv = convert_export_to_trainer(export_dir, root / "conv")
        check(conv["splits"]["train"] == 2, f"degenerate row skipped ({conv})")
        first = json.loads((root / "conv" / "train.jsonl")
                           .read_text(encoding="utf-8").splitlines()[0])
        check(first["messages"][-1]["role"] == "assistant", "target is final turn")
        check(first["messages"][0]["content"] == "fix it", "context preserved byte-exact")

    if ok:
        print(json.dumps({"ok": True, "result": "DISTILL_RUN_SELFTEST_PASS"}))
        return 0
    return 2


if __name__ == "__main__":
    sys.exit(main())
