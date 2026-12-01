"""Verify framing and the input limit through the real stdio executable."""

import json
import subprocess
import sys


MAX_MESSAGE_BYTES = 1 << 20
prefix = b'{"jsonrpc":"2.0","method":"initialize","id":1,"params":{"padding":"'
suffix = b'"}}'
exact = prefix + b"x" * (MAX_MESSAGE_BYTES - len(prefix) - len(suffix)) + suffix
next_request = b'{"jsonrpc":"2.0","method":"tools/list","id":2}'
notification = b'{"jsonrpc":"2.0","method":"notifications/initialized"}'

frames = (
    exact + b"\r\n"
    + exact + b" \n"
    + b"x" * (MAX_MESSAGE_BYTES * 2) + b"\n"
    + notification + b"\n"
    + next_request
)
result = subprocess.run(
    [sys.argv[1]], input=frames, capture_output=True, check=True, timeout=30
)
first, borderline, oversized, last = map(json.loads, result.stdout.splitlines())
assert first["id"] == 1 and first["result"]["protocolVersion"] == "2025-11-25"
assert borderline["id"] is None and borderline["error"]["code"] == -32600
assert oversized["id"] is None and oversized["error"]["code"] == -32600
assert last["id"] == 2 and last["result"]["tools"]
print("MCP_STDIO_FRAMING_PASS")


def modern_request(request_id, method, *, version="2026-07-28", **params):
    params["_meta"] = {"io.modelcontextprotocol/clientCapabilities": {}}
    if version is not None:
        params["_meta"]["io.modelcontextprotocol/protocolVersion"] = version
    return {"jsonrpc": "2.0", "id": request_id, "method": method, "params": params}


requests = [
    modern_request("discover", "server/discover"),
    modern_request("list", "tools/list"),
    modern_request("status", "tools/call", name="hcsuda_status", arguments={}),
    modern_request("unsupported", "server/discover", version="1900-01-01"),
    modern_request("missing-version", "server/discover", version=None),
    modern_request("unknown-tool", "tools/call", name="not_a_tool"),
    {"jsonrpc": "2.0", "id": "legacy", "method": "initialize"},
]
modern = subprocess.run(
    [sys.argv[1], "--experimental-mcp-2026"],
    input="\n".join(map(json.dumps, requests)).encode("utf-8"),
    capture_output=True,
    check=True,
    timeout=30,
)
answers = {reply["id"]: reply for reply in map(json.loads, modern.stdout.splitlines())}
assert set(answers) == {request["id"] for request in requests}
assert answers["discover"]["result"]["supportedVersions"] == ["2026-07-28", "2025-11-25"]
assert answers["discover"]["result"]["capabilities"] == {"tools": {}}
assert answers["list"]["result"]["resultType"] == "complete"
assert answers["list"]["result"]["tools"]
for request_id in ("discover", "list"):
    assert answers[request_id]["result"]["ttlMs"] == 0
    assert answers[request_id]["result"]["cacheScope"] == "public"
assert answers["status"]["result"]["isError"] is False
assert json.loads(answers["status"]["result"]["content"][0]["text"])["product"] == "HCSUDA"
assert answers["unsupported"]["error"]["code"] == -32022
assert answers["unsupported"]["error"]["data"]["requested"] == "1900-01-01"
assert answers["missing-version"]["error"]["code"] == -32602
assert answers["unknown-tool"]["error"]["code"] == -32602
assert answers["legacy"]["result"]["protocolVersion"] == "2025-11-25"
print("MCP_MODERN_STDIO_SMOKE_PASS")
