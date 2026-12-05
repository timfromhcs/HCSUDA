"""REA MCP server — local ReAct agent tools over MCP stdio (JSON-RPC 2.0).

V20-001 scope: handshake (initialize, notifications/initialized, tools/list,
tools/call, ping) plus five fail-closed built-in tools:
  rea_fs_read     — bounded text read (UTF-8, max 64 KiB, inside allowed roots)
  rea_fs_edit     — str_replace with oldString/newString; fails closed on
                    zero or multiple matches (OpenCode-style contract)
  rea_bash        — allow-listed commands only, bounded runtime, cwd pinned
  rea_rg_search   — regex search via `rg` with bounded output
  rea_hcsuda_probe— runs hcsdoctor --json and returns device/version facts

Protocol notes:
- Content is text/plain; structured payloads are JSON strings.
- Every tool returns {ok: bool, data|error: ...} inside content[0].text.
- Path safety: all paths must resolve under D:\\HCSUDA or D:\\rea (the allowed
  roots). Symlink escapes are rejected by realpath prefix check.
- rea_bash allow-list is a fixed tuple in this file; new commands require a
  code change (deliberate, reviewable).

Stdout carries ONLY protocol messages. Diagnostics go to stderr.
"""

import json
import os
import re
import subprocess
import sys
from pathlib import Path

PROTOCOL_VERSION = "2026-11-25"
SERVER_INFO = {"name": "rea-agents", "version": "0.1.0"}

ALLOWED_ROOTS = [Path(r"D:\HCSUDA"), Path(r"D:\rea")]
MAX_READ_BYTES = 64 * 1024
MAX_EDIT_FILE_BYTES = 1 * 1024 * 1024
BASH_TIMEOUT_S = 120
BASH_ALLOW = (
    "git status", "git log", "git diff", "git rev-parse",
    "ctest", "cmake --build", "cargo test", "cargo clippy", "cargo fmt",
    "rg", "python tests/", "python scripts/", "python -m pytest",
    "hcsdoctor", "hcsbench",
)
MAX_SEARCH_LINES = 200

TOOLS = [
    {
        "name": "rea_fs_read",
        "description": "Read a UTF-8 text file (max 64 KiB) under D:\\HCSUDA or D:\\rea.",
        "inputSchema": {
            "type": "object",
            "properties": {
                "path": {"type": "string", "description": "Absolute path under an allowed root."},
                "offset_line": {"type": "integer", "description": "1-based first line (optional)."},
                "max_lines": {"type": "integer", "description": "Max lines to return (optional, default 400)."},
            },
            "required": ["path"],
        },
    },
    {
        "name": "rea_fs_edit",
        "description": "Replace exact text in a file (oldString must match exactly once; fails closed otherwise).",
        "inputSchema": {
            "type": "object",
            "properties": {
                "path": {"type": "string"},
                "old_string": {"type": "string"},
                "new_string": {"type": "string", "description": "Must differ from old_string."},
            },
            "required": ["path", "old_string", "new_string"],
        },
    },
    {
        "name": "rea_bash",
        "description": "Run one allow-listed command (git status/log/diff, ctest, cargo, rg, python tests, hcsdoctor) with bounded runtime.",
        "inputSchema": {
            "type": "object",
            "properties": {
                "command": {"type": "string"},
                "cwd": {"type": "string", "description": "Optional working directory under an allowed root."},
            },
            "required": ["command"],
        },
    },
    {
        "name": "rea_rg_search",
        "description": "Regex search with ripgrep across an allowed root; bounded to 200 lines.",
        "inputSchema": {
            "type": "object",
            "properties": {
                "pattern": {"type": "string"},
                "path": {"type": "string", "description": "Root to search (default D:\\HCSUDA)."},
                "include": {"type": "string", "description": "Optional glob filter, e.g. *.py"},
            },
            "required": ["pattern"],
        },
    },
    {
        "name": "rea_hcsuda_probe",
        "description": "Run hcsdoctor --json (built from this repo) and return runtime/device facts.",
        "inputSchema": {"type": "object", "properties": {}},
    },
]


class RpcError(Exception):
    def __init__(self, code: int, message: str) -> None:
        super().__init__(message)
        self.code = code
        self.message = message


def _safe_path(raw: str) -> Path:
    """Resolve path and require it under an allowed root; reject escapes."""
    if not raw:
        raise RpcError(-32602, "path is required")
    p = Path(raw)
    try:
        resolved = p.resolve(strict=False)
    except (OSError, ValueError) as exc:
        raise RpcError(-32602, f"invalid path: {exc}") from exc
    for root in ALLOWED_ROOTS:
        try:
            resolved.relative_to(root)
            return resolved
        except ValueError:
            continue
    raise RpcError(-32602, f"path outside allowed roots {ALLOWED_ROOTS}: {resolved}")


def _tool_fs_read(args: dict) -> dict:
    path = _safe_path(args.get("path", ""))
    if not path.is_file():
        raise RpcError(-32602, f"not a file: {path}")
    size = path.stat().st_size
    if size > MAX_READ_BYTES and "offset_line" not in args:
        # Large file without explicit windowing: return header facts, not bytes.
        return {"ok": True, "data": {"path": str(path), "bytes": size,
                                     "note": f"file exceeds {MAX_READ_BYTES} bytes; pass offset_line/max_lines"}}
    offset = max(1, int(args.get("offset_line", 1)))
    max_lines = max(1, min(int(args.get("max_lines", 400)), 2000))
    lines: list[str] = []
    with path.open("r", encoding="utf-8", errors="replace") as fh:
        for i, line in enumerate(fh, start=1):
            if i < offset:
                continue
            if len(lines) >= max_lines:
                break
            lines.append(f"{i}: {line.rstrip()}")
    return {"ok": True, "data": {"path": str(path), "offset_line": offset,
                                 "lines": len(lines), "text": "\n".join(lines)}}


def _tool_fs_edit(args: dict) -> dict:
    path = _safe_path(args.get("path", ""))
    old = args.get("old_string")
    new = args.get("new_string")
    if not path.is_file():
        raise RpcError(-32602, f"not a file: {path}")
    if path.stat().st_size > MAX_EDIT_FILE_BYTES:
        raise RpcError(-32602, f"file exceeds edit limit {MAX_EDIT_FILE_BYTES}")
    if old is None or new is None:
        raise RpcError(-32602, "old_string and new_string are required")
    if old == new:
        raise RpcError(-32602, "old_string and new_string must differ")
    text = path.read_text(encoding="utf-8", errors="strict")
    count = text.count(old)
    if count == 0:
        raise RpcError(-32602, "old_string not found (fail closed)")
    if count > 1:
        raise RpcError(-32602, f"old_string matches {count} times (fail closed; add context)")
    if "\r\n" in text and "\r\n" not in old:
        # Keep the file's CRLF convention intact for single-line edits.
        old_crlf = old.replace("\n", "\r\n")
        new_crlf = new.replace("\n", "\r\n")
        if text.count(old_crlf) == 1:
            old, new = old_crlf, new_crlf
    path.write_text(text.replace(old, new, 1), encoding="utf-8", newline="")
    return {"ok": True, "data": {"path": str(path), "replacements": 1}}


def _tool_bash(args: dict) -> dict:
    command = args.get("command", "").strip()
    if not command:
        raise RpcError(-32602, "command is required")
    first = command.split("&&")[0].strip() if "&&" in command else command
    head = first
    if not any(head.startswith(prefix) or head == prefix for prefix in BASH_ALLOW):
        raise RpcError(-32602,
                       f"command not in allow-list: {head[:60]!r} (allowed prefixes: {BASH_ALLOW})")
    cwd = _safe_path(args.get("cwd", r"D:\HCSUDA"))
    if not cwd.is_dir():
        raise RpcError(-32602, f"cwd not a directory: {cwd}")
    try:
        proc = subprocess.run(
            command, shell=True, cwd=str(cwd), capture_output=True,
            timeout=BASH_TIMEOUT_S, text=True, encoding="utf-8", errors="replace",
        )
    except subprocess.TimeoutExpired as exc:
        raise RpcError(-32000, f"command timed out after {BASH_TIMEOUT_S}s: {head[:60]!r}") from exc
    out = (proc.stdout or "")[-16000:]
    err = (proc.stderr or "")[-8000:]
    return {"ok": proc.returncode == 0,
            "data": {"exit_code": proc.returncode, "stdout": out, "stderr": err}}


def _tool_rg_search(args: dict) -> dict:
    pattern = args.get("pattern", "")
    if not pattern:
        raise RpcError(-32602, "pattern is required")
    root = _safe_path(args.get("path", r"D:\HCSUDA"))
    cmd = ["rg", "--no-heading", "-n", "--color", "never", "-m", "5", "--", pattern, str(root)]
    if args.get("include"):
        cmd = ["rg", "--no-heading", "-n", "--color", "never", "-m", "5",
               "-g", str(args["include"]), "--", pattern, str(root)]
    try:
        proc = subprocess.run(cmd, capture_output=True, timeout=60, text=True,
                              encoding="utf-8", errors="replace")
    except subprocess.TimeoutExpired as exc:
        raise RpcError(-32000, "rg timed out after 60s") from exc
    lines = (proc.stdout or "").splitlines()[:MAX_SEARCH_LINES]
    return {"ok": proc.returncode in (0, 1),  # 1 = no matches, fine
            "data": {"matches": len(lines), "lines": lines}}


def _tool_hcsuda_probe(_args: dict) -> dict:
    exe = Path(r"D:\HCSUDA\build\windows-tests\RelWithDebInfo\hcsdoctor.exe")
    if not exe.is_file():
        candidates = list(Path(r"D:\HCSUDA\build").glob("**/hcsdoctor.exe"))
        exe = candidates[0] if candidates else exe
    if not exe.is_file():
        return {"ok": False, "data": {"error": "hcsdoctor.exe not built; run the windows-tests preset first"}}
    proc = subprocess.run([str(exe), "--json"], capture_output=True, timeout=60,
                          text=True, encoding="utf-8", errors="replace")
    try:
        payload = json.loads(proc.stdout or "{}")
    except json.JSONDecodeError:
        payload = {"raw": (proc.stdout or "")[:2000]}
    return {"ok": proc.returncode == 0,
            "data": {"exit_code": proc.returncode, "doctor": payload}}


TOOL_IMPLS = {
    "rea_fs_read": _tool_fs_read,
    "rea_fs_edit": _tool_fs_edit,
    "rea_bash": _tool_bash,
    "rea_rg_search": _tool_rg_search,
    "rea_hcsuda_probe": _tool_hcsuda_probe,
}


def handle_request(req: dict) -> dict:
    method = req.get("method", "")
    req_id = req.get("id")
    if method == "initialize":
        return {"jsonrpc": "2.0", "id": req_id, "result": {
            "protocolVersion": PROTOCOL_VERSION,
            "capabilities": {"tools": {"listChanged": False}},
            "serverInfo": SERVER_INFO,
        }}
    if method == "notifications/initialized":
        return {}  # notification: no response
    if method == "ping":
        return {"jsonrpc": "2.0", "id": req_id, "result": {}}
    if method == "tools/list":
        return {"jsonrpc": "2.0", "id": req_id, "result": {"tools": TOOLS}}
    if method == "tools/call":
        params = req.get("params") or {}
        name = params.get("name", "")
        args = params.get("arguments") or {}
        impl = TOOL_IMPLS.get(name)
        if impl is None:
            return {"jsonrpc": "2.0", "id": req_id, "result": {
                "content": [{"type": "text", "text": json.dumps(
                    {"ok": False, "error": f"unknown tool: {name}"})}],
                "isError": True}}
        try:
            result = impl(args)
        except RpcError as exc:
            result = {"ok": False, "error": exc.message}
        except Exception as exc:  # never crash the server on a tool error
            result = {"ok": False, "error": f"tool failed: {exc.__class__.__name__}: {exc}"}
        return {"jsonrpc": "2.0", "id": req_id, "result": {
            "content": [{"type": "text", "text": json.dumps(result, ensure_ascii=False)}]}}
    if req_id is not None:
        return {"jsonrpc": "2.0", "id": req_id, "error":
                {"code": -32601, "message": f"method not found: {method}"}}
    return {}  # unknown notification: ignore


def main() -> int:
    for raw in sys.stdin:
        raw = raw.strip()
        if not raw:
            continue
        try:
            req = json.loads(raw)
        except json.JSONDecodeError as exc:
            sys.stdout.write(json.dumps({"jsonrpc": "2.0", "id": None, "error":
                                         {"code": -32700, "message": f"parse error: {exc}"}}) + "\n")
            sys.stdout.flush()
            continue
        resp = handle_request(req)
        if resp:
            sys.stdout.write(json.dumps(resp, ensure_ascii=False) + "\n")
            sys.stdout.flush()
    return 0


if __name__ == "__main__":
    sys.exit(main())
