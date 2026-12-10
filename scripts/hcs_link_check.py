#!/usr/bin/env python3
"""HCSUDA v14 - deterministic internal Markdown link check (stdlib only).

Internal relative links + anchors fail the build. External URLs are reported
only (never block - they are data, not code). Mirrors the 2026 split policy.
"""

from __future__ import annotations

import argparse
import re
from pathlib import Path
from typing import Iterable, Optional

ROOT = Path(__file__).resolve().parents[1]
LINK = re.compile(r"\[[^\]]*\]\(([^)]+)\)")
EXTERNAL = re.compile(r"^https?://", re.I)


def anchor_ok(text: str, anchor: str) -> bool:
    target = anchor.strip().lower().replace(" ", "-")
    for line in text.splitlines():
        if line.strip().startswith("#"):
            heading = re.sub(r"^#+\s*", "", line).strip().lower()
            heading = re.sub(r"[^\w\s-]", "", heading).strip().replace(" ", "-")
            if heading == target:
                return True
    return False


def check(paths: Iterable[Path]) -> dict:
    internal = 0
    external = 0
    broken = []
    for path in paths:
        text = path.read_text(encoding="utf-8", errors="replace")
        for raw in LINK.findall(text):
            value = raw.strip().split()[0] if raw.strip() else ""
            if not value or EXTERNAL.match(value):
                if EXTERNAL.match(value):
                    external += 1
                continue
            file_part, _, anchor = value.partition("#")
            internal += 1
            if file_part:
                resolved = (path.parent / file_part).resolve()
                if not resolved.exists():
                    broken.append(f"{path.relative_to(ROOT)} -> {value} (missing file)")
                    continue
                if anchor and resolved.suffix.lower() == ".md" and not anchor_ok(
                    resolved.read_text(encoding="utf-8", errors="replace"), anchor
                ):
                    broken.append(f"{path.relative_to(ROOT)} -> {value} (missing anchor)")
            elif anchor and not anchor_ok(text, anchor):
                broken.append(f"{path.relative_to(ROOT)} -> {value} (missing anchor)")
    return {"checker": "hcs_link_check/1", "internal": internal, "external_reported": external,
            "broken": broken, "passed": not broken}


def main(argv: Optional[Iterable[str]] = None) -> int:
    parser = argparse.ArgumentParser(description="HCSUDA internal link checker")
    parser.add_argument("--docs-only", action="store_true")
    args = parser.parse_args(list(argv) if argv is not None else None)
    paths = [ROOT / "README.md"]
    paths += sorted((ROOT / "docs").rglob("*.md"))
    if args.docs_only:
        paths = [p for p in paths if p.name != "README.md"]
    result = check(paths)
    print(result)
    return 0 if result["passed"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
