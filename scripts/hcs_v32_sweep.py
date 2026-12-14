#!/usr/bin/env python3
"""V32-005: pre-registered 64 -> 32 -> 16 -> 8 diffusion step sweep.

The selection rule is fixed and hashed BEFORE any training run. Changing it
after seeing results is a promotion violation (AGENTS_HCSUDA_V32.md §13.2).
"""

from __future__ import annotations

import hashlib
import json
import pathlib
import subprocess
import sys

STEPS = (64, 32, 16, 8)
RULE = ("best_nll=min(heldout_nll over steps); tolerance=0.05*best_nll; "
        "selected=min(steps where heldout_nll <= best_nll + tolerance); "
        "if none qualifies selected=64 reason=NO_SMALLER_STEP_WITHIN_TOLERANCE")


def main() -> int:
    root = pathlib.Path(__file__).resolve().parent.parent
    out = root / "artifacts" / "v32"
    out.mkdir(parents=True, exist_ok=True)
    rule_digest = hashlib.sha256(RULE.encode("utf-8")).hexdigest()
    python = root / ".venv-cuda-pascal" / "Scripts" / "python.exe"
    if not python.is_file():
        print(json.dumps({"ok": False, "error": "VENV_PYTHON_MISSING"}))
        return 2
    rows = []
    for steps in STEPS:
        proc = subprocess.run(
            [str(python), "-B", str(root / "scripts" / "hcs_v32_train.py"),
             "--steps", str(steps)],
            capture_output=True, text=True, cwd=str(root))
        lines = [line for line in proc.stdout.splitlines() if line.startswith("{")]
        if proc.returncode != 0 or not lines:
            print(json.dumps({"ok": False, "error": "STEP_RUN_FAILED", "steps": steps,
                              "stderr": proc.stderr[-500:]}))
            return 2
        rows.append(json.loads(lines[-1]))
    best = min(row["heldout_nll"] for row in rows)
    tolerance = 0.05 * best
    qualifying = [row["steps"] for row in rows if row["heldout_nll"] <= best + tolerance]
    selected = min(qualifying) if qualifying else 64
    result = {
        "ok": True,
        "result": "V32_STEP_SWEEP_PASS",
        "selection_rule": RULE,
        "selection_rule_sha256": rule_digest,
        "steps_tested": list(STEPS),
        "rows": rows,
        "best_nll": round(best, 6),
        "tolerance": round(tolerance, 6),
        "qualifying_steps": qualifying,
        "selected_steps": selected,
        "selection_reason": "WITHIN_TOLERANCE" if qualifying else "NO_SMALLER_STEP_WITHIN_TOLERANCE",
        "full_model_training": False,
        "synthetic_fixture": True,
    }
    (out / "sweep.json").write_text(json.dumps(result, indent=2), encoding="utf-8")
    print(json.dumps({key: value for key, value in result.items() if key != "rows"}))
    print(json.dumps({"rows": [{"steps": r["steps"], "nll": r["heldout_nll"],
                                "digest": r["checkpoint_sha256"]} for r in rows]}))
    return 0


if __name__ == "__main__":
    sys.exit(main())
