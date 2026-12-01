# HCSBridge REST — implemented contract (Wave 9)

`hcsbridge-rest.exe` is a **localhost-only** HTTP/1.1 service. It binds `127.0.0.1` with no
option to bind another interface. Per process it generates a random 64-hex bearer token and
prints it to stderr. No token is hardcoded or stored in the repository.

## Endpoints

| Method | Path | Auth | Result |
|---|---|---|---|
| GET | `/api/v1/health` | none | `{"status":"ok","local_only":true}` |
| GET | `/api/v1/version` | bearer | product, version, C ABI version |
| GET | `/api/v1/devices` | bearer | index, name, backend, kind per real device |
| GET | `/api/v1/runtime/status` | bearer | same device inventory |
| GET | `/api/v1/memory/budget` | bearer | driver-reported heap/budget/usage |
| GET | `/api/v1/models` | bearer | safe catalog metadata (no paths/file contents) |
| GET | `/api/v1/compatibility` | bearer | static CUDA migration scope report; no file access |
| POST | `/api/v1/translation/scan` | bearer | classify raw CUDA source in memory; no paths or files |
| GET | `/api/v1/models/inspect` | bearer | bounded GGUF header + SHA-256 inventory of the configured model directory |
| GET | `/api/v1/settings` | bearer | validated settings with safe defaults |
| POST | `/api/v1/settings` | bearer | validate, persist and return settings (64 KiB body limit) |
| POST | `/api/v1/settings/reset` | bearer | restore defaults and persist |
| POST | `/mcp` | bearer | experimental MCP `2026-07-28` with `--experimental-mcp-http` |
| POST | `/api/v1/jobs/translation-scan` | bearer | experimental source scan with `--experimental-jobs`, returns 202 and Location |
| GET | `/api/v1/jobs/{id}` | bearer | experimental job state and completed scanner report |
| DELETE | `/api/v1/jobs/{id}` | bearer | experimental job cancellation |
| anything else | — | — | 404 JSON |

There is **no** endpoint for arbitrary code execution, shell commands, DLL loading, model
download or unrestricted file access. `POST /api/v1/jobs/compute` is intentionally absent.

The experimental jobs retain up to 16 entries in memory, discard terminal entries under
pressure, and expire on service restart. Cancelling a queued job skips the scan. Cancelling
a running job discards its report after the bounded scan returns. See
[ADR 0006](../architecture/ADR-0006-local-translation-jobs.md).

## Security controls implemented

* Bind to `INADDR_LOOPBACK` only.
* The socket accepts loopback Host names and the actual listener port. HTTP/1.1 requires Host.
* Constant-time bearer-token comparison; missing/wrong token → 401.
* `Origin` header accepted only from `localhost`/`127.0.0.1`/`[::1]` (any port) → otherwise 403.
* HTTP headers are limited to 16 KiB and the body to 64 KiB → otherwise 413.
* `Content-Length` is case-insensitive. Ambiguous lengths, transfer coding, duplicate
  security headers and incomplete frames are rejected before reaching a route.
* Target path rejects `..` and backslashes → 400.
* `X-Content-Type-Options: nosniff`, `Cache-Control: no-store`, `Connection: close`.
* Process-wide fixed-window rate limit: 120 requests per 10 s → HTTP 429 (`rate_limited`);
  `/api/v1/health` stays available for monitoring.
* Errors are structured JSON with `status`, `code` and `message`.

The listener bounds request reception and response writes with socket timeouts. It serves
one request per connection. The loopback transport uses HTTP.

## Usage

```powershell
.\hcsbridge-rest.exe --port 8710
# stderr: "bearer token: <64 hex chars>"

Invoke-RestMethod http://127.0.0.1:8710/api/v1/health
Invoke-RestMethod http://127.0.0.1:8710/api/v1/devices `
  -Headers @{ Authorization = "Bearer <token>" }
```

## Not implemented

* OpenAPI 3.1 document generation at runtime — the checked-in `docs/api/openapi.json` is the
  current machine-readable contract.
* Benchmark endpoints, translation execution, authentication token rotation.
* Remote binding, TLS and streaming MCP responses.
* Model import/load/inference endpoints; only safe catalog metadata listing is implemented.

## Evidence

`tests/unit/test_rest.cpp` covers health, token generation and comparison, auth failures,
cross-origin rejection, oversized bodies, path traversal, unknown routes, rate limiting, safe model
listing and real device/budget data (REST-01..07). Live loopback checks returned `health=200`,
`unauthorized=401`, `devices=200` with real Radeon 680M and CPU records, and
`models.configured=false`, `models.count=0`.
Run `python tests/api/test_rest_framing.py build/windows-tests/RelWithDebInfo/hcsbridge-rest.exe`
to verify native loopback framing, body fragmentation and the Host policy.
