"""HCSUDA v13 - shared agent core (goal/resume/two-plane/approvals).

Same contract for Desktop and Mobile: goal with parts and budget, resume state,
per-tool Allow/Ask/Deny, and a proposer plane that cannot edit gates/.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import sys
from dataclasses import asdict, dataclass, field
from typing import Iterable, Optional

VERSION = "0.1.0"
APPROVALS = ("allow", "ask", "deny")
GATE_PREFIX = "gates/"


class AgentError(ValueError):
    def __init__(self, code: str, message: str) -> None:
        super().__init__(f"{code}: {message}")
        self.code = code
        self.message = message


@dataclass
class Goal:
    title: str
    parts: list
    budget: int = 100
    step: int = 0
    done: bool = False

    def next_part(self) -> Optional[str]:
        return self.parts[self.step] if self.step < len(self.parts) else None

    def advance(self) -> None:
        if self.step >= len(self.parts):
            self.done = True
            return
        self.step += 1
        if self.step >= len(self.parts) or self.step >= self.budget:
            self.done = True

    def to_dict(self) -> dict:
        return {**asdict(self), "next": self.next_part()}


@dataclass
class ToolCall:
    name: str
    policy: str = "ask"
    path: str = ""

    def authorize(self, explicit: str) -> str:
        if self.policy not in APPROVALS:
            raise AgentError("POLICY_INVALID", self.policy)
        if self.policy == "deny":
            return "denied"
        if self.policy == "allow":
            return "allowed"
        if explicit == "allow":
            return "allowed"
        if explicit == "deny":
            return "denied"
        return "ask"


def proposer_diff(paths: Iterable[str], before: dict, after: dict) -> dict:
    changed = [p for p in paths if before.get(p) != after.get(p)]
    forbidden = [p for p in changed if p.startswith(GATE_PREFIX) or p.endswith("/gates.json")]
    return {
        "changed": sorted(changed),
        "gate_edits": sorted(forbidden),
        "promotable": not forbidden and bool(changed),
        "digest": hashlib.sha256(json.dumps(sorted(changed)).encode()).hexdigest()[:16],
    }


def selftest() -> int:
    checks = []

    def check(name: str, ok: bool) -> None:
        checks.append((name, bool(ok)))

    g = Goal("ship v13", ["plan", "build", "release"], budget=3)
    check("goal resumes", g.next_part() == "plan")
    g.advance()
    check("goal advances", g.next_part() == "build" and g.step == 1)
    g.advance(); g.advance()
    check("goal finishes", g.done and g.next_part() is None)
    check("allow tool", ToolCall("read_file", "allow").authorize("") == "allowed")
    check("deny tool", ToolCall("shell", "deny").authorize("allow") == "denied")
    check("ask tool", ToolCall("write_file", "ask").authorize("") == "ask")
    check("explicit allow", ToolCall("write_file", "ask").authorize("allow") == "allowed")
    diff = proposer_diff(["src/a.py", "gates/gate.json"], {}, {"src/a.py": "1", "gates/gate.json": "2"})
    check("gate edit blocked", diff["gate_edits"] == ["gates/gate.json"] and not diff["promotable"])
    ok = proposer_diff(["src/a.py"], {}, {"src/a.py": "1"})
    check("clean proposer promotable", ok["promotable"] and len(ok["digest"]) == 16)
    budget = Goal("x", ["a", "b"], budget=1)
    budget.advance()
    check("budget cap", budget.done)

    failed = [n for n, ok in checks if not ok]
    print(json.dumps({"selftest": f"hcsagent/{VERSION}", "checks": len(checks),
                      "passed": len(checks) - len(failed), "failed": failed}, indent=2))
    return 1 if failed else 0


def main(argv: Optional[Iterable[str]] = None) -> int:
    parser = argparse.ArgumentParser(description="HCSUDA shared agent core")
    parser.add_argument("--selftest", action="store_true")
    args = parser.parse_args(list(argv) if argv is not None else None)
    if args.selftest:
        return selftest()
    print(json.dumps(Goal("example", ["plan"]).to_dict(), indent=2))
    return 0


if __name__ == "__main__":
    sys.exit(main())
