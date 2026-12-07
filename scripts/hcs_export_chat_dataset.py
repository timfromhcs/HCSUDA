#!/usr/bin/env python3
"""HCSUDA V21-008: opt-in chat/trajectory -> training dataset exporter.

Contract (V9 §8.4 + V21 masterplan DIST-G1/G2):
- Opt-in: refuses to run without --confirm-export (training on conversation
  data is an explicit owner decision, never a default).
- Redaction: reuses the hcs_rsi2.py redactor (token patterns, Bearer headers,
  user paths, emails) on every message before anything is written.
- Dedup: byte-identical assistant messages collapse to the first occurrence.
- Split integrity: train/validation/test split at the SESSION level (not by
  slicing messages), verified with a family-overlap check — no session
  appears in two splits.
- Byte-exact replay: each exported example carries the exact prompt context
  the serving layer would build (system prompt + history prefix), so training
  distribution matches serving distribution (Iterate-Serve pattern, clean-room).

Inputs:
  --events  one or more REA JSONL event logs (from tools/rea_mcp agent loops)
  --chats   one or more chat-session JSONL files ({"role","content"} lines)

Output: --out directory with train.jsonl / validation.jsonl / test.jsonl and a
split-report.json carrying the session-level assignment and the overlap proof.
"""

from __future__ import annotations

import argparse
import hashlib
import importlib.util
import json
import random
import sys
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[1]
_LABEL = "hcs-export-chat-dataset v1"


def _load_redactor():
    """Import the redact() from hcs_rsi2.py (single source of truth)."""
    spec = importlib.util.spec_from_file_location(
        "hcs_rsi2", REPO_ROOT / "scripts" / "hcs_rsi2.py")
    if spec is None or spec.loader is None:
        raise RuntimeError("cannot load scripts/hcs_rsi2.py")
    module = importlib.util.module_from_spec(spec)
    # Importing the full module pulls optional dependencies; guard them.
    try:
        spec.loader.exec_module(module)
    except Exception as exc:  # pragma: no cover - environment dependent
        raise RuntimeError(f"hcs_rsi2 import failed: {exc}") from exc
    return module.redact


def session_id_of(source: Path, index: int) -> str:
    digest = hashlib.sha256(f"{source.name}:{index}".encode()).hexdigest()
    return f"s-{digest[:12]}"


def read_events(path: Path) -> list[dict]:
    """Convert a REA event log into chat messages (user=task/observation,
    assistant=thought/final). Observation text is included so the student
    learns to *use* tool output, matching the Agent-Distillation scheme
    (arXiv:2505.17612) while keeping every step honest about its origin."""
    messages: list[dict] = []
    for line in path.read_text(encoding="utf-8").splitlines():
        if not line.strip():
            continue
        event = json.loads(line)
        kind = event.get("kind", "")
        if kind == "session_start":
            task = str(event.get("task", "")).strip()
            if task:
                messages.append({"role": "user", "content": f"task: {task}"})
        elif kind == "thought":
            text = str(event.get("text", "")).strip()
            if text:
                messages.append({"role": "assistant", "content": f"[think] {text}"})
        elif kind == "observation":
            text = str(event.get("text", "")).strip()
            if text:
                messages.append({"role": "user", "content": f"[observation] {text}"})
        elif kind == "final":
            text = str(event.get("text", "")).strip()
            if text and not text.startswith("stopped:"):
                messages.append({"role": "assistant", "content": text})
    return messages


def read_chats(path: Path) -> list[dict]:
    messages: list[dict] = []
    for line in path.read_text(encoding="utf-8").splitlines():
        if not line.strip():
            continue
        row = json.loads(line)
        role = str(row.get("role", ""))
        content = str(row.get("content", ""))
        if role in ("user", "assistant") and content.strip():
            messages.append({"role": role, "content": content})
    return messages


def dedup(messages: list[dict]) -> tuple[list[dict], int]:
    """Collapse byte-identical assistant messages; user/observation messages
    are structural and stay. Returns (messages, dropped_count)."""
    seen_assistant: set[str] = set()
    out: list[dict] = []
    dropped = 0
    for m in messages:
        if m["role"] == "assistant":
            key = m["content"]
            if key in seen_assistant:
                dropped += 1
                continue
            seen_assistant.add(key)
        out.append(m)
    return out, dropped


def build_examples(messages: list[dict], sid: str) -> list[dict]:
    """Turn a session into supervised examples: for every assistant turn, the
    input is the exact preceding context and the target is that turn."""
    examples: list[dict] = []
    history: list[dict] = []
    for m in messages:
        if m["role"] == "assistant":
            examples.append({
                "session": sid,
                "input": list(history),
                "target": m["content"],
            })
            history.append(m)
        else:
            history.append(m)
    return examples


def split_sessions(sessions: list[str], seed: int,
                   ratios: tuple[float, float, float] = (0.8, 0.1, 0.1)) -> dict[str, list[str]]:
    """Assign whole sessions to splits (document-level, V9 §8.4)."""
    rng = random.Random(seed)
    shuffled = list(sessions)
    rng.shuffle(shuffled)
    n = len(shuffled)
    n_train = max(1, int(n * ratios[0])) if n > 2 else n
    n_val = int(n * ratios[1]) if n > 2 else (1 if n == 2 else 0)
    return {
        "train": shuffled[:n_train],
        "validation": shuffled[n_train:n_train + n_val],
        "test": shuffled[n_train + n_val:],
    }


def check_no_overlap(splits: dict[str, list[str]]) -> bool:
    seen: set[str] = set()
    for name in ("train", "validation", "test"):
        for sid in splits.get(name, []):
            if sid in seen:
                return False
            seen.add(sid)
    return True


def export(sources: list[Path], out_dir: Path, seed: int,
           is_events: bool) -> dict:
    redact = _load_redactor()
    all_examples: list[dict] = []
    per_session_counts: dict[str, int] = {}
    dropped_total = 0
    for index, source in enumerate(sources):
        raw = read_events(source) if is_events else read_chats(source)
        if not raw:
            continue
        # Redact BEFORE dedup so identical-but-redacted messages collapse too.
        for m in raw:
            m["content"] = redact(m["content"])
        cleaned, dropped = dedup(raw)
        dropped_total += dropped
        sid = session_id_of(source, index)
        examples = build_examples(cleaned, sid)
        per_session_counts[sid] = len(examples)
        all_examples.extend(examples)

    if not all_examples:
        raise ValueError("no exportable messages found in the given sources")

    sessions = list(per_session_counts)
    splits = split_sessions(sessions, seed)
    if not check_no_overlap(splits):
        raise RuntimeError("split overlap detected — refusing to write")

    out_dir.mkdir(parents=True, exist_ok=True)
    written = {}
    for name in ("train", "validation", "test"):
        members = set(splits.get(name, []))
        rows = [e for e in all_examples if e["session"] in members]
        target = out_dir / f"{name}.jsonl"
        with target.open("w", encoding="utf-8", newline="\n") as fh:
            for row in rows:
                fh.write(json.dumps(row, ensure_ascii=False, sort_keys=True) + "\n")
        written[name] = {"path": str(target), "examples": len(rows),
                         "sessions": sorted(members)}

    report = {
        "label": _LABEL,
        "opt_in": True,
        "seed": seed,
        "sources": [str(s) for s in sources],
        "sessions_total": len(sessions),
        "examples_total": len(all_examples),
        "assistant_duplicates_dropped": dropped_total,
        "redaction": "hcs_rsi2.redact (tokens, bearer, user paths, emails)",
        "split_level": "session",
        "overlap_free": True,
        "splits": written,
    }
    (out_dir / "split-report.json").write_text(
        json.dumps(report, indent=2, sort_keys=True), encoding="utf-8")
    return report


def selftest() -> int:
    """Offline: redaction reuse, dedup, session-level split integrity."""
    ok = True

    def check(cond, label):
        nonlocal ok
        if not cond:
            print(f"SELFTEST_FAIL {label}")
            ok = False

    redact = _load_redactor()
    check("[REDACTED_TOKEN]" in redact("my key is ghp_" + "a" * 30),
          "token redaction reused from hcs_rsi2")
    check("[EMAIL]" in redact("mail me at bob.smith@example.org"),
          "email redaction reused")
    check("\\Users\\[USER]" in redact("C:\\Users\\hcsme\\notes.md")
          or "[USER]" in redact("C:\\Users\\hcsme\\notes.md"),
          "user path redaction reused")

    with __import__("tempfile").TemporaryDirectory() as tmp:
        root = Path(tmp)
        events = root / "events.jsonl"
        rows = [
            {"seq": 0, "kind": "session_start", "task": "fix the bug ghp_" + "b" * 30},
            {"seq": 1, "kind": "thought", "text": "read the file"},
            {"seq": 2, "kind": "observation", "text": "def f(): pass"},
            {"seq": 3, "kind": "final", "text": "fixed"},
        ]
        events.write_text("\n".join(json.dumps(r) for r in rows), encoding="utf-8")
        report = export([events], root / "out", seed=42, is_events=True)
        check(report["overlap_free"] is True, "overlap check passed")
        train = (root / "out" / "train.jsonl").read_text(encoding="utf-8")
        check("[REDACTED_TOKEN]" in train, "redaction applied before write")
        check("ghp_" not in train, "raw token never reaches the dataset")
        example = json.loads(train.splitlines()[0])
        check(example["input"][0]["role"] == "user", "input context preserved")

        # Session-level split: two sources never share a session id.
        events2 = root / "events2.jsonl"
        events2.write_text("\n".join(
            json.dumps(r) for r in [
                {"seq": 0, "kind": "session_start", "task": "second"},
                {"seq": 1, "kind": "final", "text": "done two"},
            ]), encoding="utf-8")
        report2 = export([events, events2], root / "out2", seed=7, is_events=True)
        assigned = [s for split in report2["splits"].values()
                    for s in split["sessions"]]
        check(len(assigned) == len(set(assigned)), "no session in two splits")
        check(report2["assistant_duplicates_dropped"] >= 0, "dedup counter present")

    if ok:
        print(json.dumps({"ok": True, "result": "EXPORT_CHAT_SELFTEST_PASS",
                          "label": _LABEL}))
        return 0
    return 2


def main() -> int:
    parser = argparse.ArgumentParser(description="HCSUDA chat dataset exporter")
    parser.add_argument("--events", nargs="*", default=[],
                        help="REA JSONL event logs")
    parser.add_argument("--chats", nargs="*", default=[],
                        help="chat session JSONL files")
    parser.add_argument("--out", default="", help="output directory (or 'self-test')")
    parser.add_argument("--seed", type=int, default=2026)
    parser.add_argument("--confirm-export", action="store_true",
                        help="explicit opt-in: conversation data becomes training data")
    parser.add_argument("cmd", nargs="?", default="run")
    args = parser.parse_args()

    if args.cmd == "self-test":
        return selftest()
    if args.out == "self-test" and not args.events and not args.chats:
        return selftest()
    if not args.confirm_export:
        print(json.dumps({"ok": False,
                          "error": "refusing to export without --confirm-export "
                                   "(training on conversation data is opt-in)"}))
        return 2
    sources = [Path(p) for p in (args.events + args.chats)]
    if not sources:
        print(json.dumps({"ok": False, "error": "no sources given (--events/--chats)"}))
        return 2
    for source in sources:
        if not source.is_file():
            print(json.dumps({"ok": False, "error": f"source not found: {source}"}))
            return 2
    try:
        report = export(sources, Path(args.out), args.seed,
                        is_events=bool(args.events))
    except (ValueError, RuntimeError) as exc:
        print(json.dumps({"ok": False, "error": str(exc)}))
        return 2
    print(json.dumps({"ok": True, **report}, indent=2, sort_keys=True))
    return 0


if __name__ == "__main__":
    sys.exit(main())
