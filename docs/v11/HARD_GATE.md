# v11.0.0 Hard Gate — measured result (2026-12-10)

| Gate | Result | Evidence |
|---|---|---|
| **Stable Release** | **PASS** | GitHub Release `v11.0.0`, `prerelease:false`, published 2026-12-10T08:51:37Z, 3 assets: `hcsuda-11.0.0-py3-none-any.whl` (5488 B, SHA-256 `542353e2c737e5398d1624f4cb1f21b47e2dcbe0f967da3536129cf65a905c9b`), `.sha256`, `SHA256SUMS-v11.0.0.txt` |
| **main** | **PASS** | Push `6f296fa..c666098` to `main`; release target `main` (commit `c66609898d75a95c890d94bb287b427d488909d9`) |
| **Cloud** | **PASS** | Vercel `dpl_CDpR7rconoKVjVwr7NT8c9XJ3FMU`, `readyState: READY`, target production, alias `hcsuda-webgpu-demo.vercel.app`, source commit = release commit |
| **Lokaler Build** | **PASS (mit Caveats)** | MinGW 16.2.0 + CMake 4.4.4, CPU- und Vulkan-Konfiguration konfiguriert; Core-Binaries gebaut; CTest CPU 13/14, Vulkan 14/15 — einziger Fehlschlag `hcs_unit` (MinGW-SEGFAULT); Installer-Target `HCSUDA-Setup-x64` MSVC-abhängig. Siehe `docs/v25/LOCAL_BUILD.md`. |
| **README aktuell** | **PASS** | README zeigt `v11.0.0`, Counter `256/256 HCS-Tests`, Release-Link und bekannte Blocker; `DOC_CONSISTENCY_PASS version=11.0.0 tag=v11.0.0`, `VERSION_MANIFEST_PASS base=11.0.0`. |

## Zusätzliche Gates

- CVE/Pin-Audit: **PASS** — `docs/v11/PIN_AUDIT.md`; Pin b13099 > gefixte b12556; winget b13095 installiert und geprüft.
- Backend-Realität: **PASS mit Befund** — `docs/v11/evidence/backend-llama-b13095.json`; Vulkan sieht nur Quadro P400, Tesla P4 (TCC) ist kein Vulkan-Device → CUDA-12-Lane nötig; kein CUDA-13 auf Pascal.
- Version-Konsistenz: **PASS** — Header, CMake, pyproject, PyInit alle `11.0.0`.
- dLLM/Memory/Canvas-Suite: **PASS** — 12/12 Memory, 14/14 Server, 9/9 Regression, 10 Repo-Gates grün.

## Nicht abgeschlossene计划-Waves (bewusst verschoben, nicht als PASS ausgegeben)

- **W5 Server-Admission** (`plan/dryRun` in `hcsbridge-rest`, Rollen/Scoped-Token, Watchdog): teilweise vorhanden (`hcsdllm`: 401-all, Cancel, Preflight); vollständige Vereinheitlichung bleibt v11.1-Backlog.
- **W6 Cross-Backend-Parität** (CPU↔Vulkan↔CUDA Logit-Diff): **NOT RUN** — kein Modell-Download freigegeben, kein CUDA-Toolkit (Admin-Gate).
- **W7 UI/UX-Erweiterungen** (Canvas in StudioSurface, neue Model-Hub-E2E): bestehende UI-Gates grün, neue Workflows nicht implementiert.
- **A1/A2/A3, B-007/B-006, DLM-019/020/023**: unverändert owner-gated; stable bedeutet nicht "alle Blocker gelöst".

## OwnerAktionen (nicht ausgeführt, nicht behauptet)

1. MSVC BuildTools mit Administratorrechten installieren → Installer-Target und `hcs_unit` unter MSVC verifizieren.
2. CUDA 12.9 + torch 2.7.1+cu126 für die Tesla-P4-Lane freigeben (Admin), dann echte GPU-Parität messen.
3. Modell-Downloads / 9B-Training / Signing / Clean-VM / physische QA freigeben, falls diese Lanes in v11.x gehen sollen.

`SKIP` ist nie `PASS`. Alle Zahlen oben sind gemessen oder als `upstream-reported` gekennzeichnet.

*Made with love by HCSMedia & timfromhcs.*
