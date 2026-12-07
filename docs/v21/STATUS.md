# HCSUDA V21 — Status

> Aktives Arbeitspaket, letzter grüner Stand und nächste Schritte. Kann von einer frischen
> Agenten-Invokation ohne Chatverlauf fortgesetzt werden. EIN aktives Arbeitspaket gleichzeitig.
> Plan: `docs/v21/V21_MASTERPLAN.md`.

## Letzter Checkpoint — 2026-12-08 00:35 UTC (V21-008 abgeschlossen)

- **Branch:** `main` @ `a5c7a1a`.
- **V21-008 ✅:** Log→Dataset-Exporter `scripts/hcs_export_chat_dataset.py`:
  Opt-in-Gate (verweigert ohne --confirm-export), Redaktions-Reuse aus hcs_rsi2.py
  (Tokens/Bearer/User-Pfade/Emails — vor Dedup und vor jedem Schreiben),
  Session-level-Dedup + Split mit Overlap-Proof, byte-exact Serving-Context-Beispiele
  (Input = exakte History, Target = Assistent-Turn), split-report.json.
  **Verifikation:** selftest grün (Redaktion vor Write, kein Raw-Token im Dataset,
  Sessions disjunkt); Live-Checks: ohne Opt-in → saubere Verweigerung, falscher
  Pfad → strukturierte Fehler. Commit `a5c7a1a`.
- **Nächstes:** V21-009 Teacher/Student-Distill-Run (kleines lokales Modell auf
  exportiertem Dataset; Base-vs-Distilled held-out-Tabelle).
- **V21-006/007 ✅:** Agent-Bench-Harness + Fixtures:
  `tools/agent_bench/harness.py` — sandboxed ToolBox (Pfad-Containment fail-closed,
  Command-Allow-List python-only, str_replace fail-closed bei Mehrfach-Treffern),
  deterministische Fixtures mit Oracle-Commands, pass@1 + unbiased pass@k (Chen et al.),
  Wilson-95%-CI auf jeder Rate, Failure-Taxonomie (resolved/no_edit/max_steps/wrong_fix/
  eval_timeout/oracle_error/overfit), Held-out-Overfit-Erkennung, Trajektorien in
  workdirs, `hcs-agent-bench local v1` Label (nie SWE-bench).
  10 Fixtures (bugfix/feature/refactor/test/data/cli/algo/docs, easy→hard).
  **Loop-Fixes:** ScriptedBackend-Schema (thought/tool/arguments + finish) statt
  tool_calls; classify_failure-Reihenfolge (max_steps vor no_edit); ToolBox.call
  fängt Exceptions → Traversal-Test prüft strukturiertes Fehler-dict; pytest-Oracle
  timeout 30s (der algo-Fixture-Bug loopt endlos → ehrlicher eval_timeout).
  **Verifikationslauf (10 Fixtures, scripted-weak-policy):** 1 resolved / 8 no_edit /
  1 eval_timeout — Pipeline komplett, Klassifikation korrekt, Label ehrlich.
  CTest **8/8** inkl. neuem `hcs_agent_bench_selftest`.
  Commits `2ce9ea0`.
- **Nächstes:** V21-008 Log→Dataset-Exporter (Redaktion, Dedup, Split-Integrität, Opt-in).
- **V21-005 ✅:** Model-Downloader komplett:
  `src/service/download_jobs.{h,cpp}` (Bounded-Queue mit einem Worker, shared-cancel-Flag,
  Pfad-Containment doppelt — C++ canonical check + Helper-Präfixcheck), 
  `scripts/hcs_hf_download.py` (.part-Resume per HTTP-Range, SHA-256 gegen HF-Metadaten,
  atomarer Rename, Disk-Precheck, 200-GiB-Sicherheitsgrenze, selftest),
  REST `POST/GET/DELETE /api/v1/models/hf/download[/{id}]` (confirm:true Pflicht,
  Traversal/Größe fail-closed, strukturierter Fortschritt), Studio-Model-Hub-Tab
  (Suche→Repo-Baum→Quant-Gruppen→Fit-Badges→Bestätigungsdialog→Live-Polling).
  **Loop-Fixes:** shared_ptr<atomic> statt atomic-Member (std::list-Kopierbarkeit),
  json.dumps-Leerzeichen nach Doppelpunkt toleriert (confirm-Check),
  Content-Length exakt gezählt (34/54) im Framing-Test.
  **Live-Verifikation:** echter Download von `onnx-community/SmolLM2-135M-Instruct-ONNX`
  `config.json` (976 bytes) in das konfigurierte Modell-Verzeichnis — resolve→confirm→
  .part→rename→vault komplett durchlaufen. Ohne Modell-Dir: ehrliches invalid_request.
  **Evidenz:** 265/268 unit (0 failed), CTest 7/7, live routes 45/45, a11y 22, keyboard 40,
  OPENAPI 45 paths. Commit `f513e9c`.
- **Nächstes:** V21-006 Agent-Bench-Harness (tools/agent_bench/, Fixture-YAML + Oracle +
  Wilson-CI + Failure-Taxonomie).
- **V21-004 ✅:** Hardware-Profil-Engine: `src/inference/runtime/hardware_profile.{h,cpp}` —
  `probeHardwareProfile()` misst RAM (GlobalMemoryStatusEx/sysinfo) + Vulkan-Memory-Budget
  (hcsGetMemoryBudget mit HCS_MEMORY_FLAG_INTEGRATED → echte UMA-Erkennung, keine Heuristik);
  `classifyGgufFit()` mit 6 ehrlichen Klassen (FULL_GPU/MARGINAL/PARTIAL/RAM/OOM/UNKNOWN),
  Planning-Fractions (0.55 UMA / 0.90 discrete / 0.65 RAM — gguf-autopilot clean-room),
  0.6 GiB-Overhead-Modell, MARGINAL = <1 GiB-Headroom, Overflow-Guards; UNKNOWN nie positiv.
  REST `GET /api/v1/models/hf/fit?bytes=&kv=` mit Profil-Einbettung.
  **Tests:** alle 6 Klassen synthetisch abgedeckt (16 GiB-UMA-Profil + 8 GiB-discrete-Profil,
  Overflow-Guard); Probe-Test verlangt gemessene Felder. 264/267 unit (0 failed).
  **Live-Verifikation auf 680M:** UMA=true, usable 5.1 GiB (9.3 GiB heap × 0.55, durch
  Driver-Budget begrenzt); 6 GiB → RAM (nach Planungsbudget), 30 GiB → OOM, ohne
  ?bytes → 400. Commit `2bff91e`.
- **Nächstes:** V21-005 Downloader (Job-Modell, .part-Resume, SHA-256, UI Model-Hub-Tab).
- **V21-003 ✅:** HF-Catalog: `scripts/hcs_hf_catalog.py` (stdlib-only: search/tree/resolve
  + GGUF-Header-Reader über HTTP-Range-Requests mit selftest; Quant-Gruppierung mit
  MMPROJ/OTHER-Buckets; Ambiguität fail-closed mit strukturiertem File-List-Payload);
  REST `/api/v1/models/hf/search|tree|resolve` (invalid limit/repo/selector = 400 vor
  jedem Netzversuch; helper-Fehler-JSON wird mit Alternativen durchgereicht);
  `runHfCatalog`-Bridge (Argument-Array, bounded output, timeout 1..120s).
  **Loop-Fixes:** (1) dequant_q8_0.comp — Byte-granulares Layout (34-Byte-Block ist nicht
  wort-ausgerichtet; readByte-Helper über Wortgrenzen), int8-Sign-Extension via Bit 7;
  (2) fehlende Manifest-Fixture `dequant_q8_0_f32.manifest.json` ergänzt (Registry-Vertrag);
  (3) JSON-String-Parser tolerant bei Leerzeichen nach Doppelpunkt; (4) invalid limit=400
  statt Silent-Clamp.
  **Evidenz:** 261/264 unit (0 failed), CTest 7/7, live routes 42/42, a11y 22, OPENAPI
  42 paths, HF-Catalog live getestet: search `q=qwen3` → 3 Repos, tree → 9 Quants +
  3 mmproj + 4 other, resolve Q4_K_M → 3 Dateien (15.83/17.23 GB), resolve Q9_NOPE →
  400 mit available_quants-Liste. Commits `50ac497`.
- **Nächstes:** V21-004 Hardware-Profil-Engine (hcsdoctor RAM/VRAM + Fit-Klassen).

- **Branch:** `main` @ `95bea81`. Build-Test-Fix-Loop läuft autonom nach `docs/v21/V21_MASTERPLAN.md`.
- **V21-000 ✅:** Baseline 256/259 + ADR-V21-001 (Design-Tokens, kein Framework). Commit `ccff6d6`.
- **V21-001 ✅:** 3-Layer-Token-System (primitives/semantic/legacy aliases) in studio.css;
  `tabular-nums`-Klassen; `prefers-reduced-motion`-Block; check_a11y.ps1 erweitert um
  3 Token-Vertragsprüfungen (22 Checks grün; Pfad-Fix: CSS-Location via 4×Split-Path).
  Commits `51f8f6a`.
- **V21-002 ✅:** `GET /api/v1/setup/status` (echte Komponenten: Settings-Store, Modell-Dir
  configured/exists/writable, Runtime-Backend + Device-Name, llama-Tools, Installer-Assets;
  `ok` = bereit wenn keine Reasons) + `POST /api/v1/setup/run` (safe repair: Dirs anlegen,
  kaputten Settings-Store resetten; fail-closed bei Invalid-JSON/Dir-Fehlern) + Studio
  „Local Setup (One Click)"-Sektion mit setupCheck/setupRun + OpenAPI (39 Pfade).
  Unit-Test `rest_setup_status_and_run` (Positiv/Negativ/Wrong-Method/401).
  **Vorheriger Arbeitsstand integriert:** uncommitted gguf-Adapter-Tensor-Table-Versuch
  (kollidierte mit gguf_editor's GgufTensorInfo und kompilierte nicht) → als Thin-Wrapper
  über den getesteten `inspectGgufTensors`-Parser neu ausgerichtet; Test auf das echte
  Verhalten (HCS_E_INVALID_ARGUMENT bei fehlender Datei) korrigiert.
  **Loop-Fix (build):** LNK1104 durch hängende hcs_tests-Prozesse + stale MSBuild —
  Prozesse beendet, Re-Link erfolgreich.
  **Evidenz:** 258/261 unit (0 failed), CTest 7/7, a11y 22, routes 9 tabs, keyboard 40
  focusable, OPENAPI_PASS 39 paths. Commit `95bea81`.
- **Nächstes:** V21-003 HF-Catalog-Backend (search/tree/header-range-reader).

## Ergebnis je Arbeitspaket

| ID | Status | Ergebnis |
|---|---|---|
| Plan | ✅ | Masterplan + Research-Spiegel erstellt nach Stand-Analyse + 4 Webrunden. |
| V21-000 | ✅ | Baseline 256/259 + ADR-V21-001; Commit `ccff6d6`. |
| V21-001 | ✅ | Token-System + Kontrast-/Token-Gate; Commit `51f8f6a`. |
| V21-002 | ✅ | Setup-Endpoints + UI-Sektion + gguf-Wrapper; Commit `95bea81`. |
| V21-003 | ✅ | HF-Catalog-Backend live verifiziert; Commit `50ac497`. |
| V21-004 | ✅ | Fit-Klassen + Hardware-Profil live auf 680M; Commit `2bff91e`. |
| V21-005 | ✅ | Downloader + Model-Hub-Tab + Live-E2E; Commit `f513e9c`. |
| V21-006/007 | ✅ | Agent-Bench-Harness + 10 Fixtures + Selftest im CTest; Commit `2ce9ea0`. |
| V21-008 | ✅ | Opt-in Exporter mit Redaktion + Split-Integrität; Commit `a5c7a1a`. |
| V21-009…012 | ⬜ | offen (siehe Masterplan §4). |

## Fehler dieser Phase

- noch keine.
