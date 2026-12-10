# Masterplan V26 — Self-Healing Loop Agent: Reconciliation → Build/Test/Fix → Hard Gate

> **Owner / Attribution:** HCSMedia & `timfromhcs`.
> **Document type:** active, evidence-backed masterplan. Ergänzt und überarbeitet `docs/v25/MASTERPLAN_SELF_HEALING_LOOP_V25_3.md`, `docs/MASTERPLAN_SELF_HEALING_LOOP.md` (V25.1) und `docs/v15/MASTERPLAN_V15_SELF_HEALING_LOOP.md` (proposed). Ältere Pläne bleiben historisches Quellenmaterial, werden aber nicht stillschweigend reaktiviert.
> **Created:** 2026-12-10T17:15Z. **Working copy:** `D:\HCSUDA` (Backup `C:\Users\t666m\Documents\Standardprojekt\HCSUDA`).
> **Trigger (Owner, 2026-12-10T17:01Z):** „Analysiere das Repo alle Pläne readme stand Software stand diff zu main offene aufgaben und suche offene fragen im netz und schreibe dann wenn du ein vollständiges Bild hast einen neuen langen ausführlichen Self Healing Loop Agent Masterplan und sobald der steht und ehrlich formuliert ist mit harten gates arbeite weiter im Build test fix loop."
> **Authority order:** Owner instruction 2026-12-10 → `AGENTS.md` (16 Non-Negotiable Rules) → `MODEL_TO_DIFFUSION.md` → dieser Plan → `docs/STATUS_CURRENT.md` (Single Source of Truth für Release/Version) → `docs/dlm/STATUS.md`, `docs/v25/*` (Living Ledger, **mit den in §4 dokumentierten Korrekturen**) → historische V1–V25-Pläne nur als Material.
> **Loop constraint:** „weiter bis Ende" = bounded until DoD (§13), nicht endlos. Es gibt **ein** aktives Work Item, maximal drei materially verschiedene, evidenzgestützte Reparaturen pro Failure, dann ein präziser Blocker. `SKIP` ist nie `PASS`. Kein Gate-Bypass, kein Self-Claim, keine erfundene Zahl/kein erfundener Hash/Exit-Code.
> **Wichtig:** Dieser Plan ist Analyse + Arbeitsvertrag, **kein** Beweis für Release, Cloud-Deploy, Modelltraining, CUDA-Build oder Promotion. Alles Nicht-Gemessene bleibt `PENDING`, `PARTIAL`, `BLOCKED` oder `SKIP`.

---

## 0. Kurzfassung (Deutsch)

Das Repo ist in den Details oft präzise, in der Gesamtsicht aber **inkonsistent**. Drei verschiedene Versionserzählungen (10.2.0-rc.3, 13.0.0, 14.0.0), vier verschiedene `main`-SHAs, ein veralteter lokaler `main`-Ref, eine divergente V25.3-Branchspitze und ein DLM-Ledger, das teils „Modell nicht lokal" und teils „SHA verifiziert" sagt, stehen nebeneinander. Der echte, heute messbare Stand ist: `HEAD == origin/main == 51ba2d9` mit Produktversion **14.0.0**; MSVC-lokale Builds sind historisch grün (15/15, 14/14), der MinGW-Portabilitäts-Build ist **rot** (`hcs_unit`, Access-Violation bei `rest_v11_inference_contract_is_truthful`, heute reproduziert mit Exit `-1073741819`); Python-/Doc-/DLM-Fixture-Gates sind grün; DLM ist Fixture-Forschung, kein promotetes Modell; B-007 (Vulkan-9B-OOM) bleibt hart.

Die neue Web-Recherche liefert drei entscheidende Delta-Erkenntnisse: (1) `dQwen3.5` (arXiv 2609.20751, Apache-2.0) ist eine reale, veröffentlichte Hybrid-DLM-Adaptation von Qwen3.5 in 0.8B/2B/4B/9B — aber sie braucht `transformers>=5.13`, `torch 2.7.1+cu128` und Triton/CUDA und ist damit auf dem Pascal-P4 **nicht** direkt lauffähig; (2) llama.cpp unterstützt Qwen3.5 AR (PR #19468, GATED_DELTA_NET #19504) und hat ein Diffusion-CLI für Dream/LLaDA/RND1, aber **keinen** veröffentlichten dQwen3.5-Diffusion-Pfad — die eigene CPU-Oracle-Lane bleibt therefore der ehrliche Referenzpfad; (3) PyTorch-Pascal endet bei cu126 (2.6.0–2.14.1); cu128 und CUDA 13 entfernen sm_60/61 endgültig.

Daraus folgt die Reinfolge dieses Plans: **REC** (Ledger reconcile) → **FIX** (echter roter MinGW-Test) → **VERIFY** (aller Gates auf dem finalen Tree) → **REL** (nur mit Owner-freigegebenem Release-Pfad). Ein Release-Behauptung ohne BUILD-Artefakt und ein Cloud-Behauptung ohne HTTP-200-Beweis werden nicht akzeptiert.

---

## 1. Analyse: Git-Realität, Clone, Diff zu main

### 1.1 Gemessene Ref-Lage (2026-12-10T17:03Z, `git rev-parse` / `git branch -vv`)

```text
HEAD                 51ba2d9bbd61a6098a43a6171631cb2e654689ba
origin/main          51ba2d9bbd61a6098a43a6171631cb2e654689ba
main (lokal)         120d10efe783664ff2dec473bd926ea483ccfb42   [origin/main: behind 30]
feat/v25-cuda-self-healing-loop  3949cdb…  (divergente Einzelspitze über 120d10e)
aktiver Branch       build/mingw-portability  [origin/main] +0 -0
Working Tree         keine modifizierten tracked Dateien
Untracked            .venv-cuda-pascal/ , dist/
git diff --check     EXIT=0
```

**Konsequenz:** Jeder Vergleich `git diff main...HEAD` gegen den **lokalen** `main` ist irreführend (30 Commit-Differenz, 85 Dateien, 4808 Insertions). Der korrekte Vergleich ist `origin/main == HEAD`. Der lokale `main`-Ref wird ohne Owner-Freigabe nicht verschoben; er ist nur ein veralteter Clone-Ref, keine Nutzerarbeit. `AGENTS.md:4` nennt weiterhin `feat/v24-model-factory-dlm-diffusion` als aktiven Branch — das ist veraltet und wird in REC-002 korrigiert.

### 1.2 Was auf dem aktuellen Tree tatsächlich liegt

- Produktversion **14.0.0** in `CMakeLists.txt:4`, `include/hcsuda/hcsuda_version.h:15`, `python/pyproject.toml:7`, `python/hcsuda/__init__.py:18`, `docs/STATUS_CURRENT.md:9-13`.
- Rust-Workspace (`Cargo.toml:6`) und `docs/release/sbom.json:9` hängen bei **10.2.0-rc.3** → REC-004.
- V25.3-Artefakte (Masterplan, `hcs_mem_budget.py`, `tools/hcsdllm`, Canvas) sind **committet** im aktuellen Tree, nicht mehr uncommitted wie im V25.3-Status beschrieben.
- Der in `AGENTS.md:17` als „owner dirty" geschützte Test `tests/unit/test_ir_vulkan.cpp` ist hier **sauber/committed** — er wird trotzdem nicht angefasst (Rule 2).
- `dist/` enthält 9 Wheels (10.2.0rc3 … 14.0.0), `.venv-cuda-pascal/` Python 3.11.9 + torch 2.7.1+cu126. Beide sind untracked und bleiben unangetastet.

### 1.3 Historischer opencode-Work (aus V25.3 übernommen, nicht neu bewertet)

Ein Clone auf `C:`, reflog `clone:` → `checkout -b feat/v25-cuda-self-healing-loop`; Spiegelung nach `D:\HCSUDA` per robocopy (exit 1 = Erfolg, 2151/2151 Dateien). Der V25.3-Work bestand aus Docs + `hcs_mem_budget.py` + venv; zwischenzeitlich wurde er in 21 Commits auf `origin/main` integriert (v11 → v15 Release-Kette). Die divergent lokale Branchspitze `3949cdb` bleibt als historischer Zeuge erhalten.

---

## 2. Planinventar (vollständig, mit Zweck und Status)

| Kategorie | Dateien | Status / Bedeutung |
|---|---|---|
| **Autoritative Betriebsregeln** | `AGENTS.md`, `MODEL_TO_DIFFUSION.md`, `docs/dlm/MODEL_TO_DIFFUSION_ORIGINAL.md` | aktiv; `AGENTS.md:4` branch-veraltet, sonst gültig; DLM-Addendum explizit „not yet executed" (`:5`) |
| **Aktiver Status (SSOT)** | `docs/STATUS_CURRENT.md`, `docs/PROOFS.md`, `docs/KNOWN_LIMITATIONS.md`, `docs/release/RELEASE_NOTES.md`, `docs/release/RELEASE_HISTORY.md` | v14.0.0; teilweise interne Drift (PROOFS v13, HISTORY v13 „current") → REC-001 |
| **Self-Healing-Linie** | `docs/MASTERPLAN_SELF_HEALING_LOOP.md` (V25.1), `docs/v25/MASTERPLAN_SELF_HEALING_LOOP_V25_3.md`, `docs/v15/MASTERPLAN_V15_SELF_HEALING_LOOP.md` (proposed) | V25.3 aktiv, V15.0.0-Plan proposed/nicht umgesetzt; dieser Plan ergänzt beide |
| **DLM-Live-Ledger** | `docs/dlm/{STATUS,GATES,FAILURES,DECISIONS,MODEL_CONTRACT,EVIDENCE_INDEX,ARCHITECTURE_INVENTORY,VULKAN_OPERATOR_PARITY,ADR-DLM-006/007/008,MODEL_CARD,PACKAGING_EVIDENCE}.md` | präzise Fixture-Evidenz, aber teils veraltete Artefakt-/Gate-Aussagen → REC-003 |
| **V25-Ledger** | `docs/v25/{STATUS,GATES,FAILURES,DECISIONS,EVIDENCE_INDEX,HARD_GATE,OPEN_QUESTIONS,HCSDLLM_API,LOCAL_BUILD,RESEARCH_ROUND_1/2/3}.md`, `docs/v25/evidence/machine-probe.json` | Living Checkpoint 04:55Z, beschreibt 10.2.0-rc.3-Stand; muss mit SSOT reconciliert werden |
| **Versionierte Pläne V1–V24** | `docs/MASTERPLAN_V4…V8_STABLE.md`, `docs/PLAN_*.md`, `docs/v9…v24/**`, `docs/historical/**`, `AGENTSv5stable.md`, `AGENTSv9.md` | historisch; `docs/v24/STATUS.md:1-4` = „HISTORICAL / SUPERSEDED"; keine Reaktivierung |
| **UI/Design/Mobile** | `src/api/rest/studio/{index.html,app.js,studio.css}`, `docs/architecture/ADR-V21-001-studio-design-tokens.md`, `docs/v13/{UI_REDESIGN_SPEC,V13_MASTERPLAN}.md`, `docs/v12/ANDROID_LOCAL_AI_PLAN.md`, `android/shwty-mobile/**`, `ui/assets/brand/**` | Grundlage für Lane U/G; keine neue Runtime, kein Framework-Wechsel |
| **Downloader/Installer/CLI** | `scripts/hcs_hf_download.py`, `scripts/hcs_hf_catalog.py`, `docs/research/V21_UI_DOWNLOADER_BENCH_RESEARCH.md`, `docs/release/installer.md`, `installer/**`, `tools/{hcsuda,hcscoder,hcsinfer,hcsbridge-rest,hcsdllm}/**` | vorhanden; keyless HF + optionaler Token, `.part` + SHA-Gate; Lane C/B baut darauf auf |
| **Release/Research** | `docs/release/**`, `docs/research/**`, `docs/design/SOTA_LANDSCAPE_2026.md`, `docs/TEST_MATRIX.md`, `docs/BUILD_LOG.md`, `docs/ROADMAP_WAVES.md` | Referenzmaterial; `docs/release/sbom.json` version-veraltet |

**Ergebnis:** Es gibt **keinen** Plan, der den heutigen Git-Stand (14.0.0, `origin/main == 51ba2d9`, MinGW-rot) korrekt beschreibt. Genau das ist die erste zu reparierende Lücke (Lane REC).

---

## 3. Softwarestand — gemessen, nicht behauptet

### 3.1 Toolchain (heute geprüft)

| Item | Befund | Quelle |
|---|---|---|
| CMake / CTest | 4.4.4 | `cmake --version`, `ctest --version` |
| Python | 3.11.9 (System) und 3.11.9 in `.venv-cuda-pascal` | `python --version`, venv |
| MSVC `cl` | im aktuellen Shell-Pfad **nicht** verfügbar; historische Builds mit MSVC 17.14.46 existieren | `Get-Command cl` negativ; `build/windows-release/CMakeCache.txt` |
| MinGW | `C:\msys64\mingw64\bin\gcc.exe` und `mingw32-make.exe` vorhanden | `Test-Path` = True |
| Rust cargo/rustc | im Pfad nicht verfügbar | `Get-Command` negativ |
| CUDA `nvcc` | nicht installiert; torch 2.7.1+cu126 im venv vorhanden | V25.1/3 Ledger, venv |
| Vulkan SDK | 1.4.363.0 historisch verbaut; 39 Shader kompiliert | `docs/STATUS_CURRENT.md:17`, Shader-Gate |

### 3.2 Build-/Test-Evidenz auf Platte

| Lane | Befund | Bewertung |
|---|---|---|
| `build/windows-release` (MSVC, Vulkan) | 15/15 CTest-Ziele, 283 registrierte C++-Tests, 279 passed, 4 skipped, 0 failed (Log 10.12. 17:40) | **historisch GRÜN**, heute nicht reproduziert (`cl` fehlt im Pfad) |
| `build/windows-cpu-only` (MSVC) | 14/14 Ziele, 275 registriert, 230 passed, 45 skipped, 0 failed (10.12. 17:38) | **historisch GRÜN** |
| `build/mingw-cpu` (GCC 16.2, Vulkan OFF) | 13/14 Ziele; `hcs_unit` rot; 273 registriert, Abbruch bei `rest_v11_inference_contract_is_truthful` | **ROT — aktives Work Item FIX-001** |
| MinGW-UI-Tests | `hcs_ui_keyboard/routes/e2e`: `SKIP: websocket-client is not installed`, von CTest als „Passed" gezählt | **SKIP ≠ PASS** → FIX-004 |
| Python-Gates | `hcs_mem_budget` 12/12, `hcsdllm --selftest` 20/20, `test_hcsdllm` 9/9, `hcs_rsi2 --self-test` green, `hcs_ui_keyless_check` 17 Fälle green, `PYTHON_HCSUDA_TEST_PASS` | GRÜN (heute teilweise neu zu messen) |
| Doc-Gates | `git diff --check` 0; `DOC_CONSISTENCY_PASS version=14.0.0`, `VERSION_MANIFEST_PASS`, `SECRET_SCAN_PASS (651)`, `SHADER_COVERAGE_PASS 39/39`, `BENCH_TABLE_PASS rows=8`, Supply-Chain `failures=[]` | GRÜN laut Doku; vor Final Gate neu messen |
| Echte CUDA-Probe | Tesla P4 cc 6.1, TCC, 7680 MiB, Treiber 582.78, torch 2.7.1+cu126 FP32-Matmul max_abs_diff `4.57763671875e-05`, Peak 43 °C, `passed:true` | GRÜN (historisch, `docs/v11.3/evidence/cuda-probe.json`) |

### 3.3 Heute reproduzierter Defekt (FIX-001)

```text
c:\> $env:PATH = "C:\msys64\mingw64\bin;" + $env:PATH
c:\> & D:\HCSUDA\build\mingw-cpu\hcs_tests.exe
...
RUN  rest_v11_inference_contract_is_truthful
EXIT = -1073741819   (0xC0000005 STATUS_ACCESS_VIOLATION)
```

Ohne MSYS2-Pfad endet derselbe Test mit `-1073741515` (0xC0000135, fehlende DLL) — das ist ein **Umgebungs-**, nicht das eigentliche Produktionsproblem. Der Access-Violation ist echt und sitzt im MinGW-Build (`tests/unit/test_rest.cpp:906-938`, `rest_v11_inference_contract_is_truthful`). MSVC zeigt ihn nicht. Verdachtshypothesen (nicht Behauptungen): (a) `std::string`/`char*` Lebensdauer beiprefix- oder `getenv`-Pfad, (b) uninitialisierter Zeiger im MinGW-spezifischen `__MINGW32__`-Zweig, (c) ABI-Unterschied in der REST-Contract-Hilfsfunktion. Es gilt: **Hypothese vor Edit, Falsifizierung vor Behauptung**.

### 3.4 DLM- und Server-Stand

- DLM-000…023: GREEN für Fixture-Pakete (006, 009–013, 018, 021, 022), PARTIAL für 000/002/003/004/005/007/014/015/016, BLOCKED für 019/020/023 (`docs/dlm/STATUS.md:68-93`).
- Modelle: Teacher-GGUF Q4_K_M (5.627.044.704 B, 427 Tensoren) und Student-Safetensors (488 Tensoren) sind SHA-verifiziert und inventarisiert (`docs/dlm/MODEL_CONTRACT.md:36-44,58-64`) — die gegenteilige Aussage in `docs/dlm/STATUS.md:45-48,70` und `FAILURES.md:19` ist veraltet (REC-003).
- Kein promotetes Modell, kein echtes Real-Data-Training, kein Vision-DLM, keine 9B-Konversion, kein Vulkan-Fullmodellauf.
- `hcsdllm` ist eine ehrliche **Fixture-Fassade**: Loopback, Token auf jedem Endpoint, `synthetic:true`, `supported:false`, `promoted:false`, Memory- und Thermik-Preflight (422/503). Kein echtes Modell-Backend. Keine Cloud-Calls.
- RSI: `hcs_rsi2.py` Basis mit 0.8/0.1/0.1-Splits und Seed 9501 vorhanden; Two-Plane-, Protected-Replay- und Holdout-Retire-Gates **nicht** implementiert.

### 3.5 Release-/Cloud-Stand

- Produkt stable **v14.0.0**, `main` laut `docs/STATUS_CURRENT.md:11` = `a1f1882…` (historisch; heute `origin/main = 51ba2d9`).
- Cloud: Vercel-Deployment `dpl_D8b8Ru1iZetZ9zQs4x6PkKwDE6aN` READY, Alias `hcsuda-webgpu-demo.vercel.app`; eigenständige WebGPU/WASM-Demo, **nicht** die native Runtime. Bei jedemRelease erneut `get_alias` + HTTP-200 prüfen (Lektion aus `docs/v15/MASTERPLAN_V15_SELF_HEALING_LOOP.md:72-87`: 404 trotz READY → `rootDirectory: webgpu-demo` prüfen).
- A1 (Authenticode), A2 (Clean VM), A3 (physische Intel/Phone-QA) bleiben Owner-Gates.

---

## 4. Widerspruch-Register — verpflichtende Rekonziliation (Lane REC)

| ID | Widerspruch | Auflösungsregel (REC) |
|---|---|---|
| W1 | Version 10.2.0-rc.3 (`docs/v25/*`, `Cargo.toml`, SBOM) vs. 14.0.0 (Code, SSOT) | **14.0.0 ist SSOT.** Rust-Cargo und SBOM auf 14.0.0 anheben; V25-Ledger mit `last_reconciled` markieren, nicht umschreiben ohne Evidenz. |
| W2 | `main`-SHA: `8920866`, `a1f1882`, `6f30b5f`, `6753766`, lokal `120d10e`, real `origin/main = 51ba2d9` | **Git ist SSOT.** Ledger auf `51ba2d9` + Datum setzen; alte SHAs als historisch labeln. |
| W3 | DLM-Artefakte „DOWNLOADING / nicht lokal" vs. „SHA verifiziert / Tensor-Inventar vorhanden" | **Hash + Inventar gewinnt.** `docs/dlm/STATUS.md`, `GATES.md`, `FAILURES.md` B-001 als `SUPERSEDED` markieren. Kein neuer Download. |
| W4 | `docs/dlm/GATES.md` doppelte DLM-014/015-Zeilen; „alle numerischen Gates PENDING" vs. DLM-006 GREEN | Doppelzeilen entfernen, DLM-006 als erfüllt zählen, echte offene Gates benennen. |
| W5 | `docs/v25/*` behauptet ~695 Zeilen Masterplan; real 383; V25.2-Datei fehlt | Auf **383 Zeilen + diesen V26-Plan** korrigieren; fehlende Datei nicht erfinden. |
| W6 | `hcsdllm` 14/14 vs. 20/20 vs. 9/9 | **20/20 Server-Selftest + 9/9 Contract-Test** (unterschiedliche Suiten, nicht addieren). |
| W7 | CUDA-Diff `4.196e-05` vs. `4.57763671875e-05` | **Rohdatei `cuda-probe.json` gewinnt.** |
| W8 | `docs/PROOFS.md` v13.0.0, `RELEASE_HISTORY.md` v13.0.0 „current" vs. v14.0.0 stable | Auf v14.0.0 synchronisieren; alte Einträge als Historie markieren. |
| W9 | `AGENTS.md:4`Branch `feat/v24…` vs. Realbranch `build/mingw-portability` | Branch-Zeile mit Datum + `origin/main == 51ba2d9` aktualisieren. |
| W10 | V15-Doppelbelegung: abgeschlossene UI-Pakete vs. proposed V15.0.0-Release-Plan | Beide Existenzberechtigungen澄清: UI-Status historisch, Release-Plan **proposed** und nicht umgesetzt; V26 übernimmt die offenen Hard Gates. |
| W11 | `STABLE_GATE_STATUS.md` v14 stable vs. `:94` „never stable v9" / `KNOWN_LIMITATIONS.md` rc-Sprache | Auf SSOT v14.0.0 bringen; rc-Sprache nur noch für v10.x-Historie. |
| W12 | V25.3-HARD_GATE: Main/Cloud PASS, Release BLOCKED; heute v14.0.0 published | Nicht „korrigieren", sondern **kontextualisieren**: das war der 05:25Z-Zeitpunkt; heute gilt SSOT + neue Messung. Kein SKIP→PASS. |

**Regel:** Rekonziliation ist ein Mutation-Package wie jedes andere: Hypothese → minimaler Diff → `git diff --check` → Doc-Gate → Evidence-Zeile. Es werden **keine** Zahlen geändert, die nicht durch Datei oder Befehl belegbar sind.

---

## 5. Offene Aufgaben (vollständige Liste mit Quelle)

### 5.1 DLM-Queue (`docs/dlm/STATUS.md:68-93`)

`DLM-000` PARTIAL (lokale Final-Manifests), `002` PARTIAL (B-006 WSL-Pfadtests 81/1), `003` PARTIAL ( `architecture_report.json`), `004` PARTIAL (Vulkan-Baseline durch B-007 blockiert), `005` PARTIAL (unabhängiger 0.8B-Forward-Crosscheck), `007` PARTIAL (formeller A/B/C-Vergleich), `008` PENDING (`initialized_untrained`-Wrapper), `014/015/016` PARTIAL (Tool-/Sampler-/C-ABI-Wiring), `017` PARTIAL (Vulkan-Operators; Full-Model blockiert), `019/020/023` BLOCKED (Vision, 9B, RC — Owner-Gates).

### 5.2 V25.3-Lanes (`docs/v25/STATUS.md:29-53`)

`T-002…T-009` (CUDA/nvcc/Rust/Thermik-Matrix), `M-001…M-009` (Preflight-Estimator/Cap/Leak), `S-005…S-010` (echter Block-Diffusion-Adapter, Model-Jobs, Docs), `R-006…R-012` (Small-Fixes, Protected-Replay 3×, Korpus-/Poison-Guard, Holdout-Retire), `U-000…U-008` (Studio-Token-Drift, eine Confirm, sichtbarer Cancel, stdin-Token, E2E, i18n, a11y), `G-000…G-004` (Mobile-Policy), `X-007/X-008` (Release-Drift, README), `REL-000…REL-007` (Commit/Merge/Push/Build/Wheel/Release/Cloud/README).

### 5.3 V15.0.0-Plan (proposed, nicht umgesetzt)

`docs/v15/MASTERPLAN_V15_SELF_HEALING_LOOP.md:141-155`: G-DOCS, G-VISUAL, G-BRAND, G-README, G-SEO, G-LOCAL, G-CLOUD, G-RELEASE, G-HONESTY — alle `proposed`. Screenshot-Capture-Skript, `VISUAL_QA.md`, `SEO.md`, Social-Preview, Release v15.0.0 sind **nicht** vorhanden. Lane REC übernimmt nur die zawischendzeitlich belegbaren Teile; der Rest bleibt `PENDING` oder `SEO_OWNER_ACTION`.

### 5.4 Blocker mit IDs

- **B-007** (hart): Vulkan-9B `-ngl 99` OOM-Protect-Crash, kein Exit-Code. Kein Vulkan-Fullmodellauf ohne begrenzten Memory-Plan + Owner-Freigabe. Kleine `hcsdlm`-Kernel bleiben erlaubt.
- **B-006** (offen): DiffusionLLM-WSL-Pfadtest 81/1 (exit 127), nie als PASS relabelt.
- **A1/A2/A3** (Owner): Authenticode, Clean VM, physische Intel/NVIDIA-Mobil-QA.
- **FIX-001** (neu, aktiv): MinGW `hcs_unit` Access-Violation, heute reproduziert.
- **FIX-004** (neu): MinGW-UI-Tests zählen `SKIP` als „Passed" → Gate-Truthfulness.
- **OWNER-GATES Q-17…Q-20**: Modelldownloads, 9B-Training, Signatur, Fremd-Hardware — ohne Freigabe keine Aktion.

---

## 6. Neue Web-Recherche (Round 7–9, 2026-12-10) — Befunde und Entscheidungen

> Alle externen Zahlen sind `upstream-reported` oder `from primary source`, **nie** HCSUDA-Messungen. Keine Modell-Downloads, keine Installationen, keine Replacement-Aktionen ohne Owner-Freigabe.

### 6.1 Round 7 — dQwen3.5: veröffentlichte Hybrid-DLM-Referenz

| Quelle | Befund | Entscheidung für V26 |
|---|---|---|
| arXiv `2609.20751` (17.09.2026), `dQwen3.5: Hybrid-Attention Diffusion Language Models` | AR→DLM-Adaptation von Qwen3.5 in 0.8B/2B/4B/9B. Nur die Attention-Layer werden bidirektional (6/24 bzw. 8/32), die Gated-DeltaNet-Layer bleiben kausal (3:1-Verhältnis). 50B Adaptations-Tokens; Hybrid erreicht given Loss in ~halben Token-Zahlen vs. Full-Attention-Control; local AR-ness ~0.64, global ~0.88–0.97. Checkpoints `UT-IFML/dQwen3.5-{0.8B,2B,4B,9B}-Base`, Apache-2.0. | **D-REF-001:** Offizielle Referenz für Design A (3:1 GDN:Attention, nur Attention bidirektional) — die eigene ADR-DLM-008 wird extern bestätigt. **Kein** Download ohne Consent. Kein Claim, dass HCSUDA diese Checkpoints nutzt. |
| HF `UT-IFML/dQwen3.5-0.8B-Base` (rev `6dbda9fa…`, 1.5 GB BF16, 752M/0.75B, 262k Kontext) | Quickstart verlangt `transformers>=5.13`, `torch 2.7.1+cu128`, `flash-linear-attention 0.5.1`, `trust_remote_code=True`, **CUDA-GPU**; GDN nutzt Triton-Kernel. 50B-Checkpoint = `revision="step25000-swa"`. `conf_threshold=0.9`, `block_length=32` optional. | **D-REF-002:** Auf dem P4 (sm_61, kein Triton/bf16, cu126-Pin) **nicht** direkt lauffähig. Kein Versuch, kein Wheel-Wechsel. Eigene CPU-Oracle-Fixtures bleiben die einzige hier belastbare Numerikreferenz. |
| `github.com/AntonXue/dQwen` (Apache-2.0), HF `UT-IFML/fewshot-dlms` | Evaluations-Suite + Modellcode; gleiche Umgebung für alle Zahlen. | **D-REF-003:** Als *Referenzprotokoll* dokumentieren (§16), nicht als Dependency importieren. Kein Hub-Upload, kein Code-Copy ohne License-Review. |
| HF `summerAIO/Diffusion-Qwen3.5-9B` (experimentell) | Masken-DLM-Konversion mit `<|fim_pad|>` als MASK, BART-Fusion, Reverse-Gates für GDN; explizit „not benchmarked, not for production". | **D-REF-004:** Nur als Gegenbeispiel/Inspiration notieren. **Keine** Übernahme von BART-Fusion oder fremden MASK-Tokens; HCSUDA behält Mask-ID 248200 aus ADR-DLM-008. |

### 6.2 Round 8 — llama.cpp: Qwen3.5 AR ja, dQwen3.5-Diffusion offen

| Quelle | Befund | Entscheidung für V26 |
|---|---|---|
| llama.cpp PR `#19468` (merged 10.02.2026) + `#19504` (GATED_DELTA_NET) + DeepWiki Supported Architectures (03.12.2026) | Qwen3.5/Qwen3.5-MoE werden über `src/models/qwen35.cpp` mit hybrid linear attention unterstützt; `general.architecture = qwen35`; IMROPE, getrennte qkv/z/b/a. | **D-REF-005:** Bestätigt den Contract (`qwen3_5_text`, b13099-Pin). Kein Runtime-Wechsel; HCSUDA bleibt Orchestrator. |
| llama.cpp `examples/diffusion/README.md` + `diffusion.h` | Diffusion-CLI unterstützt Dream, LLaDA, RND1; Prüfung via `llama_model_is_diffusion`; Algorithmen 0–4; Timestep-/Block-Scheduling; `llama_set_causal_attn(ctx,false)`; Sampling teils CPU-bound (PR #14644). | **D-REF-006:** Offene Frage **Q-NEW-01**: Ist ein dQwen3.5-GGUF jemals als `llama_model_is_diffusion` erkannt worden? **Kein** Beleg gefunden → `OPEN`, kein Configure-Versuch ohne lokales Artefakt und Owner-Freigabe. |
| PR `#20455` (SYCL GATED_DELTA_NET) Kommentar | `layer 0 is assigned to Vulkan0 but the fused Gated Delta Net tensor is assigned to device CPU (usually due to missing support)` — Vulkan brauchte separaten PR (upstream-reported). | **D-REF-007:** Begründet die V25-Regel „Vulkan-Ops nur tiny + CPU-Oracle-Parität". Kein Vulkan-Fullmodellauf (B-007 bleibt). |
| Release b13029 (06.12.2026) | Vulkan-Builds weiterhin aktuell; BDA für MoltenVK deaktiviert. | **D-REF-008:** Pin b13099 bleibt; kein automatischer Update ohne Re-Parität. |

### 6.3 Round 9 — Pascal-/PyTorch-Grenze (bestätigt)

| Quelle | Befund | Entscheidung für V26 |
|---|---|---|
| PyTorch Issue `#157517` (closed 16.01.2026) + NVIDIA CUDA 12.9 Release Notes | Maxwell/Pascal/Volta in CUDA 12.8/12.9 deprecated, ab CUDA 13 entfernt; offizielle PyTorch-cu126-Weels behalten sm_50/60/70. | **D-REF-009:** Pin `torch 2.7.1+cu126` bleibt; `2.14.1` ist das letzte prebuilt Pascal-Wheel (Big-Iron-Wheel-Analyse 28.11.2026), aber kein Wechsel ohne Owner-Freigabe. |
| Community-P4-Builds (`homarone00/torch-pascal-builds`, `X1000QAQ/pascal-torch-cuda-build`) | Self-built torch 2.9.1 für sm_61, teils ohne/teils mit cuDNN 8.9; P4 getestet (upstream-reported). | **D-REF-010:** Nicht übernehmen. Drittanbieter-Wheel ist kein Supply-Chain-Baustein für HCSUDA. |
| Kestrel/Knowledge + P4-Specs + Thermik | sm_61: kein bf16, FP16 1/64 FP32, keine Tensor-Cores, kein FlashAttention/Triton; P4 8 GiB, 192 GB/s, TCC, **fanless**, ~91 °C ohne Kühlung (upstream-reported). | **D-REF-011:** FP32-only-Regel und `THERMAL_GUARD ≥ 80 °C` bleiben hart. `torch.compile=off`, `xformers=off`. |

### 6.4 Neue offene Fragen aus der Recherche

| ID | Frage | Status |
|---|---|---|
| Q-NEW-01 | Gibt es ein dQwen3.5-GGUF, das llama.cpp als Diffusion-Modell erkennt? | **OPEN** — kein Beleg gefunden; keine lokale Artefaktprüfung ohne Consent. |
| Q-NEW-02 | Ist `UT-IFML/dQwen3.5-0.8B-Base` lizenz- und revisionsseitig als Referenz usebar? | Apache-2.0 + feste Rev dokumentiert; **Download OPEN (Owner-Gate Q-17)**. |
| Q-NEW-03 | Können dQwen3.5-GDN-Triton-Kernel auf sm_61 laufen? | **Nein laut upstream** (Triton pre-Volta gebrochen) → CPU-Oracle-Pfad bleibt. |
| Q-NEW-04 | Soll HCSUDA das Offline-Diffusion-CLI-Protokoll (`block_length`, `eps`, algorithms 0–4) in `hcsdllm` spiegeln? | Parameter-Shape ja (ADR-V25-016), **kein** llama.cpp-Import; `mask_policy` bleibt konfigurierbar. |

---

## 7. Zielbild — Ebenen, ein Controller

```text
Owner / Harte Gates
   │
   ├─ [REC] Reconciliation: SSOT, Ledger, Version, Branch, Artefaktstatus
   ├─ [T]   Toolchain: CMake/CTest/MSVC/MinGW/Rust/CUDA — ehrlich pinned
   ├─ [M]   Memory Ledger + Thermik: fail-closed vor Allokation
   ├─ [C]   CUDA/Clone: sm_61-Allowlist, CPU-Oracle-Parität, echte Status-Propagation
   ├─ [D]   AR-Teacher + DLM: Fixtures → Referenz → (owner-gated) Promotion
   ├─ [S]   hcsdllm-Fassade: loopback, token, synthetic truth, canvas_frame
   ├─ [V]   Denoise-Visualisierung: Snapshot pro Schritt, scrub/replay, a11y
   ├─ [R]   RSI: Two-Plane, Holdout, Protected 3×, Owner-Gate
   ├─ [U/G] Studio + SHWTY Mobile: echte Controls, truthful status
   └─ [X/Q] Docs/Gates/Evidence umspannen alles; [REL] Harte Gates am Ende
```

**Regeln:** Ein aktives Work Item. Keine parallelen Mutationen. `gates/`-Äquivalent (Evaluator, Holdout, Safety, Budget, Audit) ist für den Proposer **read-only**. Jede Ebene hat fail-closed Fehlercodes und einen Evidence-Pfad. HCSUDA bleibt Orchestrator/Vault/Memory/API/UI-Owner — **kein** zweites Transformer-Runtime.

---

## 8. Loop-Disziplin (operativer Kern, 14 Schritte)

1. **Observe:** `git status --short --branch`, `git rev-parse HEAD origin/main`, relevante Ledger, Logs, Gates.
2. **Classify:** stabile Failure-ID (§10) + Risk Class (read-only / seam / shared / core).
3. **Plane wählen:** eine Ebene, ein Package; bei Blockade sichere Read-Only-Arbeit anderer Ebenen erlaubt.
4. **Hypothese:** ein Satz, was warum falsch ist — vor dem Edit.
5. **Minimaler reversibler Diff:** kleinster sinnvoller Change, vorhandene Konventionen; nie Evaluator/Holdout/Gates editieren.
6. **Fokussiert verifizieren:** exakt der Test, der rot war; leere Selektion = Fehler.
7. **Voll verifizieren:** betroffene Presets + `git diff --check` + Doc-Gates.
8. **Record:** Befehl, Exit-Code, Zahlen, UTC, Dateipfad in `docs/v26/EVIDENCE_INDEX.md`.
9. **Reflect:** Ursache vs. Symptom; wurde eine gate-relevante Datei berührt?
10. **Repair-Bound:** maximal drei materially verschiedene, evidenzgestützte Versuche; dann Blocker mit fehlendem Input.
11. **Safe Switch:** bei Blocker zu unabhängiger sicherer Arbeit wechseln, nicht retryen.
12. **Two-Plane-Check:** Proposer ≠ Evaluator; Protected Cases 3× laufen lassen.
13. **Non-Regression first:** `gain ≥ δ_min` **und** keine Protected-Regression (`≥2/3`, `delta > -0.05`).
14. **Repeat** bis DoD oder präziser Blocker; nie `SKIP → PASS`, nie Self-Promotion.

**Harte Rails:** Kein Treiber-/BIOS-/Pagefile-/Global-Env-Change. Kein erzwungenes OOM. Kein Vulkan-Full-/9B-Lauf (B-007). Kein Modelldownload ohne sichtbare Consent (repo/file/size/license/revision/digest). Kein Token in CMD-Line (stdin/response-file). Keine Gewichte/`.part`/Token in Git oder Installer. Kein Cloud-Upload/-Training. Kein `git commit`/Merge/Push ohne explizite Owner-Anweisung in **diesem** Auftrag. Kein Self-Declared-Stable.

---

## 9. Work Lanes und Packages

### Lane REC — Reconciliation (erste Wave)

| ID | Package | Gate |
|---|---|---|
| REC-001 | `docs/STATUS_CURRENT.md`, `PROOFS.md`, `RELEASE_HISTORY.md`, `STABLE_GATE_STATUS.md` auf v14.0.0 + `origin/main = 51ba2d9` synchronisieren | Doc-Consistency + `git diff --check` |
| REC-002 | `AGENTS.md:4` Branch-Zeile korrigieren; V26 als authority pointer ergänzen | Datei + Evidence |
| REC-003 | `docs/dlm/{STATUS,GATES,FAILURES}` Artefaktstatus (W3/W4) korrigieren, B-001 `SUPERSEDED` | DLM-Ledger konsistent, kein neuer Download |
| REC-004 | `Cargo.toml` + `docs/release/sbom.json` Version 14.0.0 (mit Datum) | Supply-Chain-Gate |
| REC-005 | `docs/v25/STATUS.md` + `HARD_GATE.md` als `historical @ 2026-12-10T05:25Z` markieren, V26 verlinken | Kein SKIP→PASS |
| REC-006 | Neue `docs/v26/{STATUS,EVIDENCE_INDEX,FAILURES,DECISIONS,GATES}.md` Ledger anlegen | Checkpoint-Format §12 |

### Lane FIX — Build/Test/Fix (zweite Wave, aktives Work Item FIX-001)

| ID | Package | Gate |
|---|---|---|
| FIX-001 | MinGW `hcs_unit` Access-Violation in `rest_v11_inference_contract_is_truthful` reproduzieren, eingrenzen, minimal fixen | `hcs_tests.exe` EXIT=0 unter MSYS2-Pfad |
| FIX-002 | Regressionstest für denFix ergänzen (genau der Fall, nicht复盘) | rot vor, grün nach, `git diff --check` |
| FIX-003 | MSVC-Äquivalent unverändert halten (kein Platform-spezifischer Hack) | vorhandene Logs + falls möglich Rebuild |
| FIX-004 | MinGW-UI-`SKIP` als SKIP melden, nicht als PASS | CTest-Ausgabe truthful |
| FIX-005 | Alle Repo-Gates auf finalem Tree neu messen | Evidence-Index mit Exit-Codes |

### Lane T/M/C/D/S/V/R/U/G/X/Q/REL — aus V25.3 übernommen, mit V26-Reihenfolge

- **T:** Toolchain-Pins (CMake 4.4.4, MinGW GCC 16.2, torch 2.7.1+cu126, llama.cpp b13099, `sm_61`-Allowlist ohne nvcc ehrlich `BLOCKED`).
- **M:** `hcs_mem_budget.py` 12/12 + Thermik ≥80 °C + Preflight in `hcsdllm`; kein Cap-Retry.
- **C:** CPU-Oracle-Parität, echte `cudaLaunchKernel`-Statuspropagierung statt Always-Success (offen), PTX `sm_61`-Allowlist (offen), kein CUBIN/SASS.
- **D:** DLM-008 `initialized_untrained` Wrapper, DLM-003 `architecture_report.json`, DLM-005 Crosscheck; DLM-019/020/023 bleiben Owner-BLOCKED; dQwen3.5 als Referenz (§6.1) dokumentieren.
- **S:** `hcsdllm` Fixture-Fassade bleibt ehrlich; Parameter-Shape `block_size/steps/mask_id/seed/mask_policy/force_single_batch`; Token auf jedem Endpoint; kein Shell-Endpoint.
- **V:** Canvas-Snapshot pro Denoising-Schritt, `synthetic:true` sichtbar, `prefers-reduced-motion`, `aria-live`, Fokusring; kein neues Framework.
- **R:** Two-Plane, 0.8/0.1/0.1, Protected 3×, `promoted:false` ohne Owner; `POISONED_LESSON` beachten.
- **U/G:** Studio + SHWTY: eine Confirm, sichtbarer Cancel, Token via stdin, `.part`+SHA, a11y-22, E2E; debug-APK bleibt debug-signed (A1 offen).
- **X/Q:** Single-Source Version/Counter, SBOM, Secret/Shader/OpenAPI/Bench/Link-Gates; Evidence mit Befehl+Exit+UTC.
- **REL:** Erst nach REC+FIX+VERIFY. REL-001 Build (MSVC oder MinGW mit echtem Exit 0), REL-002 Wheel, REL-003 Release (nur mit Owner-Auth), REL-004 main-Merge, REL-005 Cloud mit HTTP-200, REL-006 README/SSOT, REL-007 Final Review. **Reihenfolge gilt; ein Release ohne Build-Artefakt ist ungültig.**

---

## 10. Failure-Taxonomie (stabile IDs)

Geerbt: `ARCH_UNSUPPORTED`, `MASK_LEAK`, `TOKENIZER_MISMATCH`, `OBJECTIVE_INVALID`, `TRAINING_DIVERGED`, `CHECKPOINT_CORRUPT`, `TEACHER_LOGITS_UNAVAILABLE`, `RAM_BUDGET`, `HDD_IO_BOUND`, `VULKAN_KERNEL_MISMATCH`, `QUALITY_REGRESSION`, `VISION_UNSUPPORTED`; V25: `TOOLCHAIN_MISSING`, `CUDA_ARCH_UNSUPPORTED`, `CUDA_OOM_PREFLIGHT`, `CUDA_LAUNCH_UNVERIFIED`, `PTX_TARGET_REJECTED`, `PARITY_BREAK`, `SERVER_CONTRACT_MISMATCH`, `RSI_GATE_REFUSED`, `UI_DEAD_CONTROL`, `DOC_DRIFT`, `OWNER_ACCESS_REQUIRED`, `THERMAL_GUARD`, `PROTECTED_REGRESSION`, `HOLDOUT_EXHAUSTED`, `POISONED_LESSON`, `AUTH_SURFACE_GAP`, `ORPHAN_GPU_PROCESS`.

**Neu in V26:** `LEDGER_CONFLICT` (zwei Ledger widersprechen sich ohne Auflösungsregel), `STALE_REF` (`main`/Version-SHA veraltet), `BUILD_PORTABILITY` (MSVC grün, MinGW rot), `SKIP_AS_PASS` (CTest zählt SKIP als Passed), `UNVERIFIED_EXTERNAL_CLAIM` (Web-Zahl ohne lokale Messung als HCSUDA-Ergebnis ausgegeben), `DLL_PATH_MISSING` (0xC0000135 durch fehlenden MSYS2-Pfad — von echtem Access-Violation trennen).

**Repair-Policy:** Drei materially verschiedene Versuche, dann Blocker in `docs/v26/FAILURES.md` mit Befehl, Exit-Code, fehlendem Input. `SKIP` nie `PASS`.

---

## 11. Harte Gates (Reihenfolge ist verbindlich)

| Gate | Anforderung | Beweis | Bei Fail |
|---|---|---|---|
| **G-REC** | W1–W12 aufgelöst, SSOT konsistent, keine erfundenen Zahlen | `git diff --check` 0, Doc-Gate grün, `docs/v26/STATUS.md` | `LEDGER_CONFLICT` + Blocker |
| **G-FIX** | FIX-001 grün, FIX-002 Regressionstest grün, FIX-004 SKIP ehrlich | `hcs_tests.exe` EXIT=0 mit MSYS2-Pfad; CTest-Log | `BUILD_PORTABILITY`, max. 3 Repairs |
| **G-VERIFY** | Alle Repo-Gates auf finalem Tree neu gemessen | Evidence-Index mit Befehl+Exit+UTC | präziser Blocker |
| **G-BUILD** | MSVC `windows-cpu-only` 14/14 **und** `windows-release` 15/15, oder MinGW 14/14 mit dokumentiertem Caveat | Build-Log, `ctest --output-on-failure` | `TOOLCHAIN_MISSING` → `SKIP`, nie PASS |
| **G-RELEASE** | `v15.0.0` oder höher, `prerelease:false`, Assets + SHA256SUMS **nach** G-BUILD | Release-API + Asset-Liste | `OWNER_ACCESS_REQUIRED` |
| **G-MAIN** | `origin/main == main == Release-Commit` | `git rev-parse` | Blocker mit SHA |
| **G-CLOUD** | Vercel `READY`, `get_alias.deploymentId == Release-Commit`, `fetch` HTTP 200 | Deploy-ID + HTTP-Status | Dashboard-Link + `requires_user_action` |
| **G-README** | README, `STATUS_CURRENT.md`, Release-Notes, SBOM gleichzeitig aktuell | Diff + Doc-Gate | `DOC_DRIFT` |
| **G-HONESTY** | A1/A2/A3/B-006/B-007/Q-NEW-01 überall sichtbar; kein Trainings-/Modell-/Abliteration-Fake | Stichprobe Docs + README | `HONESTY_VIOLATION` → Fix vor Tag |

**Wichtig:** G-RELEASE…G-CLOUD sind in diesem Auftrag **nicht** autorisiert (kein expliziter Commit-/Release-Befehl im heutigen Prompt). Sie sind als harte Gates definiert und bleiben `PENDING`/`OWNER_ACCESS_REQUIRED`, bis der Owner sie freigibt. Ein früherer V25.3-Hard-Gate-Text mit „neuer Release BLOCKED" wird nicht als heutiger Beweis ausgegeben.

---

## 12. Checkpoint- und Evidence-Format

```text
UTC timestamp / local timestamp + timezone
branch / HEAD SHA / origin/main SHA / diff-target used
active package ID + plane (REC/FIX/T/M/C/D/S/V/R/U/G/X/Q/REL)
files changed (exact paths)
commands executed (verbatim, including env/PATH fixes)
exit codes (decimal + hex where relevant)
tests: selected / passed / skipped / failed
hardware + OS + driver + toolchain versions
model IDs + revisions + sizes + digests (or "none downloaded")
backend + gpu_layers + ctx + budget + thermal
disk / mmap / cache state
raw evidence paths
known regressions + blockers
next single action
```

Ablage: `docs/v26/STATUS.md` (Living Checkpoint), `EVIDENCE_INDEX.md`, `FAILURES.md`, `DECISIONS.md`, `GATES.md`. Jede Zahl hat eine Quelle; jede externe Zahl ist als `upstream-reported` gekennzeichnet.

---

## 13. Definition of Done

- [ ] W1–W12 aufgelöst oder als präziser Blocker mit Quelle dokumentiert.
- [ ] FIX-001 reproduziert, eingegrenzt, gefixt; Regressionstest grün; `git diff --check` 0.
- [ ] `SKIP` wird überall als SKIP gezählt; keine Zählung `14/14` ohne Hinweis auf 3 SKIPs.
- [ ] Alle Repo-Gates auf dem finalen Tree neu gemessen und mit Exit-Code im Evidence-Index.
- [ ] B-007, B-006, A1/A2/A3, Q-NEW-01 in README/Status sichtbar; kein Fake-Claim.
- [ ] DLM bleibt Fixture-Forschung; kein promotetes Modell, kein Vision-DLM, keine 9B-Konversion behauptet.
- [ ] G-BUILD erfüllt oder ehrlich `SKIP`/`BLOCKED`; G-RELEASE/G-MAIN/G-CLOUD/G-README nur nach Owner-Freigabe.
- [ ] Kein Commit/Merge/Push/Release in diesem Auftrag ohne explizite neue Owner-Anweisung.

---

## 14. Non-Claims (ausdrücklich)

Kein neues Release, kein main-Merge, kein Cloud-Deploy, kein CUDA-Build, kein `sm_61`-Kernel, kein llama.cpp-Neubau, kein Modell-Download, kein Training, keine DLM-Promotion, kein Vision-DLM, keine 9B-Konversion, kein Vulkan-Fullmodellauf, keine Signatur, keine Clean-VM-QA, keine Fremd-Hardware-QA, keine 100-tok/s-Behauptung, kein bf16/FP8-Hardware-Claim auf Pascal, kein Ersetzen von torch-Wheels durch Community-Builds, kein Import von dQwen3.5-Code ohne License-Review. Alle Web-Zahlen in §6 sind Quellen zugeordnet und keine HCSUDA-Messungen.

---

## 15. Forschungsreferenzen

- arXiv `2609.20751` — dQwen3.5: Hybrid-Attention Diffusion Language Models (UT Austin / IFML), Apache-2.0.
- HF `UT-IFML/dQwen3.5-0.8B-Base` (rev `6dbda9fa…`, `step25000-swa`), `UT-IFML/dQwen3.5-{2B,4B,9B}-Base`, `github.com/AntonXue/dQwen`, `UT-IFML/fewshot-dlms`.
- HF `summerAIO/Diffusion-Qwen3.5-9B` (experimentell, nicht produzierbar übernommen).
- llama.cpp PR `#19468`, `#19504`, `#14644`, `#14771`, `#20455`, Release `b13029`, `examples/diffusion/README.md`, `diffusion.h`, DeepWiki Supported Architectures (03.12.2026).
- PyTorch Issue `#157517`, NVIDIA CUDA 12.9 Deprecated-Architectures, Big-Iron-Wheel-Analyse (28.11.2026), Kestrel hardware-reality, deskgpu P4, Pascal-Thermik (upstream-reported).
- Repo: `AGENTS.md`, `MODEL_TO_DIFFUSION.md`, `docs/STATUS_CURRENT.md`, `docs/dlm/*`, `docs/v25/*`, `docs/v15/MASTERPLAN_V15_SELF_HEALING_LOOP.md`, `CMakePresets.json`, `CMakeLists.txt`, `tests/unit/test_rest.cpp`, `build/mingw-cpu/Testing/Temporary/LastTest.log`.

---

## 16. Erste Aktion nach diesem Plan

`FIX-001` — den heute reproduzierten MinGW-Access-Violation in `rest_v11_inference_contract_is_truthful` eingrenzen (Test + REST-Contract-Hilfsfunktion lesen), Hypothese formulieren, minimalen Diff setzen, fokussiert `hcs_tests.exe` mit `C:\msys64\mingw64\bin` im PATH erneut laufen, dann `git diff --check` und die Repo-Gates. Danach REC-001…006, dann G-VERIFY. Kein Commit, kein Release, kein Vulkan-Lauf.

---

*Made with love by HCSMedia & timfromhcs.*
