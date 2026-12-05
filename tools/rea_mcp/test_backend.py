"""V20-003 acceptance: backend contract with honesty gates.

  REA-G3 — without a reachable server, probe()/respond() return an honest
           error (never a fabricated answer); with a real server, every
           response carries backend:label with model id.
  Wire format — a stub HTTP server verifies the exact request shape
           (tools -> type:function functions) and the tool_calls parsing
           (string arguments JSON-decoded; malformed args -> _unparsed).
"""

import json
import sys
import threading
from http.server import BaseHTTPRequestHandler, HTTPServer
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from backend_llama import LlamaCppBackend, load_local_key  # noqa: E402

captured: dict = {}


class Stub(BaseHTTPRequestHandler):
    def log_message(self, *args) -> None:  # silence
        pass

    def do_POST(self) -> None:
        length = int(self.headers.get("Content-Length", 0))
        captured["payload"] = json.loads(self.rfile.read(length).decode("utf-8"))
        body = json.dumps({
            "choices": [{
                "finish_reason": "tool_calls",
                "message": {
                    "content": None,
                    "tool_calls": [
                        {"id": "c1", "type": "function",
                         "function": {"name": "rea_bash",
                                      "arguments": "{\"command\": \"git status\"}"}},
                        {"id": "c2", "type": "function",
                         "function": {"name": "rea_echo",
                                      "arguments": "not-json-at-all"}},
                    ],
                },
            }]
        }).encode("utf-8")
        self.send_response(200)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)


def main() -> int:
    failures: list[str] = []

    # 1. Honesty: unreachable server -> error text, no fake answer
    dead = LlamaCppBackend("http://127.0.0.1:1", "stub-model")
    probe = dead.probe()
    if probe["reachable"]:
        failures.append(f"dead backend reported reachable: {probe}")
    if not str(probe["text"]).startswith("backend unreachable"):
        failures.append(f"dead backend text not honest: {probe['text']}")

    # 2. load_local_key honesty: with no env/file, returns None (no fake key)
    import os
    saved = os.environ.pop("REA_API_KEY", None)
    if load_local_key() is not None:
        failures.append("load_local_key returned something without env/file")
    if saved is not None:
        os.environ["REA_API_KEY"] = saved

    # 3. Wire format + parsing against a real local stub server
    server = HTTPServer(("127.0.0.1", 0), Stub)
    port = server.server_address[1]
    thread = threading.Thread(target=server.serve_forever, daemon=True)
    thread.start()

    backend = LlamaCppBackend(f"http://127.0.0.1:{port}", "stub-model")
    tools = [{"name": "rea_bash", "description": "d",
              "parameters": {"type": "object", "properties": {}}},
             {"name": "rea_echo", "description": "d",
              "parameters": {"type": "object", "properties": {}}}]
    text, calls = backend.respond([{"role": "user", "content": "run it"}], tools)

    sent = captured.get("payload", {})
    sent_tools = sent.get("tools", [])
    if [t["function"]["name"] for t in sent_tools] != ["rea_bash", "rea_echo"]:
        failures.append(f"wire tools shape wrong: {sent_tools}")
    if any(t.get("type") != "function" for t in sent_tools):
        failures.append("wire tools missing type:function")
    if sent.get("model") != "stub-model":
        failures.append("model id not sent")

    if len(calls) != 2:
        failures.append(f"expected 2 tool calls, got {len(calls)}")
    else:
        if calls[0]["name"] != "rea_bash" or calls[0]["arguments"] != {"command": "git status"}:
            failures.append(f"json args not decoded: {calls[0]}")
        if calls[1]["arguments"].get("_unparsed") != "not-json-at-all":
            failures.append(f"malformed args not preserved as _unparsed: {calls[1]}")
    if not backend.label.startswith("llamacpp:stub-model@"):
        failures.append(f"backend label wrong: {backend.label}")

    server.shutdown()
    server.server_close()

    if failures:
        for f in failures:
            print(f"FAIL {f}", file=sys.stderr)
        print("REA_LLM_BACKEND_FAIL")
        return 1
    print(f"REA_LLM_BACKEND_PASS wire=ok parsing=ok honesty=ok label={backend.label}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
