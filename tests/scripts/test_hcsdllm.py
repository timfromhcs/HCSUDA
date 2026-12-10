#!/usr/bin/env python3
"""HCSUDA V25.3 - regression test for the local dLLM facade and canvas."""

from __future__ import annotations

import json
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SERVER = ROOT / "tools" / "hcsdllm" / "server.py"
CANVAS = ROOT / "tools" / "hcsdllm" / "canvas_player.html"


def main() -> int:
    checks = []

    def check(name: str, ok: bool) -> None:
        checks.append((name, bool(ok)))

    result = subprocess.run([sys.executable, str(SERVER), "--selftest"],
                            cwd=str(ROOT), capture_output=True, text=True, timeout=60)
    check("selftest exit 0", result.returncode == 0)
    try:
        payload = json.loads(result.stdout)
    except ValueError:
        payload = {}
    check("selftest 20 checks", payload.get("checks") == 20)
    check("selftest all passed", payload.get("passed") == 20 and not payload.get("failed"))

    html = CANVAS.read_text(encoding="utf-8")
    check("canvas self-contained", "<script>" in html and "http://" not in html
          and "https://" not in html)
    check("canvas synthetic badge", "synthetic" in html.lower())
    check("canvas scrub/replay", 'id="scrub"' in html and 'id="replay"' in html)
    check("canvas a11y live", html.count('aria-live="polite"') >= 2)
    check("canvas reduced motion", "prefers-reduced-motion" in html)
    check("canvas tokens", "var(--accent)" in html)

    failed = [name for name, ok in checks if not ok]
    print(json.dumps({"test": "test_hcsdllm", "checks": len(checks),
                      "passed": len(checks) - len(failed), "failed": failed}, indent=2))
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
