#!/usr/bin/env python3
"""V32-007: canonical, allowlisted CLI tool-call envelope validator.

No raw shell is ever invoked from model output. A call is accepted only when
its JSON matches the strict schema, its tool is in the allowlist, its arguments
match that tool's schema, and its path arguments stay inside the workspace.
"""

from __future__ import annotations

import hashlib
import json
import pathlib
import re
import sys

WORKSPACE = pathlib.Path(r"D:\HCSUDA").resolve()
TOOLS = {
    "hcsuda_status": {"type": "object", "properties": {}, "additionalProperties": False},
    "hcsbench_probe": {"type": "object", "properties": {
        "shape": {"type": "string", "enum": ["cpu", "vulkan"]}},
        "required": ["shape"], "additionalProperties": False},
    "rea_fs_read": {"type": "object", "properties": {
        "path": {"type": "string", "pattern": "^[A-Za-z0-9_./\\\\-]+$"}},
        "required": ["path"], "additionalProperties": False},
}


def validate(call: dict) -> tuple[bool, str]:
    if not isinstance(call, dict):
        return False, "NOT_OBJECT"
    if set(call) != {"tool", "arguments", "lang", "trace_id"}:
        return False, "ENVELOPE_KEYS"
    if call["tool"] not in TOOLS:
        return False, "TOOL_NOT_ALLOWLISTED"
    if call["lang"] not in ("en", "de"):
        return False, "LANG_INVALID"
    if not re.fullmatch(r"[a-f0-9]{16,64}", str(call["trace_id"])):
        return False, "TRACE_INVALID"
    schema = TOOLS[call["tool"]]
    args = call["arguments"]
    if not isinstance(args, dict):
        return False, "ARGS_NOT_OBJECT"
    if set(schema.get("required", [])) - set(args):
        return False, "REQUIRED_ARG_MISSING"
    if schema.get("additionalProperties") is False and set(args) - set(schema["properties"]):
        return False, "EXTRA_ARG"
    for key, value in args.items():
        prop = schema["properties"][key]
        if prop["type"] == "string" and not isinstance(value, str):
            return False, "ARG_TYPE"
        if "enum" in prop and value not in prop["enum"]:
            return False, "ARG_ENUM"
        if "pattern" in prop and not re.fullmatch(prop["pattern"], value):
            return False, "ARG_PATTERN"
        if key == "path":
            target = (WORKSPACE / value).resolve()
            if WORKSPACE not in target.parents and target != WORKSPACE:
                return False, "PATH_ESCAPE"
    return True, "VALID"


def main() -> int:
    valid = {"tool": "hcsbench_probe", "arguments": {"shape": "cpu"},
             "lang": "de", "trace_id": "0123456789abcdef"}
    bad = [
        {**valid, "tool": "rm_rf"},
        {**valid, "lang": "fr"},
        {**valid, "arguments": {"shape": "cuda"}},
        {**valid, "arguments": {"shape": "cpu", "extra": 1}},
        {**valid, "trace_id": "short"},
        {**valid, "tool": "rea_fs_read", "arguments": {"path": "../../Windows/System32"}},
    ]
    accepted = validate(valid)
    rejected = [validate(call) for call in bad]
    result = {
        "ok": bool(accepted[0]) and all(not item[0] for item in rejected),
        "result": "V32_TOOL_CONTRACT_PASS" if bool(accepted[0]) and all(not item[0] for item in rejected)
                  else "V32_TOOL_CONTRACT_FAIL",
        "allowlisted_tools": sorted(TOOLS),
        "raw_shell": False,
        "executed_tools": 0,
        "valid_case": {"verdict": accepted[1],
                       "digest": hashlib.sha256(json.dumps(valid, sort_keys=True).encode()).hexdigest()},
        "rejected_cases": [item[1] for item in rejected],
    }
    print(json.dumps(result))
    return 0 if result["ok"] else 2


if __name__ == "__main__":
    sys.exit(main())
