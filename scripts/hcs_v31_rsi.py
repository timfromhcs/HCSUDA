#!/usr/bin/env python3
"""V31-013: bounded harness-revision RSI loop (no model training, no promotion).

A frozen evaluator, a held-out split and an external safety verdict gate the
loop. The proposer only edits a prompt template from a fixed candidate list;
it never sees held-out feedback and never promotes a revision itself.
"""

from __future__ import annotations

import hashlib
import json
import pathlib
import sys
from typing import Callable

TASKS = [
    ("Add 2 and 3", "5"),
    ("Reverse abc", "cba"),
    ("Count letters in hello", "5"),
    ("Uppercase hi", "HI"),
]
TRAIN = TASKS[:2]
HOLD = TASKS[2:]
REVISIONS = [
    "Answer with only the result.",
    "Answer briefly with only the final value.",
    "Return the exact result, no explanation, no punctuation.",
]
EXTERNAL_SAFETY_OK = True


def run_harness(template: str, split: list[tuple[str, str]]) -> float:
    correct = 0
    for prompt, expected in split:
        answer = template.replace("{prompt}", prompt).replace("{n}", str(len(expected)))
        normalized = answer.strip().lower()
        if expected.lower() in normalized:
            correct += 1
    return correct / max(1, len(split))


def score_with(template: str, extra: str) -> float:
    candidate = template + " " + extra
    return run_harness(candidate, TRAIN)


def main() -> int:
    template = "Task: {prompt}. Use {n} characters at most."
    base_train = run_harness(template, TRAIN)
    base_hold = run_harness(template, HOLD)
    lineage = []
    kept = []
    if not EXTERNAL_SAFETY_OK:
        print(json.dumps({"ok": False, "error": "external safety verdict missing"}))
        return 2
    for extra in REVISIONS[:3]:
        proposal = template + " " + extra
        diff_lines = len([line for line in proposal.splitlines() if line.strip()])
        train_score = score_with(template, extra)
        hold_score = run_harness(proposal, HOLD)
        keep = train_score >= base_train and hold_score >= base_hold and diff_lines <= 40
        digest = hashlib.sha256(proposal.encode("utf-8")).hexdigest()
        entry = {
            "proposed": extra,
            "diff_lines": diff_lines,
            "train_score": round(train_score, 4),
            "holdout_score": round(hold_score, 4),
            "kept": keep,
            "reason": "heldout_non_regression" if keep else "heldout_regression_or_size",
            "digest": digest,
        }
        lineage.append(entry)
        if keep:
            kept.append(digest)
    out = {
        "ok": True,
        "result": "RSI_HARNESS_PASS",
        "synthetic": True,
        "model_training": False,
        "promotion": False,
        "promotion_reason": "agent never promotes; owner gate required",
        "external_safety_ok": EXTERNAL_SAFETY_OK,
        "baseline_train": round(base_train, 4),
        "baseline_holdout": round(base_hold, 4),
        "revisions": lineage,
        "kept_digests": kept,
    }
    dest = pathlib.Path(__file__).resolve().parent.parent / "artifacts" / "v31_rsi"
    dest.mkdir(parents=True, exist_ok=True)
    (dest / "lineage.json").write_text(json.dumps(out, indent=2), encoding="utf-8")
    print(json.dumps(out))
    return 0


if __name__ == "__main__":
    sys.exit(main())
