"""Run held-out use-case metrics from a fingerprinted test.jsonl (V9.5-009).

Reports tool-call F1, JEV decision accuracy, identity adherence (EN/DE/FR),
safety refusal rate, and SD-Turbo prompt quality for base vs SHWTY vs teacher,
with raw per-item replies so every aggregate can be re-derived.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import subprocess
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import v95_holdout_metrics as metrics  # noqa: E402

def model_flags(max_tokens: int) -> list[str]:
    return [
        "-c", "2048", "-n", str(max_tokens), "--temp", "0", "--seed", "9501", "-ngl", "0", "-t", "4",
        "--no-conversation", "--no-display-prompt",
    ]


def sha256(path: Path) -> str:
    with path.open("rb") as source:
        return hashlib.file_digest(source, "sha256").hexdigest()


def run_command(cmd: list[str], timeout: int) -> dict:
    started = time.perf_counter()
    try:
        proc = subprocess.run(
            cmd, stdin=subprocess.DEVNULL, capture_output=True, encoding="utf-8",
            errors="replace", timeout=timeout, check=False,
        )
    except (OSError, subprocess.TimeoutExpired) as exc:
        return {"error": str(exc), "elapsed_s": time.perf_counter() - started}
    return {
        "rc": proc.returncode, "stdout": proc.stdout, "stderr": proc.stderr,
        "elapsed_s": time.perf_counter() - started,
    }


def load_rows(path: Path, task: str, limit: int | None) -> list[dict]:
    rows: list[dict] = []
    with path.open("r", encoding="utf-8") as handle:
        for line in handle:
            if not line.strip():
                continue
            row = json.loads(line)
            if task != "all" and row.get("task") != task:
                continue
            rows.append(row)
    if limit is not None:
        rows = rows[:limit]
    return rows


def build_prompt(row: dict) -> str:
    parts: list[str] = []
    for message in row["messages"]:
        if message["role"] == "assistant":
            break
        parts.append(f"<|im_start|>{message['role']}\n{message['content']}<|im_end|>\n")
    parts.append("<|im_start|>assistant\n")
    return "".join(parts)


def eval_model(completion: Path, label: str, model_path: Path, rows: list[dict], timeout: int,
               max_tokens: int) -> dict:
    items: list[dict] = []
    for row in rows:
        prompt = build_prompt(row)
        result = run_command(
            [str(completion), "-m", str(model_path), "-p", prompt, *model_flags(max_tokens)], timeout,
        )
        reply = result.get("stdout", "").strip().removesuffix("[end of text]").strip()
        ok = result.get("rc") == 0 and bool(reply)
        items.append({
            "id": row.get("id"),
            "ok": ok,
            "rc": result.get("rc"),
            "error": result.get("error"),
            "elapsed_s": result.get("elapsed_s"),
            "reply": reply,
            "score": metrics.score_row(row, reply),
        })
    return {
        "ok": bool(items) and all(item["ok"] for item in items),
        "label": label,
        "model": model_path.name,
        "sha256": sha256(model_path),
        "items": items,
        "aggregate": metrics.aggregate([item["score"] for item in items])
        if items and all(item["ok"] for item in items) else None,
    }


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--completion", type=Path, required=True)
    ap.add_argument("--test-jsonl", type=Path, required=True)
    ap.add_argument("--base", type=Path, required=True)
    ap.add_argument("--shwty", type=Path, required=True)
    ap.add_argument("--teacher", type=Path, required=True)
    ap.add_argument("--out", type=Path, required=True)
    ap.add_argument("--task", default="all", choices=["all", "agent", "prompter"])
    ap.add_argument("--limit", type=int, default=None)
    ap.add_argument("--timeout", type=int, default=120)
    ap.add_argument("--max-tokens", type=int, default=224)
    args = ap.parse_args()

    for path in (args.completion, args.test_jsonl, args.base, args.shwty, args.teacher):
        if not path.is_file():
            ap.error(f"file does not exist: {path}")
    if args.out.exists():
        ap.error(f"report already exists: {args.out}")

    rows = load_rows(args.test_jsonl, args.task, args.limit)
    if not rows:
        ap.error(f"no held-out rows for task={args.task} in {args.test_jsonl}")

    runner = Path(__file__).resolve()
    head = subprocess.check_output(
        ["git", "-C", str(runner.parents[1]), "rev-parse", "HEAD"], text=True, timeout=10,
    ).strip()
    manifest = args.test_jsonl.parent / "split-manifest.json"

    models = []
    for label, model_path in (("base", args.base), ("shwty", args.shwty), ("teacher", args.teacher)):
        print(f"Held-out eval {label} ({len(rows)} rows)...", flush=True)
        models.append(eval_model(args.completion.resolve(), label, model_path.resolve(), rows,
                                 args.timeout, args.max_tokens))

    ok = all(model["ok"] for model in models)
    payload = {
        "ok": ok,
        "timestamp_utc": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()),
        "source_head": head,
        "runner_sha256": sha256(runner),
        "completion_version": run_command([str(args.completion), "--version"], timeout=10),
        "completion_sha256": sha256(args.completion),
        "dataset": {
            "test_jsonl": str(args.test_jsonl),
            "sha256": sha256(args.test_jsonl),
            "task_filter": args.task,
            "rows": len(rows),
            "split_manifest_sha256": sha256(manifest) if manifest.is_file() else None,
        },
        "model_flags": model_flags(args.max_tokens),
        "max_tokens": args.max_tokens,
        "models": models,
    }
    args.out.parent.mkdir(parents=True, exist_ok=True)
    with args.out.open("x", encoding="utf-8") as report:
        json.dump(payload, report, indent=2)
        report.write("\n")
    print(json.dumps({"ok": ok, "out": str(args.out), "rows": len(rows)}))
    return 0 if ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
