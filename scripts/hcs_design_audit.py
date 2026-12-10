#!/usr/bin/env python3
"""HCSUDA v13.1 - Studio/Mobile design audit (static, no browser required)."""

from __future__ import annotations

import argparse
import json
import re
from pathlib import Path
from typing import Iterable, Optional

ROOT = Path(__file__).resolve().parents[1]
DESIGN = ROOT / "docs" / "v13" / "DESIGN.md"
INDEX = ROOT / "src" / "api" / "rest" / "studio" / "index.html"
CSS = ROOT / "src" / "api" / "rest" / "studio" / "studio.css"
TOKENS = ("--background", "--foreground", "--card", "--popover", "--primary",
          "--muted-foreground", "--border", "--radius", "--success", "--warning")
ICONS = ("home", "chat", "code", "files", "terminal", "browser", "search", "models",
         "train", "convert", "agent", "skills", "mcp", "settings", "shield",
         "download", "cancel", "check", "warning", "chevron", "play", "stop",
         "send", "attach", "theme", "github", "huggingface", "drive", "termux",
         "phone", "desktop")


def audit() -> dict:
    design = DESIGN.read_text(encoding="utf-8")
    index = INDEX.read_text(encoding="utf-8")
    css = CSS.read_text(encoding="utf-8")
    checks = []

    def check(name: str, ok: bool) -> None:
        checks.append({"name": name, "ok": bool(ok)})

    missing_tokens = [t for t in TOKENS if t not in design]
    check("design tokens documented", not missing_tokens)
    missing_icons = [i for i in ICONS if i not in design]
    check("embedded icon names documented", not missing_icons)
    check("a11y live regions >= 6", index.count('aria-live="polite"') >= 6)
    check("icon buttons labelled", index.count("aria-label=") >= 3)
    check("reduced motion in css", "prefers-reduced-motion" in css)
    check("tabular numbers in css", "tabular-nums" in css or "tabular-nums" in index)
    external_assets = re.findall(r'<(?:script|link|img)[^>]+(?:src|href)="https?://', index)
    check("no external UI assets", not external_assets)
    check("same-origin canvas link", 'href="/ui/canvas"' in index)
    check("typed icon contract", "currentColor" in design and "aria-label" in design)
    failed = [c["name"] for c in checks if not c["ok"]]
    return {"audit": "hcs_design/1", "checks": len(checks),
            "passed": len(checks) - len(failed), "failed": failed,
            "missing_tokens": missing_tokens, "missing_icons": missing_icons,
            "external_assets": external_assets}


def main(argv: Optional[Iterable[str]] = None) -> int:
    parser = argparse.ArgumentParser(description="HCSUDA design audit")
    parser.add_argument("--json", action="store_true")
    args = parser.parse_args(list(argv) if argv is not None else None)
    result = audit()
    print(json.dumps(result, indent=2))
    return 0 if not result["failed"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
