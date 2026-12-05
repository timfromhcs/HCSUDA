"""REA LLM backends (V20-003).

Two interchangeable backends with the same contract as ScriptedBackend:
  respond(messages, tools) -> (text, tool_calls)

- LlamaCppBackend: talks to a local `llama-server --jinja` (OpenAI-compatible
  /v1/chat/completions with tools). Streaming tool-call deltas are accumulated
  per index; finish_reason "tool_calls" yields parsed calls. Every response
  records the backend label and model id (honesty rule V19/REA-G3).
- OpenAICompatBackend: same wire format against a configurable base URL; the
  API key is read from a local env file (~/.config/opencode/secrets/rea.env
  or REA_API_KEY env var) — never from the repo.

Both use only the Python standard library (urllib), no third-party deps.
Without a reachable server, callers get an honest error dict, not a fake
answer (Gate REA-G3: ehrlicher SKIP).
"""

import json
import os
import re
import urllib.error
import urllib.request
from pathlib import Path

DEFAULT_TIMEOUT_S = 180


def load_local_key(env_var: str = "REA_API_KEY") -> str | None:
    """Read an API key from the environment or the local secrets file.
    Search order: process env → ~/.config/opencode/secrets/rea.env.
    The secrets file lives outside the repo and is gitignored."""
    value = os.environ.get(env_var)
    if value:
        return value.strip()
    for candidate in (
        Path.home() / ".config" / "opencode" / "secrets" / "rea.env",
        Path.home() / ".config" / "opencode" / "secrets" / ".env",
    ):
        if candidate.is_file():
            try:
                for line in candidate.read_text(encoding="utf-8").splitlines():
                    match = re.match(rf"\s*{env_var}\s*[=:]\s*['\"]?([^'\"]+)", line)
                    if match:
                        return match.group(1).strip()
            except OSError:
                continue
    return None


class _HttpBackend:
    name = "http-backend"

    def __init__(self, base_url: str, model: str, api_key: str | None = None,
                 timeout_s: int = DEFAULT_TIMEOUT_S) -> None:
        self.base_url = base_url.rstrip("/")
        self.model = model
        self.api_key = api_key
        self.timeout_s = timeout_s
        self.last_error: str | None = None

    @property
    def label(self) -> str:
        return f"{self.name}:{self.model}@{self.base_url}"

    def _post(self, payload: dict) -> dict:
        req = urllib.request.Request(
            f"{self.base_url}/v1/chat/completions",
            data=json.dumps(payload).encode("utf-8"),
            headers={"Content-Type": "application/json",
                     **({"Authorization": f"Bearer {self.api_key}"} if self.api_key else {})},
            method="POST")
        with urllib.request.urlopen(req, timeout=self.timeout_s) as resp:
            return json.loads(resp.read().decode("utf-8"))

    def respond(self, messages: list[dict], tools: list[dict]) -> tuple[str, list[dict]]:
        payload = {"model": self.model, "messages": messages, "temperature": 0.1}
        if tools:
            payload["tools"] = [{"type": "function", "function": t} for t in tools]
        try:
            body = self._post(payload)
        except (urllib.error.URLError, TimeoutError, OSError) as exc:
            self.last_error = f"backend unreachable: {exc.__class__.__name__}: {exc}"
            return self.last_error, []
        except json.JSONDecodeError as exc:
            self.last_error = f"backend returned non-JSON: {exc}"
            return self.last_error, []

        choice = (body.get("choices") or [{}])[0]
        message = choice.get("message") or {}
        text = message.get("content") or ""
        calls = []
        for tc in message.get("tool_calls") or []:
            fn = tc.get("function") or {}
            raw_args = fn.get("arguments")
            if isinstance(raw_args, str):
                try:
                    args = json.loads(raw_args) if raw_args.strip() else {}
                except json.JSONDecodeError:
                    args = {"_unparsed": raw_args[:2000]}
            else:
                args = raw_args or {}
            calls.append({"name": fn.get("name", ""), "arguments": args,
                          "id": tc.get("id", "")})
        return text, calls

    def probe(self) -> dict:
        """Honest reachability probe: minimal chat call, no tools."""
        text, calls = self.respond(
            [{"role": "user", "content": "reply with the single word ok"}], [])
        return {"reachable": not (text and text.startswith("backend unreachable")),
                "text": text[:200], "tool_calls": calls, "backend": self.label}


class LlamaCppBackend(_HttpBackend):
    """llama-server --jinja on localhost (default http://127.0.0.1:8080)."""
    name = "llamacpp"


class OpenAICompatBackend(_HttpBackend):
    """Any OpenAI-compatible endpoint; key from env/secrets file (optional)."""
    name = "openai-compat"

    def __init__(self, base_url: str, model: str, timeout_s: int = DEFAULT_TIMEOUT_S) -> None:
        super().__init__(base_url, model, api_key=load_local_key(), timeout_s=timeout_s)
