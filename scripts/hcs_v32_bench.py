#!/usr/bin/env python3
"""V32-006: DLM benchmark over the measured step sweep.

Reads artifacts/v32/sweep.json and emits a benchmark record with per-step
metrics. No new training; no quality claim beyond measured values.
"""

from __future__ import annotations

import hashlib
import json
import pathlib
import sys


def main() -> int:
    root = pathlib.Path(__file__).resolve().parent.parent
    sweep_path = root / "artifacts" / "v32" / "sweep.json"
    if not sweep_path.is_file():
        print(json.dumps({"ok": False, "error": "SWEEP_MISSING"}))
        return 2
    sweep = json.loads(sweep_path.read_text(encoding="utf-8"))
    if sweep.get("result") != "V32_STEP_SWEEP_PASS":
        print(json.dumps({"ok": False, "error": "SWEEP_NOT_PASS"}))
        return 2
    rows = []
    for row in sweep["rows"]:
        rows.append({
            "steps": row["steps"],
            "heldout_nll": row["heldout_nll"],
            "checkpoint_sha256": row["checkpoint_sha256"],
            "schema_validity": row["schema_validity"],
            "tool_call_exact": row["tool_call_exact"],
            "lang_adherence_en": row["lang_adherence_en"],
            "lang_adherence_de": row["lang_adherence_de"],
            "decode_ms": row["decode_ms"],
            "memory_peak_bytes": None,
        })
    selected = next(row for row in rows if row["steps"] == sweep["selected_steps"])
    result = {
        "ok": True,
        "result": "V32_BENCHMARK_PASS",
        "schema": "hcsuda.v32.dlm-benchmark.v1",
        "source_sweep_sha256": hashlib.sha256(sweep_path.read_bytes()).hexdigest(),
        "real_weight_slice": True,
        "full_model_training": False,
        "synthetic_fixture": True,
        "quality_claim": "none beyond measured toy-fixture metrics",
        "selection_rule_sha256": sweep["selection_rule_sha256"],
        "selected_steps": sweep["selected_steps"],
        "selected_checkpoint_sha256": selected["checkpoint_sha256"],
        "selected_metrics": selected,
        "rows": rows,
    }
    out = root / "artifacts" / "v32" / "benchmark.json"
    out.write_text(json.dumps(result, indent=2), encoding="utf-8")
    print(json.dumps({key: value for key, value in result.items() if key != "rows"}))
    return 0


if __name__ == "__main__":
    sys.exit(main())
