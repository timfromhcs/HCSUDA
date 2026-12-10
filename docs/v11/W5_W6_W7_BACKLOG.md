# v11.1 Backlog — W5/W6/W7 evidence and honest boundaries (2026-12-10)

## W5 — Server-Admission (teilweise umgesetzt, PASS im Python-Pfad)

| Package | Status | Evidence |
|---|---|---|
| Scoped-Token-Rollen `read` / `inference` / `admin` | GREEN | `tools/hcsdllm/server.py`: `roles = {read:0, inference:1, admin:2}`; `Bearer read:<secret>` darf GET, nicht POST; `Bearer inference:<secret>` darf POST, nicht DELETE; Plain-Token bleibt `admin` (rückwärtskompatibel). Selftest 20/20. |
| Einheitlicher `plan/dryRun`-Pfad (`hcsdllm`) | GREEN | `GET /api/v1/admission/plan` liefert Backend, Budget, Thermik, Scopes, `orphan_processes:0`; `POST /api/v1/dllm/generate` mit `dry_run:true` liefert Plan ohne Job und ohne Frames. Memory/Thermal-Guard unverändert fail-closed. |
| Token-Auth auf **jedem** Endpoint | GREEN | unverändert aus V25.3; 401 ohne Token auf `/health`, `/v1/models`, `/api/v1/dllm/status`, `/ui/canvas`; zusätzlich 403 bei Role-Mismatch. |
| Orphan/Watchdog | GREEN (strukturell) | der Python-Server startet keine Kindprozesse; `orphan_processes:0` im Admission-Plan; Process-Group-Kill bleibt für den C++-Job-Runner gefordert. |
| **`hcsbridge-rest` auf denselben Pfad heben** | **BLOCKED** | C++-REST-Contract-Änderung erfordert Native-Rebuild; MSVC-BuildTools weiterhin exit 1602 ohne Admin. Kein Fake-Claim; bleibt v11.2-Backlog. |

Commands: `python tools\hcsdllm\server.py --selftest` → `{"checks":20,"passed":20,"failed":[]}`; `python tests\scripts\test_hcsdllm.py` → `{"checks":9,"passed":9,"failed":[]}`; `git diff --check` → exit 0.

## W6 — Cross-Backend-Parität (NOT RUN, präziser Blocker)

| Prüfung | Status | Grund |
|---|---|---|
| CPU-DLM-Reference-Selftest | GREEN | `python scripts\hcs_dlm_reference.py selftest` → exit 0, Mask-/Snapshot-Fixtures ok. |
| Fixture-Parität (`hcsdllm` vs. CPU-Reference) | GREEN (nur Fixtures) | identische deterministische Snapshot-Form; `synthetic:true` auf beiden Seiten. |
| CPU ↔ Vulkan Logit-Diff mit echtem Modell | NOT RUN | kein Modell-Download freigegeben (Q-17 Owner-Gate); kein GGUF lokal. |
| CPU ↔ CUDA sm_61 Logit-Diff | BLOCKED | kein CUDA-Toolkit (Admin nötig); Tesla P4 (TCC) ist kein Vulkan-Device (siehe `docs/v11/evidence/backend-llama-b13095.json`), daher CUDA-12-Lane erforderlich. |
| Vulkan-Backend im nativen HCSUDA-Build | PARTIAL | `build/v11-vulkan` konfiguriert/gebaut, CTest 14/15 (nur `hcs_unit` MinGW-Segfault); kein Lauf mit echtem Modell. |

**Entscheidung:** kein "Parität"-Claim ohne echtes Modell und echte Backends. Die Leiter aus `zolotukhin.ai` ("Queue, Packet, Doorbell, Fence, No-op, Copy, Dispatch, Kernel, Token, Graph") bleibt unerfüllt ab Token-Ebene; v11.2 beginnt dort.

## W7 — UI/UX-Erweiterungen (PARTIAL)

| Prüfung | Status | Evidence |
|---|---|---|
| Bestehende UI-Gates | GREEN | `hcs_ui_keyless_check.py check` → `ok=true`; CTest `hcs_ui_capture`, `hcs_ui_a11y`, `hcs_ui_keyboard`, `hcs_ui_routes`, `hcs_ui_e2e` im Vulkan-Build alle Passed. |
| Canvas-Viewer self-contained | GREEN | `GET /ui/canvas`, 9/9 Regression (Scrub/Replay, `synthetic`, a11y, `prefers-reduced-motion`, Tokens). |
| Canvas in der **StudioSurface** verdrahtet | BLOCKED |Embedded C++-UI (`GET /ui/`) ändern requiring Native-Rebuild/MSVC; kein Admin. Bleibt v11.2. |
| Neue Model-Hub-Confirm/Cancel-E2E | BLOCKED | gleicher Grund; vorhandene UX bleibt unverändert grün. |

## Gesamt

W5-Python-Pfad ist绿色 und gepusht. W6 und W7 sind **nicht** als PASS ausgegeben; sie haben präzise Blocker (Admin/MSVC, kein Modell-Download, keine Native-Rebuild-Möglichkeit). Damit bleibt die v11.0.0-Stable-Erklärung ehrlich: sie bezog sich auf die in `docs/v11/HARD_GATE.md` gemessenen Gates, nicht auf diese Backlog-Waves.

*Made with love by HCSMedia & timfromhcs.*
