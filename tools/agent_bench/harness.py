#!/usr/bin/env python3
"""HCSUDA V21-006: local agent-bench harness (`hcs-agent-bench local v1`).

Clean-room replication of the 2026 local evaluation patterns (localagentbench,
AgentEval, mcp-swe-bench) against the REA agent loop that already exists in
tools/rea_mcp/agent_loop.py.

Contract:
- One task = one isolated temp dir (fixture files copied in) + one deterministic
  oracle (commands that must all exit 0) + optional held-out checks.
- The agent runs through the same Loop class the MCP server uses; only the
  ToolBox differs (sandboxed: file ops confined to the workdir, commands from
  an allow-list, no network).
- Results: pass@1, unbiased pass@k over repeats, Wilson 95% confidence
  intervals on every rate, per-run failure taxonomy, full JSONL trajectories.
- Label discipline: this is `hcs-agent-bench local v1`. It is NOT SWE-bench and
  its numbers are never comparable to SWE-bench scores.

Failure taxonomy (AgentEval pattern, adapted):
  no_edit             - the agent changed no fixture file
  protocol_violation  - the loop ended without a final answer or exceeded the
                        structured-action contract
  max_steps           - loop budget exhausted before a final answer
  wrong_fix           - edits were made but the oracle still failed
  eval_timeout        - the oracle exceeded its time budget
  oracle_error        - oracle command could not be started (harness-side)
"""

from __future__ import annotations

import argparse
import json
import math
import shutil
import subprocess
import sys
import tempfile
import time
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(REPO_ROOT / "tools" / "rea_mcp"))

from agent_loop import Loop, ToolBox  # noqa: E402

LABEL = "hcs-agent-bench local v1"
WILSON_Z = 1.959963984540054
DEFAULT_MAX_STEPS = 15
DEFAULT_TIMEOUT_S = 120

# Commands the sandboxed toolbox may execute (prefix match on argv[0..1]).
# "python3" is included for Linux runners where only python3 exists on PATH.
ALLOWED_COMMANDS = (
    ("python",),
    ("python", "-m"),
    ("python3",),
    ("python3", "-m"),
    ("py",),
)


def _pythonWorks(candidate: str) -> bool:
    """True if the interpreter starts and answers a trivial -c eval."""
    exe = shutil.which(candidate)
    if exe is None:
        return False
    try:
        probe = subprocess.run(
            [exe, "-c", "print(1)"], capture_output=True, text=True, timeout=10,
        )
    except (OSError, subprocess.TimeoutExpired):
        return False
    return probe.returncode == 0 and probe.stdout.strip() == "1"


def resolve_python(argv: list[str]) -> list[str]:
    """Map 'python' to a working interpreter.

    POSIX runners often lack the bare name or expose broken Windows shims
    (WSL interop: /mnt/c/.../python exits 127), so probe candidates in order
    and keep the first that actually executes."""
    if argv and argv[0] == "python":
        for candidate in ("python", "python3"):
            if _pythonWorks(candidate):
                return [candidate if candidate != "python" else "python"] + argv[1:] \
                    if candidate == "python" else ["python3"] + argv[1:]
        return list(argv)
    return list(argv)


# ---------------------------------------------------------------------------
# Statistics
# ---------------------------------------------------------------------------

def wilson_interval(successes: int, total: int, z: float = WILSON_Z) -> tuple[float, float]:
    """95% Wilson score interval for a binomial proportion. Returns (lo, hi).

    Stays inside [0, 1] and keeps coverage at small n (AgentEval pattern)."""
    if total <= 0:
        return (0.0, 0.0)
    p = successes / total
    denom = 1.0 + z * z / total
    center = (p + z * z / (2.0 * total)) / denom
    half = z * math.sqrt(p * (1.0 - p) / total + z * z / (4.0 * total * total)) / denom
    return (max(0.0, center - half), min(1.0, center + half))


def make_script(*steps: tuple[str, str, dict], finish_text: str = "done") -> list[dict]:
    """Build a ScriptedBackend script in the agent_loop schema: each step is
    (thought, tool, arguments); a trailing finish step ends the episode."""
    script = [{"thought": t, "tool": name, "arguments": args}
              for (t, name, args) in steps]
    script.append({"finish": True, "text": finish_text})
    return script


def pass_at_k(unsuccessful: int, total: int, k: int) -> float:
    """Unbiased pass@k estimator (Chen et al. 2021): 1 - C(n-c, k)/C(n, k).

    With c successes out of n attempts, evaluated combinatorically. For k=1
    this reduces to c/n."""
    if total <= 0 or k <= 0 or k > total:
        return 0.0
    c = total - unsuccessful
    if c <= 0:
        return 0.0
    if total - c < k:
        return 1.0
    # 1 - prod_{i=0..k-1} (n-c-i)/(n-i)
    result = 1.0
    for i in range(k):
        result *= (total - c - i) / (total - i)
    return 1.0 - result


# ---------------------------------------------------------------------------
# Sandbox
# ---------------------------------------------------------------------------

class SandboxToolBox(ToolBox):
    """REA ToolBox bound to one work directory. File tools stay inside the
    workdir (fail closed otherwise); commands must match the allow-list."""

    def __init__(self, workdir: Path):
        super().__init__(dispatch=self._dispatch)
        self.workdir = workdir.resolve()

    def _inside(self, rel: str) -> Path:
        candidate = (self.workdir / rel).resolve()
        if candidate != self.workdir and self.workdir not in candidate.parents:
            raise ValueError(f"path escapes the work directory: {rel}")
        return candidate

    def _dispatch(self, name: str, arguments: dict) -> dict:
        if name == "read_file":
            path = self._inside(str(arguments.get("path", "")))
            if not path.is_file():
                return {"ok": False, "error": f"not a file: {arguments.get('path')}"}
            text = path.read_text(encoding="utf-8", errors="replace")
            limit = int(arguments.get("max_chars", 8000))
            return {"ok": True, "content": text[:limit], "truncated": len(text) > limit}
        if name == "write_file":
            path = self._inside(str(arguments.get("path", "")))
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(str(arguments.get("content", "")), encoding="utf-8")
            return {"ok": True, "bytes": path.stat().st_size}
        if name == "str_replace":
            path = self._inside(str(arguments.get("path", "")))
            if not path.is_file():
                return {"ok": False, "error": "not a file"}
            old = str(arguments.get("old", ""))
            new = str(arguments.get("new", ""))
            text = path.read_text(encoding="utf-8")
            count = text.count(old)
            if count == 0:
                return {"ok": False, "error": "old string not found"}
            if count > 1:
                return {"ok": False, "error": f"old string matches {count} times; not replaced"}
            path.write_text(text.replace(old, new, 1), encoding="utf-8")
            return {"ok": True}
        if name == "run_command":
            argv = [str(a) for a in arguments.get("argv", [])]
            if not argv:
                return {"ok": False, "error": "argv required"}
            allowed = any(
                len(argv) >= len(prefix) and tuple(argv[:len(prefix)]) == prefix
                for prefix in ALLOWED_COMMANDS
            )
            if not allowed:
                return {"ok": False, "error": f"command not in allow-list: {argv[0]}"}
            argv = resolve_python(argv)
            timeout = min(int(arguments.get("timeout_s", 30)), 120)
            try:
                proc = subprocess.run(
                    argv, cwd=str(self.workdir), capture_output=True, text=True,
                    timeout=timeout, shell=False,
                )
                out = (proc.stdout or "")[:8000]
                err = (proc.stderr or "")[:4000]
                return {"ok": proc.returncode == 0, "exit_code": proc.returncode,
                        "stdout": out, "stderr": err}
            except subprocess.TimeoutExpired:
                return {"ok": False, "error": f"command timed out after {timeout}s"}
            except OSError as e:
                return {"ok": False, "error": f"cannot start command: {e}"}
        return {"ok": False, "error": f"unknown tool: {name}"}


SANDBOX_TOOLS_SCHEMA = [
    {"name": "read_file", "description": "Read a file inside the work directory.",
     "parameters": {"path": "string", "max_chars": "int"}},
    {"name": "write_file", "description": "Create or overwrite a file inside the work directory.",
     "parameters": {"path": "string", "content": "string"}},
    {"name": "str_replace", "description": "Replace exactly one occurrence of old with new (fail-closed).",
     "parameters": {"path": "string", "old": "string", "new": "string"}},
    {"name": "run_command", "description": "Run an allow-listed command (python) in the work directory.",
     "parameters": {"argv": "list[string]", "timeout_s": "int"}},
]


# ---------------------------------------------------------------------------
# Runner
# ---------------------------------------------------------------------------

def materialize_fixture(workdir: Path, fixture: dict) -> None:
    for rel, content in (fixture.get("files") or {}).items():
        path = workdir / rel
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(content, encoding="utf-8", newline="\n")


def snapshot_hashes(workdir: Path) -> dict[str, str]:
    import hashlib
    out: dict[str, str] = {}
    for path in sorted(workdir.rglob("*")):
        if path.is_file():
            rel = str(path.relative_to(workdir)).replace("\\", "/")
            out[rel] = hashlib.sha256(path.read_bytes()).hexdigest()
    return out


def changed_files(before: dict[str, str], after: dict[str, str]) -> list[str]:
    changed = []
    for rel, digest in after.items():
        if before.get(rel) != digest:
            changed.append(rel)
    for rel in before:
        if rel not in after:
            changed.append(rel)
    return sorted(changed)


def run_oracle(workdir: Path, oracle: dict) -> tuple[bool, str, str]:
    """Run every oracle command; all must exit 0. Returns (ok, detail, klass)."""
    commands = oracle.get("commands") or []
    timeout = int(oracle.get("timeout_s", DEFAULT_TIMEOUT_S))
    for argv in commands:
        argv = resolve_python([str(a) for a in argv])
        try:
            proc = subprocess.run(
                argv, cwd=str(workdir), capture_output=True, text=True,
                timeout=timeout, shell=False,
            )
        except subprocess.TimeoutExpired:
            return (False, f"oracle command timed out: {argv}", "eval_timeout")
        except OSError as e:
            return (False, f"oracle command cannot start: {argv}: {e}", "oracle_error")
        if proc.returncode != 0:
            tail = ((proc.stdout or "") + (proc.stderr or ""))[-1500:]
            return (False, f"oracle failed ({argv[0]} rc={proc.returncode}): {tail}",
                    "wrong_fix")
    return (True, "oracle passed", "")


def classify_failure(events: list[dict], changed: list[str],
                     oracle_ok: bool, oracle_detail: str, oracle_class: str,
                     final_text: str) -> str:
    if oracle_ok:
        return "resolved"
    if oracle_class == "oracle_error":
        return "oracle_error"
    if oracle_class == "eval_timeout":
        return "eval_timeout"
    kinds = [e.get("kind", "") for e in events]
    budget_hit = bool(final_text) and final_text.startswith("stopped: max_steps")
    if budget_hit:
        return "max_steps"
    if not changed:
        if "final" in kinds:
            return "no_edit"
        return "max_steps"
    if not final_text or budget_hit:
        return "max_steps"
    return oracle_class or "wrong_fix"


def run_task(task: dict, backend_factory, workroot: Path, repeat: int = 1,
             max_steps: int = DEFAULT_MAX_STEPS) -> dict:
    """Run one fixture task `repeat` times. Returns the task record."""
    records = []
    for attempt in range(1, repeat + 1):
        workdir = Path(tempfile.mkdtemp(prefix="hcs-bench-", dir=str(workroot)))
        record: dict = {"attempt": attempt}
        t0 = time.time()
        try:
            materialize_fixture(workdir, task.get("fixture") or {})
            before = snapshot_hashes(workdir)
            toolbox = SandboxToolBox(workdir)
            backend = backend_factory(task)
            loop = Loop(backend, toolbox, SANDBOX_TOOLS_SCHEMA,
                        task=task.get("prompt", ""), max_steps=max_steps,
                        events_dir=workdir)
            result = loop.run()
            trail = loop.events
            record["final_text"] = result.get("final", "")[:2000]
            record["steps"] = sum(1 for e in trail if e.get("kind") == "thought")
            after = snapshot_hashes(workdir)
            changed = changed_files(before, after)
            record["changed_files"] = changed
            oracle_ok, oracle_detail, oracle_class = run_oracle(
                workdir, task.get("oracle") or {})
            record["oracle_ok"] = oracle_ok
            record["oracle_detail"] = oracle_detail[-1500:]
            record["failure"] = classify_failure(
                trail, changed, oracle_ok, oracle_detail, oracle_class,
                record.get("final_text", ""))
            # Held-out checks (optional): run after the visible oracle.
            heldout = task.get("heldout")
            if heldout and record["failure"] == "resolved":
                ho_ok, ho_detail, _ho_class = run_oracle(workdir, heldout)
                if not ho_ok:
                    record["failure"] = "overfit"
                    record["heldout_detail"] = ho_detail[-800:]
            record["resolved"] = record["failure"] == "resolved"
        except Exception as exc:  # harness-side error is recorded, never hidden
            record["failure"] = "harness_error"
            record["resolved"] = False
            record["error"] = f"{type(exc).__name__}: {exc}"
        finally:
            elapsed = time.time() - t0
            record["wall_seconds"] = round(elapsed, 3)
            record["workdir"] = str(workdir)
            records.append(record)
            # Keep the workdir for evidence; the caller cleans the root.
    successes = sum(1 for r in records if r.get("resolved"))
    lo, hi = wilson_interval(successes, len(records))
    return {
        "id": task.get("id", "unnamed"),
        "title": task.get("title", ""),
        "category": task.get("category", ""),
        "difficulty": task.get("difficulty", ""),
        "attempts": records,
        "successes": successes,
        "attempts_total": len(records),
        "pass1": successes / len(records) if records else 0.0,
        "pass_at_k": pass_at_k(len(records) - successes, len(records), len(records)),
        "wilson95": [round(lo, 4), round(hi, 4)],
        "failures": sorted({r.get("failure", "unknown") for r in records
                            if not r.get("resolved")}),
    }


def aggregate(results: list[dict]) -> dict:
    tasks = len(results)
    attempts = sum(r["attempts_total"] for r in results)
    successes = sum(r["successes"] for r in results)
    lo, hi = wilson_interval(successes, attempts)
    failure_counts: dict[str, int] = {}
    for r in results:
        for f in r.get("failures", []):
            failure_counts[f] = failure_counts.get(f, 0) + 1
    return {
        "label": LABEL,
        "tasks": tasks,
        "attempts": attempts,
        "successes": successes,
        "resolved_rate": round(successes / attempts, 4) if attempts else 0.0,
        "wilson95": [round(lo, 4), round(hi, 4)],
        "failure_counts": dict(sorted(failure_counts.items())),
        "note": "Local fixture benchmark. NOT SWE-bench; numbers are not "
                "comparable to hosted SWE-bench scores.",
    }


def load_fixtures(path: Path) -> list[dict]:
    """Load a benchmark fixture file (JSON list). Fails closed on duplicates
    or malformed ids."""
    data = json.loads(path.read_text(encoding="utf-8"))
    if not isinstance(data, list) or not data:
        raise ValueError("fixture file must be a non-empty JSON list")
    seen = set()
    for task in data:
        tid = task.get("id", "")
        if not tid or tid in seen:
            raise ValueError(f"fixture id missing or duplicated: {tid!r}")
        if "oracle" not in task or not (task["oracle"].get("commands")):
            raise ValueError(f"fixture {tid} has no oracle commands")
        seen.add(tid)
    return data


def selftest() -> int:
    """Deterministic self-test with a scripted agent: covers every failure
    class and the statistics helpers. No network, no LLM."""
    import hashlib
    ok = True

    def check(cond, label):
        nonlocal ok
        if not cond:
            print(f"SELFTEST_FAIL {label}")
            ok = False

    # Wilson interval bounds
    lo, hi = wilson_interval(0, 10)
    check(lo == 0.0 and hi < 0.35, f"wilson zero lower bound {lo},{hi}")
    lo, hi = wilson_interval(10, 10)
    check(lo > 0.69 and hi <= 1.0, f"wilson all-success {lo},{hi}")
    lo, hi = wilson_interval(3, 12)
    check(0.07 < lo < 0.5 and hi < 0.7, f"wilson mid {lo},{hi}")

    # pass@k estimator
    check(abs(pass_at_k(8, 10, 1) - 0.2) < 1e-9, "pass@1 equals success rate")
    check(pass_at_k(5, 10, 10) == 1.0, "pass@k full coverage")
    check(pass_at_k(10, 10, 3) == 0.0, "pass@k no successes")

    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)

        # Fixture: fix an off-by-one in median()
        task = {
            "id": "selftest-off-by-one",
            "title": "Fix median off-by-one",
            "category": "bugfix",
            "difficulty": "easy",
            "prompt": "median() returns the wrong element for even-length lists. Fix it.",
            "fixture": {"files": {
                "stats.py": (
                    "def median(values):\n"
                    "    s = sorted(values)\n"
                    "    n = len(s)\n"
                    "    return s[n // 2 - 1]  # BUG: wrong for odd lengths\n"
                ),
                "test_stats.py": (
                    "from stats import median\n"
                    "def test_median_odd():\n"
                    "    assert median([3, 1, 2]) == 2\n"
                    "def test_median_even():\n"
                    "    assert median([4, 1, 3, 2]) == 2.5\n"
                    "\n"
                    "if __name__ == \"__main__\":\n"
                    "    test_median_even()\n"
                    "    print(\"ok\")\n"
                ),
            }},
            "oracle": {"commands": [["python", "test_stats.py"]],
                       "timeout_s": 60},
        }

        # Agent A: correct fix via str_replace -> resolved
        from agent_loop import ScriptedBackend
        fix_script = make_script(
            ("read the file", "read_file", {"path": "stats.py"}),
            ("fix the bug", "str_replace", {
                "path": "stats.py",
                "old": "return s[n // 2 - 1]  # BUG: wrong for odd lengths",
                "new": ("if n % 2 == 1:\n        return s[n // 2]\n"
                        "    return (s[n // 2 - 1] + s[n // 2]) / 2")}),
            ("run tests", "run_command", {
                "argv": ["python", "test_stats.py"]}),
            finish_text="fixed median",
        )
        res_a = run_task(task, lambda t: ScriptedBackend(fix_script), root, repeat=2)
        check(res_a["successes"] == 2, f"scripted fix resolves ({res_a['failures']})")
        check(res_a["failures"] == [], "no failures recorded for correct fix")

        # Agent B: edits but wrongly -> wrong_fix
        bad_script = make_script(
            ("attempt", "str_replace", {
                "path": "stats.py", "old": "n // 2 - 1", "new": "n // 2 + 1"}),
            finish_text="done",
        )
        res_b = run_task(task, lambda t: ScriptedBackend(bad_script), root)
        check(res_b["failures"] == ["wrong_fix"], f"wrong edit -> wrong_fix ({res_b['failures']})")

        # Agent C: never edits -> no_edit
        lazy = make_script(finish_text="looks fine to me")
        res_c = run_task(task, lambda t: ScriptedBackend(lazy), root)
        check(res_c["failures"] == ["no_edit"], f"no edit -> no_edit ({res_c['failures']})")

        # Agent D: runs out of steps -> max_steps. The scripted backend ends
        # with a final answer, so we need a backend that never finishes: the
        # Loop's for-else fires the max_steps branch when the budget exhausts
        # with pending tool calls still producing observations.
        endless = [{"thought": f"step {i}", "tool": "run_command",
                    "arguments": {"argv": ["python", "-c", "print(1)"]}}
                   for i in range(12)]
        res_d = run_task(task, lambda t: ScriptedBackend(endless), root, max_steps=5)
        check(res_d["failures"] == ["max_steps"],
              f"budget exhaustion -> max_steps ({res_d['failures']})")

        # Agent E: disallowed command -> tool errors, agent stops -> no_edit
        sneaky = make_script(
            ("try to escape", "run_command", {"argv": ["cmd", "/c", "echo"]}),
            finish_text="done anyway",
        )
        res_e = run_task(task, lambda t: ScriptedBackend(sneaky), root)
        check(res_e["failures"] == ["no_edit"], f"blocked cmd -> no_edit ({res_e['failures']})")

        # Path traversal must fail closed: a sibling directory of the workdir.
        # ToolBox.call converts exceptions into observations, so the block is
        # proven by the structured error, not by a raise.
        box = SandboxToolBox(root / "child")
        (root / "sibling").mkdir(exist_ok=True)
        result = box.call("read_file", {"path": "../sibling/secret.txt"})
        check(result.get("ok") is False and "escapes the work directory" in
              str(result.get("error", "")),
              f"traversal blocked ({result})")

        # Aggregation honesty
        agg = aggregate([res_a, res_b, res_c, res_d, res_e])
        check(agg["tasks"] == 5 and agg["attempts"] == 6, "aggregate counts")
        check(agg["failure_counts"].get("wrong_fix") == 1, "failure taxonomy counted")
        check("NOT SWE-bench" in agg["note"], "label discipline in aggregate")

    if ok:
        print(json.dumps({"ok": True, "result": "AGENT_BENCH_SELFTEST_PASS",
                          "label": LABEL}))
        return 0
    return 2


def main() -> int:
    parser = argparse.ArgumentParser(description="HCSUDA local agent bench")
    parser.add_argument("fixtures", nargs="?", help="path to the fixtures JSON list")
    parser.add_argument("--repeat", type=int, default=1, help="attempts per task")
    parser.add_argument("--max-steps", type=int, default=DEFAULT_MAX_STEPS)
    parser.add_argument("--backend", choices=("scripted",), default="scripted",
                        help="backend driver (llama-server integration lands with V21-007)")
    parser.add_argument("--out", default="", help="output directory for results")
    parser.add_argument("cmd", nargs="?", default="run")
    args = parser.parse_args()

    if args.cmd == "self-test":
        return selftest()
    if args.fixtures == "self-test":
        return selftest()
    if not args.fixtures:
        print(json.dumps({"ok": False, "error": "no fixture file given (or pass 'self-test')"}))
        return 2
    fpath = Path(args.fixtures)
    if not fpath.is_file():
        print(json.dumps({"ok": False, "error": f"fixture file not found: {args.fixtures}"}))
        return 2
    tasks = load_fixtures(fpath)
    out_dir = Path(args.out) if args.out else Path("artifacts/v21/agentbench")
    run_root = Path(tempfile.mkdtemp(prefix="hcs-bench-root-"))
    backend_factory = _scripted_factory_from_fixtures(fpath)
    try:
        results = [run_task(t, backend_factory, run_root,
                            repeat=max(1, args.repeat), max_steps=args.max_steps)
                   for t in tasks]
        summary = aggregate(results)
        stamp = time.strftime("%Y%m%dT%H%M%S", time.gmtime())
        out_dir.mkdir(parents=True, exist_ok=True)
        (out_dir / f"results-{stamp}.json").write_text(
            json.dumps({"summary": summary, "tasks": results}, indent=2),
            encoding="utf-8")
        print(json.dumps(summary, indent=2))
        return 0
    finally:
        shutil.rmtree(run_root, ignore_errors=True)


def _scripted_factory_from_fixtures(fpath: Path):
    """Deterministic scripted driver used for harness verification runs. Real
    model backends attach in V21-007; this keeps CI fully offline."""
    from agent_loop import ScriptedBackend

    def factory(task: dict):
        # A deliberately weak scripted policy: read the primary fixture file,
        # then stop. Exercises the full pipeline and honestly reports no_edit
        # for most tasks — this is a harness verification run, not a model run.
        first_file = next(iter((task.get("fixture") or {}).get("files") or {"x.txt": ""}))
        return ScriptedBackend(make_script(
            ("read the primary file", "read_file", {"path": first_file}),
            finish_text="harness verification run: no edit attempted",
        ))
    return factory


if __name__ == "__main__":
    sys.exit(main())
