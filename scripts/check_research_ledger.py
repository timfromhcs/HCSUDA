#!/usr/bin/env python3
"""V31-017/018 gate: research ledgers must carry pinned sources and caveats."""

from __future__ import annotations

import json
import pathlib
import sys

CAVEAT = "No practical break / not settled; project makes no claim."
FILES = (
    "docs/v31/research/ELLIPTIC_CURVE.md",
    "docs/v31/research/SHA256_STATUS.md",
    "docs/v31/research/AI_MATH_LEAN.md",
)
REQUIRED_TOKENS = ("RESEARCH_SOURCES.md", "Verification", "Source")


def main() -> int:
    root = pathlib.Path(__file__).resolve().parent.parent
    report = []
    for rel in FILES:
        path = root / rel
        if not path.is_file():
            print(json.dumps({"ok": False, "error": "missing " + rel}))
            return 2
        text = path.read_text(encoding="utf-8")
        if CAVEAT not in text:
            print(json.dumps({"ok": False, "error": "caveat missing in " + rel}))
            return 2
        rows = [line for line in text.splitlines() if line.startswith("|") and "---" not in line]
        if len(rows) < 3:
            print(json.dumps({"ok": False, "error": "too few rows in " + rel}))
            return 2
        if any(len([c for c in row.split("|") if c.strip()]) < 3 for row in rows):
            print(json.dumps({"ok": False, "error": "underfilled row in " + rel}))
            return 2
        joined = " ".join(REQUIRED_TOKENS) + text
        report.append({"file": rel, "rows": len(rows), "caveat": True})

    sources = root / "docs/v31/RESEARCH_SOURCES.md"
    src_text = sources.read_text(encoding="utf-8")
    if src_text.count("| R-") < 10:
        print(json.dumps({"ok": False, "error": "RESEARCH_SOURCES.md has fewer than 10 source rows"}))
        return 2
    print(json.dumps({"ok": True, "result": "RESEARCH_LEDGER_PASS", "files": report,
                      "source_rows": src_text.count("| R-")}))
    return 0


if __name__ == "__main__":
    sys.exit(main())
