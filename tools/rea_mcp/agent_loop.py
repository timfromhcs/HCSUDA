"""REA ReAct loop — think → act → observe with event sourcing (V20-002).

Design per ADR-V20-001:
- Append-only JSONL event log per session; two runs with the same scripted
  policy produce byte-identical logs (Gate REA-G2).
- Condenser-lite: when the working context exceeds CONTEXT_CHAR_BUDGET,
  older observations are replaced by summaries in the *context*, while the
  log keeps full events (log == truth, context != log).
- Backends implement `respond(messages, tools) -> (text, tool_calls)`; the
  scripted backend here proves the loop mechanics without any LLM.
- max_steps hard-bounds the loop; unknown tools and malformed args return
  error observations instead of crashing (llama.cpp function-calling guidance).
"""

import json
import os
import time
from pathlib import Path

CONTEXT_CHAR_BUDGET = 24_000
DEFAULT_MAX_STEPS = 12

EVENTS_DIR = Path(os.environ.get("REA_EVENTS_DIR", r"D:\rea\events"))


class ToolBox:
    """Dispatches tool calls through a callable provided by the host.

    In production the host wires this to the MCP client (server.py tools);
    in the scripted selftest it wires directly to local functions so the
    loop mechanics are provable without an LLM or a server process.
    """

    def __init__(self, dispatch) -> None:
        self._dispatch = dispatch

    def call(self, name: str, arguments: dict) -> dict:
        try:
            return self._dispatch(name, arguments)
        except Exception as exc:  # observation, not crash
            return {"ok": False, "error": f"{exc.__class__.__name__}: {exc}"}


class ScriptedBackend:
    """Deterministic policy for loop-mechanics proof: replays a fixed script
    of (thought, tool, args) steps and then finishes with a summary."""

    def __init__(self, script: list[dict], backend_label: str = "scripted-policy") -> None:
        self.script = script
        self.label = backend_label
        self._i = 0

    def respond(self, messages: list[dict], tools: list[dict]) -> tuple[str, list[dict]]:
        if self._i >= len(self.script):
            return "done: scripted policy exhausted", []
        step = self.script[self._i]
        self._i += 1
        if step.get("finish"):
            return step["text"], []
        return step["thought"], [{"name": step["tool"], "arguments": step["arguments"]}]


class Loop:
    def __init__(self, backend, toolbox: ToolBox, tools_schema: list[dict],
                 task: str, max_steps: int = DEFAULT_MAX_STEPS,
                 events_dir: Path | None = None) -> None:
        self.backend = backend
        self.toolbox = toolbox
        self.tools_schema = tools_schema
        self.task = task
        self.max_steps = max_steps
        self.events: list[dict] = []
        self.session = time.strftime("%Y%m%dT%H%M%S", time.gmtime())
        self.events_dir = events_dir or EVENTS_DIR

    def _log(self, kind: str, payload: dict) -> None:
        self.events.append({
            "seq": len(self.events), "kind": kind, **payload,
            "backend": getattr(self.backend, "label", "unknown"),
        })

    def _context_messages(self) -> list[dict]:
        """Condenser-lite: keep the task + last N full observations, summarize
        older ones when the char budget would overflow."""
        msgs: list[dict] = [{"role": "user", "content": f"task: {self.task}"}]
        used = sum(len(m["content"]) for m in msgs)
        observations = [e for e in self.events if e["kind"] == "observation"]
        for e in observations:
            text = e.get("text", "")
            if used + len(text) > CONTEXT_CHAR_BUDGET:
                text = text[:200] + f" …[summarized, {len(text)} chars total]"
            msgs.append({"role": "user", "content": f"observation: {text}"})
            used += len(text)
        return msgs

    def run(self) -> dict:
        self._log("session_start", {"task": self.task,
                                    "max_steps": self.max_steps,
                                    "tools": [t["name"] for t in self.tools_schema]})
        final_text = ""
        for step in range(1, self.max_steps + 1):
            thought, tool_calls = self.backend.respond(
                self._context_messages(), self.tools_schema)
            self._log("thought", {"step": step, "text": thought})
            if not tool_calls:
                final_text = thought
                self._log("final", {"step": step, "text": thought})
                break
            for call in tool_calls:
                name = call.get("name", "")
                args = call.get("arguments", {})
                self._log("act", {"step": step, "tool": name, "arguments": args})
                result = self.toolbox.call(name, args)
                text = json.dumps(result, ensure_ascii=False, sort_keys=True)
                self._log("observation", {"step": step, "tool": name, "text": text})
        else:
            final_text = f"stopped: max_steps={self.max_steps} reached"
            self._log("final", {"step": self.max_steps, "text": final_text})
        self._log("session_end", {"final": final_text})
        return {"final": final_text, "events": len(self.events)}

    def write_log(self, path: Path | None = None) -> Path:
        self.events_dir.mkdir(parents=True, exist_ok=True)
        out = path or (self.events_dir / f"{self.session}.jsonl")
        with out.open("w", encoding="utf-8", newline="\n") as fh:
            for event in self.events:
                fh.write(json.dumps(event, ensure_ascii=False, sort_keys=True) + "\n")
        return out


def read_log(path: Path) -> list[dict]:
    with path.open("r", encoding="utf-8") as fh:
        return [json.loads(line) for line in fh if line.strip()]
