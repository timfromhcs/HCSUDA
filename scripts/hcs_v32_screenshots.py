#!/usr/bin/env python3
"""V32-011: inventory all screenshots and build a local viewable gallery."""

from __future__ import annotations

import base64
import hashlib
import html
import json
import pathlib

ROOT = pathlib.Path(__file__).resolve().parent.parent
SHOTS = ROOT / "docs" / "screenshots"
OUT = ROOT / "docs" / "v32"
CURRENT = {"v31", "v27"}


def main() -> int:
    if not SHOTS.is_dir():
        print(json.dumps({"ok": False, "error": "SCREENSHOTS_DIR_MISSING"}))
        return 2
    entries = []
    for path in sorted(SHOTS.rglob("*")):
        if not path.is_file() or path.suffix.lower() not in {".png", ".jpg", ".jpeg", ".bmp", ".webp"}:
            continue
        scope = "current" if path.parent.name in CURRENT else "historical"
        entries.append({
            "path": str(path.relative_to(ROOT)).replace("\\", "/"),
            "name": path.name,
            "bytes": path.stat().st_size,
            "sha256": hashlib.sha256(path.read_bytes()).hexdigest(),
            "scope": scope,
        })
    (OUT / "screenshots.json").write_text(json.dumps({"ok": True, "count": len(entries),
        "entries": entries}, indent=2), encoding="utf-8")
    cards = []
    for item in entries:
        rel = html.escape("../" + item["path"])
        badge = "CURRENT" if item["scope"] == "current" else "HISTORICAL"
        cards.append(
            '<figure><img loading="lazy" src="' + rel + '" alt="' + html.escape(item["name"]) + '">'
            '<figcaption><strong>' + badge + '</strong> ' + html.escape(item["name"]) + '<br>'
            + str(item["bytes"]) + ' B · ' + item["sha256"][:16] + '</figcaption></figure>')
    doc = """<!doctype html><html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>HCSUDA V32 screenshot gallery</title>
<style>
body{font:14px system-ui,sans-serif;margin:16px;background:#0b1020;color:#e8ecf8}
h1{font-size:20px}.grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(260px,1fr));gap:14px}
figure{margin:0;border:1px solid #2a3556;border-radius:10px;padding:8px;background:#121a30}
img{width:100%;height:160px;object-fit:contain;background:#05070f;border-radius:6px}
figcaption{font-size:11px;line-height:1.5;margin-top:6px;color:#b9c4e0}
strong{color:#5ee0c8}
</style></head><body><h1>HCSUDA V32 — screenshot gallery</h1>
<p>Current: v27 + v31. Everything else is historical. Hashes from screenshots.json.</p>
<div class="grid">""" + "".join(cards) + "</div></body></html>"
    (OUT / "SCREENSHOTS.html").write_text(doc, encoding="utf-8")
    print(json.dumps({"ok": True, "result": "V32_SCREENSHOTS_PASS", "count": len(entries),
                      "current": sum(1 for e in entries if e["scope"] == "current"),
                      "gallery": "docs/v32/SCREENSHOTS.html"}))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
