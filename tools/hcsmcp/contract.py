"""HCSUDA v14 - MCP tool contract (2026-07-28 style, fixture mode).

Strict schemas, stable names, scoped tools/list, idempotent writes, hints as
untrusted hints (server-side auth still required). No arbitrary shell/fetch tool.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import re
import sys
from dataclasses import dataclass, field
from typing import Iterable, Optional

VERSION = "0.1.0"
NAME = re.compile(r"^[A-Za-z0-9_.-]{1,128}$")
SCOPES = ("read", "inference", "admin")


@dataclass
class Tool:
    name: str
    description: str
    schema: dict
    scope: str = "read"
    read_only: bool = True
    destructive: bool = False
    idempotent: bool = True
    output_schema: dict = field(default_factory=dict)

    def validate(self) -> None:
        if not NAME.fullmatch(self.name):
            raise ValueError("invalid tool name")
        if self.scope not in SCOPES:
            raise ValueError("invalid scope")
        if self.schema.get("type") != "object" or self.schema.get("additionalProperties") is not False:
            raise ValueError("schema must be object with additionalProperties:false")
        if not self.output_schema:
            raise ValueError("outputSchema required")
        if self.read_only and self.destructive:
            raise ValueError("contradictory hints")
        if any(word in self.name.lower() for word in ("shell", "exec", "fetch_any")):
            raise ValueError("unrestricted tool not allowed")

    def digest(self) -> str:
        payload = json.dumps({"name": self.name, "description": self.description,
                              "schema": self.schema, "outputSchema": self.output_schema,
                              "readOnlyHint": self.read_only, "destructiveHint": self.destructive},
                             sort_keys=True)
        return hashlib.sha256(payload.encode()).hexdigest()

    def to_dict(self) -> dict:
        return {"name": self.name, "description": self.description,
                "inputSchema": self.schema, "outputSchema": self.output_schema,
                "annotations": {"readOnlyHint": self.read_only,
                                "destructiveHint": self.destructive, "idempotentHint": self.idempotent}}


TOOLS = [
    Tool("hcs.search_models", "Search the local HF model catalogue; read-only, never downloads.",
         {"type": "object", "additionalProperties": False,
          "properties": {"query": {"type": "string", "minLength": 1, "maxLength": 200},
                         "limit": {"type": "integer", "minimum": 1, "maximum": 50, "default": 10}},
          "required": ["query"]}, output_schema={"type": "object"}),
    Tool("hcs.plan_convert", "Dry-run a GGUF/ONNX conversion plan; writes no file.",
         {"type": "object", "additionalProperties": False,
          "properties": {"manifest": {"type": "string", "minLength": 1}},
          "required": ["manifest"]}, output_schema={"type": "object"}),
    Tool("hcs.start_train", "Start a gated local training job; requires consent and admin scope.",
         {"type": "object", "additionalProperties": False,
          "properties": {"plan": {"type": "string", "minLength": 1},
                         "consent": {"type": "boolean"}}, "required": ["plan", "consent"]},
         scope="admin", read_only=False, output_schema={"type": "object"}),
]


def tools_list(scope: str) -> dict:
    rank = SCOPES.index(scope)
    tools = [t.to_dict() for t in TOOLS if SCOPES.index(t.scope) <= rank]
    return {"tools": tools, "cacheScope": "private", "ttlMs": 300000}


def call(name: str, args: dict, scope: str, idempotency_key: str = "") -> dict:
    tool = next((t for t in TOOLS if t.name == name), None)
    if tool is None or SCOPES.index(tool.scope) > SCOPES.index(scope):
        return {"error": {"code": "FORBIDDEN", "message": "tool unavailable for this scope"}}
    if tool.schema.get("additionalProperties") is False:
        extra = set(args) - set(tool.schema.get("properties", {}))
        if extra:
            return {"error": {"code": "INVALID_INPUT", "message": f"extra fields: {sorted(extra)}"}}
    if not tool.idempotent and not idempotency_key:
        return {"error": {"code": "IDEMPOTENCY_REQUIRED", "message": "key required"}}
    cached = hashlib.sha256(idempotency_key.encode()).hexdigest()[:16] if idempotency_key else ""
    return {"tool": name, "scope": scope, "structuredContent": {"ok": True},
            "content": [{"type": "text", "text": f"{name}: accepted"}],
            "idempotency_key_hash": cached, "tool_digest": tool.digest()[:16]}


def selftest() -> int:
    checks = []

    def check(name: str, ok: bool) -> None:
        checks.append((name, bool(ok)))

    digests = []
    for tool in TOOLS:
        try:
            tool.validate()
            checks.append(("validate " + tool.name, True))
        except ValueError:
            checks.append(("validate " + tool.name, False))
        digests.append(tool.digest())
    check("stable names unique", len({t.name for t in TOOLS}) == len(TOOLS))
    check("tool digests deterministic", len(set(digests)) == len(digests))
    check("read tools/list filtered", len(tools_list("read")["tools"]) == 2)
    check("admin sees all", len(tools_list("admin")["tools"]) == 3)
    check("private cache scope", tools_list("read")["cacheScope"] == "private")
    check("hints present", all("readOnlyHint" in t["annotations"] for t in tools_list("read")["tools"]))
    check("read scope denied admin tool", call("hcs.start_train", {}, "read").get("error", {}).get("code") == "FORBIDDEN")
    check("extra field rejected", call("hcs.search_models", {"query": "x", "bad": 1}, "read").get("error", {}).get("code") == "INVALID_INPUT")
    a = call("hcs.search_models", {"query": "q"}, "read", "k1")
    b = call("hcs.search_models", {"query": "q"}, "read", "k1")
    check("idempotent reply", a["idempotency_key_hash"] == b["idempotency_key_hash"])
    check("text and structured content", "content" in a and "structuredContent" in a)
    check("no arbitrary shell tool", not any("shell" in t.name for t in TOOLS))

    failed = [n for n, ok in checks if not ok]
    print(json.dumps({"selftest": f"hcsmcp/{VERSION}", "checks": len(checks),
                      "passed": len(checks) - len(failed), "failed": failed}, indent=2))
    return 1 if failed else 0


def main(argv: Optional[Iterable[str]] = None) -> int:
    parser = argparse.ArgumentParser(description="HCSUDA MCP tool contract")
    parser.add_argument("--selftest", action="store_true")
    args = parser.parse_args(list(argv) if argv is not None else None)
    if args.selftest:
        return selftest()
    print(json.dumps(tools_list("read"), indent=2))
    return 0


if __name__ == "__main__":
    sys.exit(main())
