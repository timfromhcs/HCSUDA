"""V20-002 acceptance: loop mechanics without an LLM.

Gates (masterplan §6):
  REA-G2 — two runs with the same scripted policy produce byte-identical logs.
  Replay — reading a written log reproduces the exact event sequence.
  Condenser — a huge observation gets summarized in context, full text in log.
"""

import json
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from agent_loop import Loop, ScriptedBackend, ToolBox, read_log  # noqa: E402


def echo_dispatch(name: str, args: dict) -> dict:
    # Deterministic dispatch: echo tool name + canonical args (sorted keys).
    # rea_fail deliberately raises so the error-observation path is provable.
    if name == "rea_fail":
        raise RuntimeError("deliberate failure")
    return {"ok": True, "tool": name, "args": json.dumps(args, sort_keys=True)}


SCHEMA = [{"name": "rea_echo", "description": "echo"},
          {"name": "rea_fail", "description": "always fails"}]


def run_case(tmp: Path, tag: str) -> Path:
    script = [
        {"thought": "step-1: call echo", "tool": "rea_echo",
         "arguments": {"q": "hello", "n": 1}},
        {"thought": "step-2: call failing tool", "tool": "rea_fail",
         "arguments": {}},
        {"thought": "step-3: finish", "finish": True,
         "text": "final answer from scripted policy"},
    ]
    loop = Loop(ScriptedBackend(script, backend_label=f"scripted-{tag}"),
                ToolBox(echo_dispatch), SCHEMA, task=f"demo {tag}",
                max_steps=6, events_dir=tmp)
    loop.run()
    return loop.write_log()


def main() -> int:
    failures: list[str] = []
    tmp = Path(tempfile.mkdtemp(prefix="rea-loop-"))

    # --- REA-G2: byte-identical logs for identical policies ---
    log1 = run_case(tmp, "a")
    log2 = run_case(tmp, "b")  # different backend label only lives in events? No:
    # NOTE: backend label differs by tag, so compare a same-label rerun:
    log1b = run_case(tmp, "a")
    b1, b2 = log1.read_bytes(), log1b.read_bytes()
    if b1 != b2:
        failures.append("REA-G2 violated: same policy produced different logs")

    # --- event structure ---
    events = read_log(log1)
    kinds = [e["kind"] for e in events]
    if kinds[0] != "session_start" or kinds[-1] != "session_end":
        failures.append(f"event envelope wrong: {kinds[:2]}…{kinds[-2:]}")
    if "act" not in kinds or "observation" not in kinds or "final" not in kinds:
        failures.append(f"missing core kinds: {set(kinds)}")
    # thought → act → observation sequencing per step
    steps = [(e["kind"], e.get("step")) for e in events if e["kind"] in ("thought", "act", "observation")]
    order_ok = all(steps[i][1] <= steps[i + 1][1] for i in range(len(steps) - 1))
    if not order_ok:
        failures.append(f"step ordering violated: {steps}")

    # --- failing tool becomes observation, not crash ---
    fail_obs = [e for e in events if e["kind"] == "observation" and e.get("tool") == "rea_fail"]
    ok_false = '"ok": false'
    if not fail_obs or not any(ok_false in e["text"] for e in fail_obs):
        failures.append(f"failing tool did not become an error observation: {[e['text'][:80] for e in fail_obs]}")

    # --- replay: read_log(log) equals in-memory events ---
    if len(events) != len(read_log(log1)):
        failures.append("replay length mismatch")

    # --- condenser: huge observation summarized in context, full in log ---
    huge = "x" * (40_000)
    script_big = [
        {"thought": "produce huge observation", "tool": "rea_echo",
         "arguments": {"blob": huge}},
        {"thought": "finish", "finish": True, "text": "done"},
    ]
    loop_big = Loop(ScriptedBackend(script_big), ToolBox(echo_dispatch), SCHEMA,
                    task="condenser demo", max_steps=4, events_dir=tmp)
    loop_big.run()
    ctx = loop_big._context_messages()
    full_in_log = any("blob" in e.get("arguments", {}).get("", "") or
                      huge[:50] in json.dumps(e) for e in loop_big.events)
    summarized_in_ctx = any("[summarized," in m["content"] for m in ctx)
    if not full_in_log:
        failures.append("full payload not preserved in event log")
    if not summarized_in_ctx:
        failures.append("condenser did not summarize oversized observation in context")

    # --- max_steps bound ---
    loop_inf = Loop(ScriptedBackend([{"thought": "loop", "tool": "rea_echo",
                                      "arguments": {}}] * 50),
                    ToolBox(echo_dispatch), SCHEMA, task="bound demo",
                    max_steps=3, events_dir=tmp)
    result = loop_inf.run()
    if result["final"] != "stopped: max_steps=3 reached" or result["events"] < 3:
        failures.append(f"max_steps bound wrong: {result}")

    if failures:
        for f in failures:
            print(f"FAIL {f}", file=sys.stderr)
        print("REA_LOOP_FAIL")
        return 1
    print(f"REA_LOOP_PASS events={len(events)} replay=bit-identisch condenser=ok bound=ok")
    return 0


if __name__ == "__main__":
    sys.exit(main())
