# V40 API-Sync — Routen gegen OpenAPI geprüft (2026-12-14)

Methode: alle Routen-Literale aus `src/api/rest/rest_server.cpp` extrahieren,
gegen `docs/api/openapi.json` (Pfade) diffen (`docs/v40/api_drift.py`).

Ergebnis vor Fix: C++ 47 Literale, OpenAPI 47 Pfade — **echter Drift**:
`/api/v1/dllm/frames` (GET, `dllmFramesJson()`) fehlte in der Spezifikation.

Fix: Pfad in `openapi.json` eingetragen (48 Pfade), Gate fährt erneut grün:
`OPENAPI_PASS (48 paths, 8 required endpoints)`.

Verbleibende, **erklärte** Differenzen (keine Drift):
- C++-Präfixe `/api/v1/jobs/` und `/api/v1/models/hf/download/` ↔ OpenAPI
  `/api/v1/jobs/{id}` und `…/download/{id}` (gleiche Routenfamilien, einmal als
  Prefix-Match im Code, einmal parametrisiert in der Spezifikation).
- `/ui/` steht nur in der OpenAPI; serviert wird die Seite über den UI-Handler
  (`uiPage`) ohne Straßen-Literal im Rest-Server.

MCP: `tools/list` + `tools/call` implementiert (12 Tools), `initialize` auf dem
modernen Protokoll (2026-07-28, stateless) bewusst unavailable — entspricht der Spec-Richtung.
