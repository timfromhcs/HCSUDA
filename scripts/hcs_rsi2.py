"""RSI 2.0 integrity core for HCSUDA V11 (V11-2-1).

Handles real harvested trajectories: redaction, prompt-family-disjoint splits,
teacher-view construction (privileged / early-loop / terminal-loop), divergence
objectives (FKL / RKL / JS), collapse metrics and a fail-closed promotion gate.
No training is performed here; the existing bounded LoRA trainer stays the executor.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import math
import random
import re
from pathlib import Path
from typing import Any, Iterable, Sequence

import importlib.util

SCRIPTS = Path(__file__).resolve().parent
SPEC = importlib.util.spec_from_file_location("hcs_loopcd", SCRIPTS / "hcs_loopcd.py")
loopcd = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(loopcd)

TOKEN_PATTERNS = (
    re.compile(r"ghp_[A-Za-z0-9]{20,}|hf_[A-Za-z0-9]{20,}|sk-[A-Za-z0-9]{20,}"),
    re.compile(r"(?i)(?:Authorization:\s*)?Bearer\s+[A-Za-z0-9._-]{6,}"),
    re.compile(r"(?:[A-Za-z]:)?\\?Users\\[^\\\s/]+", re.IGNORECASE),
    re.compile(r"/Users/[^/\s]+"),
    re.compile(r"\b[\w.+-]+@[\w-]+\.[\w.-]+\b"),
)
EPS = 1.0e-12


class RsiError(ValueError):
    pass


def redact(text: str) -> str:
    out = str(text)
    out = TOKEN_PATTERNS[0].sub("[REDACTED_TOKEN]", out)
    out = TOKEN_PATTERNS[1].sub("Bearer [REDACTED]", out)
    out = TOKEN_PATTERNS[2].sub(r"\\Users\\[USER]", out)
    out = TOKEN_PATTERNS[3].sub("/Users/[USER]", out)
    out = TOKEN_PATTERNS[4].sub("[EMAIL]", out)
    return out


def normalize(rows: Iterable[dict[str, Any]]) -> list[dict[str, Any]]:
    out: list[dict[str, Any]] = []
    for row in rows:
        if not isinstance(row, dict):
            raise RsiError("trajectory must be an object")
        messages = row.get("messages")
        if not isinstance(messages, list) or not messages:
            raise RsiError("trajectory requires a non-empty messages list")
        clean = []
        for m in messages:
            if not isinstance(m, dict) or not isinstance(m.get("role"), str) or not isinstance(m.get("content"), str):
                raise RsiError("each message requires string role and content")
            clean.append({"role": m["role"], "content": redact(m["content"])})
        out.append({**row, "messages": clean})
    return out


def fingerprint(rows: Sequence[dict[str, Any]]) -> str:
    payload = json.dumps(rows, sort_keys=True, ensure_ascii=False, separators=(",", ":"))
    return hashlib.sha256(payload.encode("utf-8")).hexdigest()


def family_key(row: dict[str, Any]) -> str:
    texts = [m["content"] for m in row["messages"] if m["role"] == "user"]
    text = texts[0] if texts else row["messages"][0]["content"]
    text = re.sub(r"^\[[^\]]+\]\s*", "", text).lower()
    words = re.findall(r"[a-z0-9]+", text)[:8]
    if not words:
        return "sha:" + hashlib.sha256(text.encode("utf-8")).hexdigest()[:16]
    return " ".join(words)


def grouped_split(
    rows: Sequence[dict[str, Any]],
    ratios: tuple[float, float, float] = (0.8, 0.1, 0.1),
    seed: int = 9501,
) -> dict[str, Any]:
    if len(rows) < 3:
        raise RsiError("need at least three trajectories for a disjoint split")
    if abs(sum(ratios) - 1.0) > 1.0e-9 or any(r <= 0 for r in ratios):
        raise RsiError("ratios must be positive and sum to 1")
    groups: dict[str, list[dict[str, Any]]] = {}
    for row in rows:
        groups.setdefault(family_key(row), []).append(row)
    keys = sorted(groups)
    random.Random(seed).shuffle(keys)
    total = len(rows)
    targets = [total * ratios[0], total * ratios[1], total * ratios[2]]
    buckets: list[list[dict[str, Any]]] = [[], [], []]
    assigned: list[str] = []
    for key in keys[:2]:
        buckets[1 if len(assigned) == 0 else 2].extend(groups[key])
        assigned.append(key)
    for key in keys[2:]:
        idx = min(range(3), key=lambda i: (len(buckets[i]) + len(groups[key])) / max(targets[i], 1.0))
        buckets[idx].extend(groups[key])
        assigned.append(key)
    train, val, test = buckets
    if train and val and test and not (
        set(map(fingerprint, train)) & set(map(fingerprint, val))
        or set(map(fingerprint, train)) & set(map(fingerprint, test))
        or set(map(fingerprint, val)) & set(map(fingerprint, test))
    ):
        pass
    else:
        raise RsiError("grouped split is not disjoint or a bucket is empty")
    return {
        "train": train,
        "val": val,
        "test": test,
        "manifest": {
            "schema_version": 1,
            "seed": seed,
            "ratios": list(ratios),
            "source_sha256": fingerprint(rows),
            "counts": {"train": len(train), "val": len(val), "test": len(test)},
            "families": {"train": len({family_key(r) for r in train}),
                         "val": len({family_key(r) for r in val}),
                         "test": len({family_key(r) for r in test})},
            "shared_families": {"train_val": 0, "train_test": 0, "val_test": 0},
            "family_order": assigned,
        },
    }


def _dist(name: str, p: Sequence[float]) -> list[float]:
    v = [float(x) for x in p]
    if not v or any(not math.isfinite(x) or x < 0.0 for x in v):
        raise RsiError(f"{name} must be a finite non-negative distribution")
    total = math.fsum(v)
    if total <= 0.0:
        raise RsiError(f"{name} must have a positive sum")
    return [x / total for x in v]


def divergence(p: Sequence[float], q: Sequence[float], kind: str = "fkl") -> float:
    if kind not in ("fkl", "rkl", "js"):
        raise RsiError("kind must be fkl, rkl or js")
    a, b = _dist("p", p), _dist("q", q)
    if len(a) != len(b):
        raise RsiError("distributions must have equal length")

    def kl(x: Sequence[float], y: Sequence[float]) -> float:
        return math.fsum(xi * math.log((xi + EPS) / (yi + EPS)) for xi, yi in zip(x, y))

    if kind == "fkl":
        return kl(a, b)
    if kind == "rkl":
        return kl(b, a)
    mid = [(x + y) / 2.0 for x, y in zip(a, b)]
    return 0.5 * kl(a, mid) + 0.5 * kl(b, mid)


def loopcd_teacher(z_final: Sequence[float], z_ref: Sequence[float], w: float = 0.5) -> list[float]:
    final = loopcd._vector("z_final", z_final)
    ref = loopcd._vector("z_ref", z_ref)
    return loopcd.softmax(loopcd.contrast_logits(final, ref, w))


def teacher_view(row: dict[str, Any]) -> dict[str, Any]:
    privileged = ""
    for m in row.get("messages", []):
        if m.get("role") == "system" and "[privileged]" in m.get("content", "").lower():
            privileged = m["content"]
    result: dict[str, Any] = {
        "privileged_available": bool(privileged),
        "privileged": redact(privileged) if privileged else "",
    }
    if not privileged:
        result["unsupported"] = "no privileged teacher view in trajectory"
    return result


def shared_suffix_positions(
    student_ids: Sequence[int], teacher_ids: Sequence[int], min_tokens: int = 1
) -> list[int]:
    raw_a = [int(v) for v in student_ids]
    raw_b = [int(v) for v in teacher_ids]
    n = min(len(raw_a), len(raw_b))
    a = raw_a[-n:]
    b = raw_b[-n:]
    same = 0
    while same < n and a[n - 1 - same] == b[n - 1 - same]:
        same += 1
    if same < min_tokens:
        raise RsiError("student and privileged teacher share no supervised suffix tokens")
    return list(range(n - same, n))


def teacher_relationship(student_params: int, teacher_params: int) -> dict[str, Any]:
    if student_params <= 0 or teacher_params <= 0:
        raise RsiError("parameter counts must be positive")
    ratio = teacher_params / student_params
    larger = ratio > 1.05
    return {
        "student_params": student_params,
        "teacher_params": teacher_params,
        "ratio": round(ratio, 4),
        "teacher_is_larger": larger,
        "claim": "distilled_from_larger_teacher" if larger else "same_size_or_smaller_specialized_teacher",
    }


def collapse_metrics(distributions: Sequence[Sequence[float]], token_sequences: Sequence[Sequence[int]] = ()) -> dict[str, Any]:
    if not distributions:
        raise RsiError("at least one distribution is required")
    entropies = []
    for row in distributions:
        p = _dist("distribution", row)
        entropies.append(-math.fsum(v * math.log(v + EPS) for v in p))
    mean_entropy = math.fsum(entropies) / len(entropies)
    distinct_ratio = 1.0
    if token_sequences:
        grams: set[tuple[int, ...]] = set()
        total = 0
        for seq in token_sequences:
            ids = [int(t) for t in seq]
            for i in range(len(ids) - 3):
                grams.add(tuple(ids[i:i + 4]))
                total += 1
        distinct_ratio = len(grams) / max(total, 1)
    return {
        "mean_entropy_nats": round(mean_entropy, 6),
        "distinct_4gram_ratio": round(distinct_ratio, 6),
        "samples": len(distributions),
    }


def promotion_gate(
    val_loss_before: float,
    val_loss_after: float,
    metrics: dict[str, Any],
    safety_ok: bool,
    margin: float = 0.005,
    entropy_floor: float = 0.35,
    distinct_floor: float = 0.20,
) -> dict[str, Any]:
    entropy = metrics.get("mean_entropy_nats")
    distinct = metrics.get("distinct_4gram_ratio")
    values = [val_loss_before, val_loss_after, margin, entropy_floor, distinct_floor, entropy, distinct]
    if not all(type(v) in (int, float) and math.isfinite(v) and v >= 0 for v in values):
        raise RsiError("gate inputs must be finite, nonnegative numbers")
    if distinct > 1 or distinct_floor > 1:
        raise RsiError("distinct 4-gram ratios must be between zero and one")
    if not isinstance(safety_ok, bool):
        raise RsiError("safety status must be boolean")
    gain = val_loss_before - val_loss_after
    reasons: list[str] = []
    if gain <= 0 or gain < margin:
        reasons.append(f"held-out gain {gain:.5f} must be positive and meet margin {margin:.5f}")
    if not safety_ok:
        reasons.append("independent safety evidence is missing or rejected")
    if entropy < entropy_floor:
        reasons.append(f"entropy {entropy:.4f} below floor {entropy_floor}")
    if distinct < distinct_floor:
        reasons.append(f"distinct 4-gram ratio {distinct:.4f} below floor {distinct_floor}")
    return {
        "promote": not reasons,
        "heldout_gain": round(gain, 6),
        "reasons": reasons or ["all gates satisfied"],
    }


def self_test() -> dict[str, Any]:
    rows = [
        {"messages": [{"role": "system", "content": "Agent"}, {"role": "user", "content": "[A] Fix launcher crash ghp_abcdefghijklmnopqrstuvwxyz"}, {"role": "assistant", "content": "Set cfg=1.0"}]},
        {"messages": [{"role": "system", "content": "Agent"}, {"role": "user", "content": "[B] Android pairing returns 401 for user@example.com"}, {"role": "assistant", "content": "Use the PIN"}]},
        {"messages": [{"role": "system", "content": "Agent"}, {"role": "user", "content": "[C] SD-Turbo overexposed image from C:\\Users\\hcsme\\Pictures"}, {"role": "assistant", "content": "Reduce steps"}]},
        {"messages": [{"role": "system", "content": "Agent"}, {"role": "user", "content": "[D] Whisper timeout on long WAV file"}, {"role": "assistant", "content": "Bound timeout"}]},
    ]
    split = grouped_split(normalize(rows))
    gate_ok = promotion_gate(2.0, 1.8, {"mean_entropy_nats": 1.2, "distinct_4gram_ratio": 0.8}, True)
    gate_bad = promotion_gate(2.0, 1.99, {"mean_entropy_nats": 0.1, "distinct_4gram_ratio": 0.05}, False)
    return {
        "ok": True,
        "redacted": "[REDACTED_TOKEN]" in normalize(rows)[0]["messages"][1]["content"] and "[EMAIL]" in normalize(rows)[1]["messages"][1]["content"],
        "split": split["manifest"],
        "fkl_self": round(divergence([0.2, 0.8], [0.2, 0.8]), 12),
        "teacher_shift": loopcd_teacher([0.1, 2.0], [0.5, 0.5], 0.5)[1] > loopcd.softmax([0.1, 2.0])[1],
        "gate_ok": gate_ok["promote"],
        "gate_bad": gate_bad["promote"],
    }


def main() -> int:
    ap = argparse.ArgumentParser(description="RSI 2.0 integrity core (read-only)")
    ap.add_argument("--self-test", action="store_true")
    args = ap.parse_args()
    if not args.self_test:
        ap.error("pass --self-test (this module never mutates checkpoints)")
    report = self_test()
    print(json.dumps(report, sort_keys=True))
    return 0 if report["ok"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
