# HCSUDA V21 Masterplan — "Studio Modern + Local Model Hub + Agent-Bench + Self-Distillation"

Stand: 2026-12-07 (Europe/Berlin). Basis: `main` @ `a15f6af` (V20 abgeschlossen, `v10.2.0-rc.2`
veröffentlicht, CI success, 252 C++ + 48 Rust Tests grün, Timeline-Semaphores/Device-local/
GPU-Timestamps/REA-Agent MCP live). Format und Arbeitspakete folgen dem bewährten
V16–V20-Stil (Tabelle ID/Status/Ergebnis, Abnahme, Gates, Log). Dieser Plan ist der
**aktive** Plan; V20 ist abgeschlossen (`docs/v20/`).

Research-Basis: `docs/research/V21_UI_DOWNLOADER_BENCH_RESEARCH.md` (15 Quellen mit
URL+Abrufdatum+Lizenz, alle 2026-12-07 abgerufen; clean-room, kein fremder Code).

---

## 0. Auftrag des Owners (2026-12-07, sinngemäß)

1. Studio-UI/UX modernisieren (Design-Tokens, moderne Dashboard-Muster).
2. Alles aus dem Web für Studio **lokal in die EXE** einbetten (kein CDN, offline-first).
3. **Setup-Button** in der UI (ein Klick → lauffähiges lokales Setup).
4. **HuggingFace-Model-Downloader** mit **mehreren Hardware-Configs** (alle gebenchmarkt).
5. **Agentic Coding + SWE-Bench-artige Benchmarks** und "alle großen Benchmarks" —
   lokal, ehrlich gelabelt (niemals ein gefaktes SWE-bench-Label).
6. **Ergebnisse + Chatlogs zum Trainieren nutzen** nach AI-Edits —
   Teacher/Student-Distillation mit der bestehenden LoRA-Pipeline.
7. Alles als **self-healing Loop** bis zur nächsten Stable-Version abarbeiten
   (Build→Test→Fix-Zyklen, bounded, mit Checkpoints).

---

## 1. Lokaler Stand (verifiziert 2026-12-07)

| Fläche | Ist-Zustand | Lücke |
|---|---|---|
| Studio-Frontend | `src/api/rest/studio/{index.html,app.js,studio.css}`, Vanilla, eingebettet via Build; 9 Tabs; `:root`-Tokens teilweise vorhanden; `data-density="compact"` existiert; Light/Dark-Toggle existiert | Farben teils inline, kein Semantic-Layer, keine zentrale Token-Datei, Zahlen ohne `tabular-nums`, neue Flächen fehlen |
| Modell-Katalog | `GET /api/v1/models` listet ModelVault-Einträge (id/name/format/size/hash_verified, `runnable:false` fix) | Kein Download, keine HF-Suche, kein Fit-Check, kein Fortschritt |
| Model Vault | `model_store/model_vault.{h,cpp}` (list/inspect) | Keine Import-Pipeline vom HF-Hub |
| Setup | Repo-root `install.bat` + `installer/install.ps1` + Desktop-Shortcuts + Selftest-Button | Kein Setup-Button **in** der Studio-UI; kein Setup-Assistent |
| RSI/Training | `/api/v1/rsi/cycle`, `/api/v1/qlora/train`, `train_shwty_lora.py`, `hcs_lora_merge.py`, `hcs_distill_student.py`, `v95_holdout_metrics.py`, `generate_agent_dataset.py`, `train_agent_qlora.py` — alle mit Tests | Kein automatischer Chatlog→JSONL-Export mit Redaktion; kein Teacher-Trajektorien-Pfad aus dem REA-Loop |
| Agent | REA-MCP (`tools/rea_mcp/`), Event-Sourcing JSONL, `backend_llama.py`, `/api/v1/agent/stream` | Kein Benchmark-Harness, der den Loop gegen Fixtures mit Oracle bewertet |
| Benchmarks | `hcsbench` (Kernel, GPU-Timestamps seit V20-007), 8-Zeilen-Tabelle | Kein Agent-/Code-Benchmark, kein Modell-Inferenz-Benchmark-UI |

Ehrlichkeitsregel (aus V9-Kontrakt, bleibt bindend): agent-bench ist **nicht** SWE-bench;
kleine lokale Modelle sind **keine** Frontier-Modelle; GPU-offload-Claims nur mit Messung.

---

## 2. Zielbild (eine Absatz)

Nach V21 zeigt der lokal eingebettete Studio (offline, aus der EXE): eine moderne
Token-basierte Oberfläche (Semantic-Layer über den bestehenden Klassen, keine Rewrites),
einen **Setup-Wizard-Tab** (der einen Klick-Setup-Button mit echtem `/api/v1/setup/status` +
`/api/v1/setup/run` hinter sich hat, das die lokalen Komponenten prüft/repairiert), einen
**Model-Hub-Tab** (HF-Suche mit `apps=llama.cpp`-Filter, GGUF-Header-Lesung über
Range-Requests, Fit-Klassen FULL_GPU/MARGINAL/PARTIAL/RAM/OOM/UNKNOWN gegen das erkannte
Hardware-Profil, mehreren wählbaren Hardware-Profil-Konfigurationen, Fortschritt/Resume/
SHA-256-Verifikation, Download nur nach expliziter Bestätigung), einen **Agent-Bench-Tab**
(lokal,_fixture-basiert_, mit Wilson-Intervallen, Failure-Taxonomie, Event-Trail-Replay —
ehrlich als `hcs-agent-bench local v1` gelabelt, nie als SWE-bench), und eine
**Distill-Pipeline**, die freigegebene Chatlogs + Agent-Trajektorien (nach Redaktion,
Opt-in) zu JSONL exportiert, darauf LoRA/QLoRA trainiert (bestehende Skripte), mit
SLERP/TIES merged und mit held-out-Metriken evaluiert. Jede neue Fläche hat E2E-Test +
Screenshot; jeder Merge läuft die Gates; Stable-Tag nur nach Owner-Freigabe der A1–A3.

---

## 3. SOTA-Referenzen → Replikationsentscheidungen (Kurzfassung)

Vollständig mit Lizenzprüfung in `docs/research/V21_UI_DOWNLOADER_BENCH_RESEARCH.md`.

| Bereich | Replizieren (Muster) | Bewusst NICHT | Quelle (Abruf 2026-12-07) |
|---|---|---|---|
| Quant-Auswahl | GGUF-Header über HTTP-Range; exakte Layer/MoE-Größen; KV-Cache nach llama.cpp-Regeln (GQA/SWA/MLA/MTP); largest-quant-that-fits; `--json` | nvidia-smi-only (wir nutzen hcsdoctor + Vulkan-Querys) | whichquant (GPL — nur Verfahren, kein Code) |
| Fit-Klassen | FULL_GPU / MARGINAL / PARTIAL / RAM / OOM / UNKNOWN; UNKNOWN nie FITS; Icon+Text-Badges | React-Code | unsloth Studio gguf-download-card |
| Hardware-Profile | Profile-DB: 680M-UMA-16G / CPU-only-16G / dediz. 8G / dediz. 24G; Nutzbar-Bruchteile (~67/75% RAM, VRAM direkt); KV+0.6GB-Overhead-Modell; `--prefer speed|balanced|quality` | macOS-Metal-Pfad | gguf-autopilot, hffit, LLMFit |
| Downloader-Mechanik | curl/Range-Fallback, `.part`-Resume, SHA-256 vs. HF-LFS-Metadaten, Multi-Part-Gruppierung, Disk-Space-Check, CDN-Token nicht an CDN | 16-Connection-Parallelismus (erste Version: 1 Verbindung, messbar) | gguf-autopilot |
| Selektor-Ehrlichkeit | Ambiguität nie raten: strukturierter File-List-Fehler mit Selektoren `--quant/--file/--all`; `OTHER`-Bucket | Rust-Code | rust-hf-downloader |
| UI-Tokens | 3-Layer: Primitives→Semantic→Component; Legacy-Aliase; Kontrast-Test, der Tokens parst; `light-dark()`; `prefers-reduced-motion`→1ms; `tabular-nums`; Density über einen Token | Framework-Wechsel | Pithyx, Cortex, Nib, Triamorph (alle in Research-Datei) |
| Agent-Bench | Fixture-YAML + deterministischer Oracle-Command + held-out-Tests; pass@1/pass@k unbiased; Wilson-95%-CI; Failure-Taxonomie (no_edit/patch_apply_failed/wrong_fix/max_steps/protocol_violation/eval_timeout); Trajektorien-JSONL; `results/<run_id>/`-Layout | Docker-Grading (zu schwer lokal); echtes SWE-bench-Docker-Label | localagentbench, AgentEval, mcp-swe-bench, Orchard, SWE-bench-Docs |
| Distillation | SFT/LoRA auf Teacher-Trajektorien (nur erfolgreiche); Observations aus Loss; byte-exact Replay des Serving-Contexts; First-Thought-Prefix; Contract-Filtering (Rejects droppen); Split nach Quelle/Batch; Artifact-Muster | Soft-Label-Distill (braucht Logit-Zugriff, nicht über llama-server gegeben) | DuoMem (arXiv:2606.29961), Agent-Distillation (2505.17612), Iterate-Serve (2610.14576), PROOF-Gen (2608.23911), D-Skill (2610.28914) |

---

## 4. Arbeitspakete (ein aktives Paket, Checkpoint je Paket)

| ID | Paket | Abnahme |
|---|---|---|
| V21-000 | Plan + Research-Spiegel + Baseline (`ctest windows-tests` 7/7 bestätigt) + ADR-V21-001 (Tokens-Namensschema + Kein-Framework) | ADR + Plan committed; Baseline-Log in `artifacts/v21/` |
| V21-001 | **Design-Token-Layer:** `:root`-Semantic-Tokens (`--hcs-bg-primary/-secondary/-tertiary/-inset`, `--hcs-text-primary/-secondary/-muted`, `--hcs-border-subtle/-default/-strong`, `--hcs-accent/-hover/-soft`, `--hcs-status-ok/-warn/-err/-info`, `--hcs-density-row`, `--hcs-duration-*`) über bestehende Vars als Aliase; `tabular-nums` für Metric-Klassen; `prefers-reduced-motion`-Block; Kontrast-Selbsttest in `tests/ui/check_a11y.ps1` erweitert (4.5:1 Text / 3:1 Grafik) | Alle UI-Tests (routes/a11y/keyboard/e2e) grün; kein visueller Regression-Rückgang; Screenshot-Galerie neu |
| V21-002 | **Setup-Tab + Backend:** `GET /api/v1/setup/status` (Komponentencheck: Exes, Modell-Dir, Vulkan-Device, Adapter-Tools, Ports — echt ermittelt, nie hartcodiert ok) + `POST /api/v1/setup/run` (führt die sicheren Repairschritte aus: Dirs anlegen, Einstellungen validieren, Selftest-Subset; **keine** Treiber/Registry-Aktionen) + Studio-Setup-Wizard-Tab mit Schrittliste + E2E-Workflow | Neuer REST-Test (Positiv/Negativ/Bounds); `hcs_ui_e2e` erweitert; OpenAPI-Entry; Screenshot |
| V21-003 | **HF-Catalog-Backend:** `GET /api/v1/models/hf/search?q=&app=llama.cpp` (HF-Hub-API, opt-in-Netzwerk) + `GET /api/v1/models/hf/tree?repo=` (Dateiliste, Quant-Gruppierung, mmproj getrennt, OTHER-Bucket, Mehrdeutigkeit fail-closed mit Selektoren im Fehler) + GGUF-Header-Reader über Range-Requests (`tools/hcsgguf`-Bibliothek erweitert, auch via REST nutzbar) | Unit-Tests gegen lokal gespeicherte Header-Fixtures (kein Netz in Tests); Live-Test als separater opt-in-Harness; OpenAPI |
| V21-004 | **Hardware-Profil-Engine:** `hcsdoctor --json` erweitert um RAM/VRAM/UMA-Erkennung (Windows: `GlobalMemoryStatusEx` + Vulkan memory heaps/budget — bereits vorhanden — plus nutzbares Budget nach Profil) + `GET /api/v1/models/hf/fit?repo=&file=` → Fit-Klasse + Begründung (weights+KV+overhead vs. Profil-Budget) + Profil-Auswahl (auto/680m-uma/cpu-only/discrete-8g/discrete-24g) in Settings | Fit-Tests mit gefakten Header-Daten (alle 6 Klassen); `UNKNOWN` nie FITS; OpenAPI; Settings-UI |
| V21-005 | **Downloader:** `POST /api/v1/models/hf/download` (Job-Modell wie Translation-Jobs: id/status/progress/eta/sha256/cancel) mit `.part`-Resume, SHA-256 gegen HF-LFS-Metadaten, Disk-Space-Precheck, Multi-Part-Gruppierung, explizite Bestätigungspflicht (`confirm:true` im Body), Download nur nach Token-Auth, nur in Modell-Dir, Pfad-Traversal-gesichert + Studio-Model-Hub-Tab (Suche→Baum→Fit-Badges→Bestätigen→Fortschritt→Vault-Refresh) | REST-Job-Tests (Start/Fortschritt/Cancel/Fail/Resume-Sim); `tests/api/test_hf_downloader.py`; UI-E2E; OpenAPI; Screenshots |
| V21-006 | **Agent-Bench-Harness:** `tools/agent_bench/` (Python): Fixture-YAML (fixture-Repo + prompt + oracle-commands + optional held-out + timeout/max_turns), Runner isoliert je Run in Tempdir, treibt den REA-Loop (oder OpenCode-Adapter, ehrlich gelabelt), sammelt Trajektorien-JSONL + patch.diff + Oracle-Ergebnis, berechnet pass@1/pass@k unbiased + Wilson-95%-CI + Failure-Taxonomie + Token/Latenz, schreibt `results/<run_id>/{results.jsonl,summary.json,instances/}` + `report.md` | `tests/agentbench/` mit Mock-Agent (deterministisch): alle Failure-Klassen einmal erzeugt; CI-Harness grün ohne Netz; Label überall `hcs-agent-bench local v1` |
| V21-007 | **Fixtures + erste echte Runs:** 8–12 Fixtures aus dem eigenen Repo-Muster (bugfix/feature/test/refactor/docs, easy→hard, je mit deterministischem Oracle) + mindestens eine echte Referenz-Hardware-Ausführung mit kleinem lokalem Modell (llama-server) — Ergebnisse ehrlich veröffentlicht (auch wenn schwach) | `artifacts/v21/agentbench/<commit>/` mit vollständigen Trajektorien; Report im Repo-Index; keine Frontier-Claims |
| V21-008 | **Log→Dataset-Exporter:** `scripts/export_chat_dataset.py`: freigegebene Chat-Sessions + REA-Event-Trails → JSONL (chat-Format), PII-Redaktion (Token-/Key-/Pfad-Muster, wiederverwendet aus `hcs_rsi2.py`-Redaktor), Dedup, Familien-Overlap-Check, Split nach Quelle (byte-exact Replay-Prinzip: identischer Prompt-Builder wie Serving), Opt-in-Flag + Bestätigung nötig | `tests/inference/test_export_chat_dataset.py` (Redaktion/Dedup/Split-Integrität/Kein-Optin-ohne-Freigabe); kein PII in Fixtures |
| V21-009 | **Teacher/Student-Distill-Run:** Teacher = größtes verfügbares lokales Modell (llama-server), Student = bestehende QLoRA-Pipeline (`train_agent_qlora.py`/`hcs_distill_student.py`) auf dem Export-Dataset; nur erfolgreiche Trajektorien; Observations aus Loss; Merge (SLERP/TIES) + held-out-Eval (`v95_holdout_metrics.py`); Vergleich Base vs. Distilled ehrlich tabelliert | `artifacts/v21/distill/<commit>/` mit Train-Report (seed, steps, loss), Merge-Hashes, held-out-Tabelle; RSI-Loop kann das Distill-Ergebnis optional nutzen (V20-Event-Trail bleibt Replay-Quelle) |
| V21-010 | **UI-Polish + Galerie:** Alle neuen Tabs in 1440x900/1280x800/390x844; Kontrast-Test grün; Keyboard-Pfad für Wizard/Downloader/Bench; Leere/Lade/Fehler-Zustände überall; Screenshots versioniert mit Commit-Metadaten | `docs/screenshots/v21/` vollständig; `check_routes`/`check_a11y`/`check_keyboard`/`check_e2e_workflows` grün |
| V21-011 | **Doku + Claims:** README (Modell-Hub, Setup, Agent-Bench-Label, Distill-Sektion), `docs/AGENT_STATUS.md`, `docs/KNOWN_LIMITATIONS.md` (Netzwerk nur opt-in, UNKNOWN-Fit, kein SWE-bench-Label, Distill = kleines-Modell-SFT), `CLAIMS_LEDGER`-Update, `BENCHMARK_PROTOCOL`-Erweiterung (Agent-Bench-Metrik-Definitionen + Wilson-CI-Regel) | DOC_CONSISTENCY_PASS; SECRET_SCAN_PASS; Claims je Zeile evidenzgeleitet |
| V21-012 | **Stable-Pfad:** Full-Sweep (6 Presets + Rust + Gates + Screenshots + Galerie), Release-Kandidat `v10.3.0-rc.1` (Features) — Stable-Tag-Entscheid bleibt Owner (A1–A3) | Alle Gates grün; Release-Dokumentation; Owner-Entscheid dokumentiert |

**Loop-Betrieb (self-healing):** Je Paket: Beobachten → Reproduzieren → kleinster Fix →
gezielter Test → volle Abnahme → Checkpoint (`docs/v21/STATUS.md`) → fokussierter Commit.
Fehlerklassen nach V9-Kontrakt; max. 3 evidenzgeleitete Ansätze pro Failure, dann
Blocker-Eintrag + weiter mit unabhängigem Paket. Kein unbegrenzter Unattended-Modus;
bounded Session-Skript bleibt verfügbar (`scripts/agent-session.ps1` unverändert).

---

## 5. Gates (V21)

| Gate | Kriterium |
|---|---|
| UI-G1 | Kontrast-Test (4.5:1/3:1) parst die Token-Werte und schlägt bei Verstoß fehl |
| UI-G2 | Jede neue Fläche (Setup/ModelHub/AgentBench/Distill) hat E2E + Screenshot + Leere/Lade/Fehler |
| NET-G1 | Kein Netzaufruf ohne expliziten User-Trigger; Tests laufen ohne Netz (Fixtures) |
| NET-G2 | Download nur mit Token-Auth + `confirm:true` + Disk-Precheck + Pfad-Containment |
| FIT-G1 | Alle 6 Fit-Klassen durch Tests gedeckt; `UNKNOWN` niemals als FITS behandelt |
| BENCH-G1 | pass@k unbiased + Wilson-95%-CI auf jeder Rate; Failure-Taxonomie je Run |
| BENCH-G2 | Label `hcs-agent-bench local v1` überall; kein SWE-bench-Claim in UI/README |
| DIST-G1 | Kein Training/Export ohne Opt-in-Freigabe; Redaktion-Test deckt Key/PII/Pfad-Muster |
| DIST-G2 | Held-out-Eval ohne Familien-Overlap; Base-vs-Distilled ehrlich tabelliert |
| G-Sweep | Vor Merge/Tag: 6-Preset-Sweep + Rust-Suite + alle Vertrags-Gates + Galerie |

---

## 6. Basisdaten-Politik (unverändert aus V20, nie pushen)

HF-Tokens (falls User eines setzt) nur in lokaler ENV/Secrets-Datei; Modelle nur im
Modell-Dir; Bench-Results als Artefakte mit Commit-Metadaten; Chat-Rohlogs bleiben lokal,
nur redigierte/opt-in-Datasets gehen in `artifacts/` (und selbst die nur nach Owner-Freigabe
für Commits — sonst `artifacts/local/`).

---

## 7. Log

- 2026-12-07: Plan erstellt nach Repo-Stand-Analyse (main @ a15f6af, V20 abgeschlossen,
  rc.2 live) und 4 Web-Research-Runden (HF-Downloader/Quant-Selection, UI-Tokens/Dark-Dashboards,
  Distillation-Papers 2026, lokale Agent-Bench-Harnesses). Research-Spiegel committed.
  V21-000 startet.

*Made with love by HCSMedia & timfromhcs.*
