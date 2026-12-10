# v11.4 — REST scoped-token parity and v11.0.2 patch (2026-12-10)

## Scoped tokens in `hcsbridge-rest`

- `src/api/rest/rest_server.cpp`: new `tokenRoleRank()` parses `Bearer <role>:<secret>` with ranks `read=0`, `inference=1`, `admin=2`; a plain token keeps the legacy `admin` role (rückwärtskompatibel). Unknown roles and wrong secrets are `-1` → 401.
- `handleRequest()` enforces rank by method: GET ≥ read, POST ≥ inference, DELETE ≥ admin. Role mismatch returns structured `403 role_forbidden`; unauthenticated stays `401 unauthorized`. Origin guard, body/target limits, traversal checks and pairing endpoint are unchanged.
- `tools/hcsdllm/server.py` already had the same three roles (v11.1). Both HTTP surfaces now share the same authorization vocabulary.
- New C++ test `rest_scoped_bearer_roles` in `tests/unit/test_rest.cpp` covers rank parsing, legacy token, wrong secret, unknown role, extra separator, and 200/403/401 behaviour.

## Builds

| Preset | Configure | Build | CTest |
|---|---|---|---|
| `windows-cpu-only` | PASS (`v11.0.2`) | PASS, installer + tests | **14/14, 100 %** |
| `windows-release` | PASS (`v11.0.2`, Vulkan ON) | PASS, installer + tests | **15/15, 100 %** |

## Studio canvas wiring (weiterhin BLOCKED, präzise)

Der Canvas lebt auf `127.0.0.1:8765/ui/canvas` (eigener `hcsdllm`-Prozess, Bearer-Token auf jedem Endpoint). Das Studio wird vom C++-REST-Server auf einem anderen Port ausgeliefert. Ein sicheres Einbetten bräuchte entweder einen gemeinsamen Gateway mit Header-/Cookie-Session oder eine `canvas_frame`-Emission im C++-Agent-Stream plus SSE-Verdrahtung in `studio/app.js`. Ein Token in der URL oder ein Cross-Origin-Iframe ohne Header wäre ein Auth-Fehler und wurde deshalb **nicht** gebaut. Siehe `docs/v11.3/EVIDENCE.md`.

## Release

Version `11.0.2` in Header, CMake, pyproject, PyInit, README und Doc-Gates konsistent; `DOC_CONSISTENCY_PASS`, `VERSION_MANIFEST_PASS`, `SECRET_SCAN_PASS`, `git diff --check` exit 0. Reale Installer/Wheel-Artefakte mit SHA-256-Sidecars und `SHA256SUMS-v11.0.2.txt`.

*Made with love by HCSMedia & timfromhcs.*
