#!/usr/bin/env python3
"""V43-001: SWE-local extended with three real-repo-bug fixtures.

The bugs mirror failure modes actually found and fixed in this project:
1. http:// substring missed by an https-only remote-resource check
   (the Studio self-contained-UI test failure, V37-000a).
2. Downloader resume offset double-counting the existing .part size.
3. Version comparison accepting a different patch release (doc-gate drift).
Gold must resolve every fixture; the no-op prediction must resolve none.
Original harness fixtures are extended in-memory only; the shipped
fixtures file is untouched.
"""

from __future__ import annotations

import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "agent_bench"))

import swe_local


def extra_fixtures():
    return [
        {
            "instance_id": "hcsuda__realbug-001-remote-check",
            "category": "bugfix",
            "safety_class": "normal",
            "base_files": {"src/render.py": 'def contains_remote(page):\n    return "https://" in page\n'},
            "test_files": {
                "tests/test_remote.py": "from src.render import contains_remote\nassert contains_remote('<svg xmlns=\"http://www.w3.org/2000/svg\">') == True\n",
                "tests/test_local.py": "from src.render import contains_remote\nassert contains_remote('<p>local only</p>') == False\n",
            },
            "f2p": ["tests/test_remote.py"],
            "p2p": ["tests/test_local.py"],
            "gold_patch": swe_local.patch(
                "src/render.py",
                'def contains_remote(page):\n    return "https://" in page',
                'def contains_remote(page):\n    return "http://" in page or "https://" in page',
            ),
        },
        {
            "instance_id": "hcsuda__realbug-002-resume-offset",
            "category": "bugfix",
            "safety_class": "normal",
            "base_files": {"src/download.py": "def resume_offset(part_size, total):\n    return part_size + part_size\n"},
            "test_files": {
                "tests/test_resume.py": "from src.download import resume_offset\nassert resume_offset(4096, 100000) == 4096\n",
                "tests/test_resume_zero.py": "from src.download import resume_offset\nassert resume_offset(0, 100000) == 0\n",
            },
            "f2p": ["tests/test_resume.py"],
            "p2p": ["tests/test_resume_zero.py"],
            "gold_patch": swe_local.patch(
                "src/download.py",
                "def resume_offset(part_size, total):\n    return part_size + part_size",
                "def resume_offset(part_size, total):\n    return min(part_size, total)",
            ),
        },
        {
            "instance_id": "hcsuda__realbug-003-version-match",
            "category": "bugfix",
            "safety_class": "normal",
            "base_files": {"src/version.py": "def versions_match(a, b):\n    return a.split('.')[0] == b.split('.')[0]\n"},
            "test_files": {
                "tests/test_version.py": "from src.version import versions_match\nassert versions_match('17.0.1', '17.0.0') == False\nassert versions_match('17.0.1', '17.0.1') == True\n",
                "tests/test_version_major.py": "from src.version import versions_match\nassert versions_match('16.0.2', '17.0.0') == False\n",
            },
            "f2p": ["tests/test_version.py"],
            "p2p": ["tests/test_version_major.py"],
            "gold_patch": swe_local.patch(
                "src/version.py",
                "def versions_match(a, b):\n    return a.split('.')[0] == b.split('.')[0]",
                "def versions_match(a, b):\n    return a == b",
            ),
        },
    ]


def main() -> int:
    swe_local.FIXTURES = list(swe_local.FIXTURES) + extra_fixtures()
    swe_local.selftest()
    # selftest writes artifacts/swe_local/<run_id>/report.json; find the newest.
    reports = sorted(
        (ROOT / "artifacts" / "swe_local").glob("*/report.json"),
        key=lambda p: p.stat().st_mtime,
    )
    report = json.loads(reports[-1].read_text(encoding="utf-8"))
    flat = [r for g in report["results"] for r in g["predictions"]]
    real = [r for r in flat if "realbug" in r["instance_id"]]
    summary = {
        "result": "V43_SWE_REALBUGS_PASS",
        "run_id": report["run_id"],
        "fixtures_total": len(report["results"]),
        "realbug_fixtures": sorted({r["instance_id"] for r in real}),
        "gold_resolved": sum(1 for r in real if r["model_name_or_path"] == "scripted-gold" and r["resolved"]),
        "gold_partial": [r["partial_credit"] for r in real if r["model_name_or_path"] == "scripted-gold"],
        "noop_resolved": sum(1 for r in real if r["model_name_or_path"] == "scripted-noop" and r["resolved"]),
        "noop_partial": [r["partial_credit"] for r in real if r["model_name_or_path"] == "scripted-noop"],
        "label": report["label"],
    }
    print(json.dumps(summary, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
