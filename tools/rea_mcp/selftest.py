"""REA MCP server self-test (V20-001 acceptance).

Spawns server.py over a real pipe pair (subprocess, not in-process mocks) and
verifies: initialize handshake, tools/list count, one tools/call per tool,
fail-closed behaviour of fs_edit and bash allow-list, and that stdout carries
only protocol messages.

Exit 0 + REA_MCP_HANDSHAKE_PASS tools=N on success.
"""

import json
import subprocess
import sys
import tempfile
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
SERVER = Path(__file__).resolve().parent / "server.py"


class Client:
    def __init__(self) -> None:
        self.proc = subprocess.Popen(
            [sys.executable, str(SERVER)], stdin=subprocess.PIPE,
            stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True,
            encoding="utf-8", cwd=str(REPO))

    def call(self, method: str, params: dict | None = None, req_id: int | None = None,
             expect_response: bool = True) -> dict | None:
        payload = {"jsonrpc": "2.0", "method": method}
        if params is not None:
            payload["params"] = params
        if req_id is not None:
            payload["id"] = req_id
        self.proc.stdin.write(json.dumps(payload) + "\n")
        self.proc.stdin.flush()
        if not expect_response:
            return None
        line = self.proc.stdout.readline()
        if not line:
            raise RuntimeError("server closed stdout unexpectedly")
        return json.loads(line)

    def close(self) -> None:
        self.proc.stdin.close()
        try:
            self.proc.wait(timeout=5)
        except subprocess.TimeoutExpired:
            self.proc.kill()


def main() -> int:
    client = Client()
    failures: list[str] = []

    # 1. Handshake
    resp = client.call("initialize", {
        "protocolVersion": "2025-11-25",
        "capabilities": {},
        "clientInfo": {"name": "rea-selftest", "version": "0.0.1"},
    }, req_id=1)
    info = resp.get("result", {}).get("serverInfo", {})
    if info.get("name") != "rea-agents":
        failures.append(f"serverInfo wrong: {info}")

    # 2. initialized notification must not produce a response line
    client.call("notifications/initialized", expect_response=False)
    # 3. tools/list
    resp = client.call("tools/list", {}, req_id=2)
    tools = resp.get("result", {}).get("tools", [])
    names = sorted(t["name"] for t in tools)
    expected = sorted(["rea_fs_read", "rea_fs_edit", "rea_bash", "rea_rg_search", "rea_hcsuda_probe"])
    if names != expected:
        failures.append(f"tools mismatch: {names}")

    # 4. rea_fs_read on this very selftest file (known content)
    me = Path(__file__)
    resp = client.call("tools/call", {"name": "rea_fs_read",
                                      "arguments": {"path": str(me), "max_lines": 6}}, req_id=3)
    text = json.loads(resp["result"]["content"][0]["text"])
    if not (text.get("ok") and "REA MCP server self-test" in text["data"]["text"]):
        failures.append(f"fs_read failed: {text}")

    # 5. rea_fs_edit fail-closed: zero matches
    with tempfile.NamedTemporaryFile("w", suffix=".py", delete=False, encoding="utf-8",
                                     dir=str(REPO / "tools" / "rea_mcp")) as tf:
        tf.write("sample line\n")
        tmp_path = tf.name
    resp = client.call("tools/call", {"name": "rea_fs_edit",
                                      "arguments": {"path": tmp_path,
                                                    "old_string": "absent", "new_string": "x"}}, req_id=4)
    text = json.loads(resp["result"]["content"][0]["text"])
    if text.get("ok") or "not found" not in text.get("error", ""):
        failures.append(f"fs_edit zero-match must fail closed: {text}")

    # 6. rea_fs_edit fail-closed: multiple matches
    Path(tmp_path).write_text("dup\nDup2\ndup\n", encoding="utf-8")
    resp = client.call("tools/call", {"name": "rea_fs_edit",
                                      "arguments": {"path": tmp_path,
                                                    "old_string": "dup", "new_string": "x"}}, req_id=5)
    text = json.loads(resp["result"]["content"][0]["text"])
    if text.get("ok") or "matches 2 times" not in text.get("error", ""):
        failures.append(f"fs_edit multi-match must fail closed: {text}")

    # 7. rea_fs_edit success path (single match, newline="" keeps file bytes stable)
    Path(tmp_path).write_text("alpha beta\n", encoding="utf-8")
    resp = client.call("tools/call", {"name": "rea_fs_edit",
                                      "arguments": {"path": tmp_path,
                                                    "old_string": "beta", "new_string": "gamma"}}, req_id=6)
    text = json.loads(resp["result"]["content"][0]["text"])
    after = Path(tmp_path).read_text(encoding="utf-8")
    if not (text.get("ok") and after == "alpha gamma\n"):
        failures.append(f"fs_edit success path wrong: {text} file={after!r}")
    Path(tmp_path).unlink(missing_ok=True)

    # 8. rea_bash allow-list: disallowed command rejected
    resp = client.call("tools/call", {"name": "rea_bash",
                                      "arguments": {"command": "del something"}}, req_id=7)
    text = json.loads(resp["result"]["content"][0]["text"])
    if text.get("ok") or "not in allow-list" not in text.get("error", ""):
        failures.append(f"bash allow-list must reject: {text}")

    # 9. rea_bash allowed command works
    resp = client.call("tools/call", {"name": "rea_bash",
                                      "arguments": {"command": "git rev-parse HEAD"}}, req_id=8)
    text = json.loads(resp["result"]["content"][0]["text"])
    if not (text.get("ok") and len(text["data"]["stdout"].strip()) == 40):
        failures.append(f"bash git rev-parse failed: {text}")

    # 10. rea_rg_search finds a known symbol
    resp = client.call("tools/call", {"name": "rea_rg_search",
                                      "arguments": {"pattern": "REA_MCP_HANDSHAKE_PASS",
                                                    "path": str(REPO / "tools" / "rea_mcp")}}, req_id=9)
    text = json.loads(resp["result"]["content"][0]["text"])
    if not (text.get("ok") and text["data"]["matches"] >= 1):
        failures.append(f"rg_search failed: {text}")

    # 11. rea_hcsuda_probe honest result (may be ok=False if not built)
    resp = client.call("tools/call", {"name": "rea_hcsuda_probe", "arguments": {}}, req_id=10)
    text = json.loads(resp["result"]["content"][0]["text"])
    if "ok" not in text:
        failures.append(f"probe missing ok field: {text}")

    # 12. unknown tool fails closed
    resp = client.call("tools/call", {"name": "rea_nonexistent", "arguments": {}}, req_id=11)
    text = json.loads(resp["result"]["content"][0]["text"])
    if text.get("ok") or "unknown tool" not in text.get("error", ""):
        failures.append(f"unknown tool must fail closed: {text}")

    client.close()

    if failures:
        for f in failures:
            print(f"FAIL {f}", file=sys.stderr)
        print(f"REA_MCP_HANDSHAKE_FAIL checks={len(failures)}")
        return 1
    print(f"REA_MCP_HANDSHAKE_PASS tools={len(tools)} checks=12")
    return 0


if __name__ == "__main__":
    sys.exit(main())
