#!/usr/bin/env python3
"""V29-005: offline validator for the local SKILL.md registry.

Progressive disclosure contract: each skill has a SKILL.md with YAML
frontmatter containing a non-empty name and description. Only metadata is
loaded for routing; the body is read on demand by the agent. No network,
no execution of skill content, no remote HTML.
"""

from __future__ import annotations

import json
import pathlib
import sys


def parse_frontmatter(text: str) -> dict[str, str]:
    lines = text.splitlines()
    if not lines or lines[0].strip() != "---":
        raise ValueError("missing opening ---")
    end = None
    for index in range(1, len(lines)):
        if lines[index].strip() == "---":
            end = index
            break
    if end is None:
        raise ValueError("missing closing ---")
    fields: dict[str, str] = {}
    for line in lines[1:end]:
        if ":" not in line:
            continue
        key, value = line.split(":", 1)
        fields[key.strip()] = value.strip()
    return fields


def main() -> int:
    root = pathlib.Path(__file__).resolve().parent.parent / "skills"
    if not root.is_dir():
        print(json.dumps({"ok": False, "error": "skills directory missing"}))
        return 2
    entries = []
    for skill in sorted(root.iterdir()):
        path = skill / "SKILL.md"
        if not skill.is_dir() or not path.is_file():
            continue
        try:
            fields = parse_frontmatter(path.read_text(encoding="utf-8"))
        except (OSError, ValueError) as exc:
            print(json.dumps({"ok": False, "skill": skill.name, "error": str(exc)}))
            return 2
        name = fields.get("name", "")
        description = fields.get("description", "")
        if not name or not description or len(description) < 20:
            print(json.dumps({"ok": False, "skill": skill.name,
                              "error": "name/description required (description >= 20 chars)"}))
            return 2
        entries.append({"name": name, "description": description,
                        "path": str(path.relative_to(root.parent)).replace("\\", "/")})
    if not entries:
        print(json.dumps({"ok": False, "error": "no SKILL.md found"}))
        return 2
    print(json.dumps({"ok": True, "result": "SKILLS_REGISTRY_PASS",
                      "count": len(entries), "skills": entries}))
    return 0


if __name__ == "__main__":
    sys.exit(main())
