# HCSBridge MCP — implemented stdio protocol (Wave 9, first slice)

`hcsbridge-mcp.exe` is a local MCP server using stdio transport. It writes **only** JSON-RPC
messages to stdout; diagnostics go to stderr. No HTTP listener is started.

## Implemented messages

| Method | Behaviour |
|---|---|
| `initialize` | negotiates protocol version `2025-11-25`; advertises `tools` capability only |
| `notifications/initialized` | accepted, no reply (correct notification semantics) |
| `tools/list` | seven read-only tools (including `hcsuda_get_compatibility_report` and `hcsuda_inspect_model`) |
| `tools/call` | dispatches a named tool or returns JSON-RPC `-32601` |
| `resources/list`, `prompts/list` | empty lists |
| anything else | `-32601 Method not found` |

Malformed, empty, oversized (>1 MiB) and deeply nested (>32 levels) messages are rejected with
`-32600` before any tool dispatch.

## Tools (safe set)

* `hcsuda_status` — product/version/API version, device count.
* `hcsuda_list_devices` — name, backend, kind, vendor and capability bitmask per device.
* `hcsuda_get_memory_budget` — driver-reported heap/budget/usage with an explicit "not a VRAM
  size" note.
* `hcsuda_get_diagnostics` — sanitized version/capability report.
* `hcsuda_list_models` — safe metadata of the indexed local model catalog (id, name, format,
  size, hash flag, `runnable:false`); no paths, file contents or downloads.

There is deliberately **no** `run_command`, arbitrary file read, download, DLL load or arbitrary
kernel compilation tool. Tool arguments are not used to open files or make network requests.

## Limits

The in-process handler `hcs::mcp::handle(line)` processes exactly one message and is unit-tested
without spawning a process. The executable owns runtime init/shutdown and relays one line at a
time. It discards the rest of an oversized line and continues with the next frame using bounded
input storage. Streamable HTTP transport is **not implemented**; the local REST API is a
separate wave.

## Evidence

`tests/unit/test_mcp.cpp`: initialization, notification framing, safe tool inventory, real
runtime data from tool calls, unknown method/tool errors, and malformed/oversized/deep input.
Run `python tests/mcp/test_stdio.py build/windows-tests/RelWithDebInfo/hcsbridge-mcp.exe`
for a process-level framing test at the byte limit and after an oversized frame.

## Experimental modern stdio

`hcsbridge-mcp.exe --experimental-mcp-2026` enables an opt-in implementation of discovery
and read-only tool listing/calls using `2026-07-28` request metadata. The process fixture
covers discovery, supported-version errors, missing metadata, cache hints, the modern
result envelope, and the legacy initialize fallback. The official Python SDK 2.3.0
successfully discovered and invoked tools in both eras, and SDK 1.27.2 exercised the
legacy path. Full protocol conformance and Streamable HTTP remain open.
See [ADR 0005](../architecture/ADR-0005-mcp-dual-era.md).
Manual end-to-end check:

```powershell
'{"jsonrpc":"2.0","id":1,"method":"initialize"}' | .\hcsbridge-mcp.exe
```
