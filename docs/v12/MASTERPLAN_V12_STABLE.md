# Masterplan — HCSUDA v12 STABLE (online release · lokaler Proof · Benchmarks · alle fixbaren Limitations)

> **Status:** proposed → active with `goal v12`. Created 2026-12-10.
> **Owner:** HCSMedia & `timfromhcs`. Working copy `D:\HCSUDA` (C: backup).
> **Predecessor:** v11 line (`docs/v11/MASTERPLAN_V11_STABLE.md`, `v11.0.2` stable; `v11.0.3` version bump war begonnen, aber nicht als Release publiziert — ehrlich prüfen).
> **Authority:** Owner-Auftrag 2026-12-10 → `AGENTS.md` → `MODEL_TO_DIFFUSION.md` → dieser Plan → `docs/KNOWN_LIMITATIONS.md` (vollständig gelesen) → V25/V11 Evidence → `docs/dlm/*`.
> **Hard rule:** `SKIP` ist nie `PASS`. Kein Stable-Tag ohne echte, auf Platte liegende Evidenz. `promoted` nie durch Self-Assessment.

---

## 0. Mission

Version `12.0.0` als **stable online/cloud release** mit lokalem, reproduzierbarem Proof und echten Benchmarks. Alle Limitations aus `docs/KNOWN_LIMITATIONS.md`, die mit den vorhandenen Ressourcen technisch lösbar sind, werden mit Evidence geschlossen; die verbleibenden werden als präzise Owner-Gates dokumentiert. Der Plan wird in Self-Healing-Loops nach dem in §3 definierten Protokoll abgearbeitet.

---

## 1. Vollständige Limitation-Analyse (aus `docs/KNOWN_LIMITATIONS.md`, 249 Zeilen)

### 1.1 Fixbar in v12 (technisch, lokal nachweisbar)

| ID | Limitation | v12-Maßnahme | Gate |
|---|---|---|---|
| L-01 | Async Dispatch braucht Flow | API-Doku + Beispiel + Test, dass `NULL` synchron wartet (ist bereits Verhalten) | Docs + Test |
| L-02 | HEvent nur Flow-Marker, Fence-Fallback ungetestet | `HCS_VK_FORCE_FENCE=1`-Switch + Test auf P400/P4 (Vulkan-SDK vorhanden) | CTest + JSON |
| L-03 | HCSGraph lineare Kette | Parallel-DAG-Scheduling planen oder als bewusstes Non-Goal mit ADR + Test der aktuellen Grenze | ADR + Test |
| L-04 | Staging-Pfad nur auf 680M via Switch getestet | `HCS_VK_FORCE_DEVICE_LOCAL=1` auf P4/P400 laufen lassen (Tesla P4 ist diskret!) | CTest/Beweis |
| L-05 | 4 Storage-Bindings Grenze | Erhöhung + Re-Validierung oder bewusste Grenze mit Negative-Test | CTest |
| L-06 | Kein Runtime-Shader-Compile | bewusstes Non-Goal (Sicherheit) + Doku | ADR |
| L-07 | HCSIR nur Elementwise, kein bf16/FP8 auf P4 | FP32-Contract + echte Torch-Parität (bereits `docs/v11.3/evidence/cuda-probe.json`) | Evidence |
| L-08 | Pipeline-Cache, kein HCSIR-Runtime-Cache | v11.2-Fix dokumentieren + Regressionstest (`hcs_unit` 15/15) | CTest |
| L-09 | Global Scan 4-stufig, Reduce 2-stufig | als bewusstes API-Design dokumentieren + Kernel-Tests | Doku + CTest |
| L-10 | Single Device pro Context | Multi-GPU-Auswahl (`hcsdoctor --json`, P4 + P400) als Diagnose, nicht als Runtime-Promise | Evidence |
| L-11 | Keine Timestamp-Queries in `hcsbench` | Vulkan-Timestamp-Query auf P4/P400 aktivieren, echte Kernel-Zeit messen | `hcsbench --json` |
| L-12 | 75%/6-GiB Cap konservativ | Memory-Ledger (M-Lane) mit P4-8-GiB-Parametern kalibrieren | Selftest |
| L-13 | `VK_EXT_memory_budget` 0 auf AMD | P4/P400-Werte messen, 0 → `BUDGET_UNKNOWN` fail-closed | Evidence |
| L-14 | Kein Allocator-Pooling | bewusstes Non-Goal + Doku (staging ring ist pooling-artig) | ADR |
| L-15 | `hcsport` nur 13 CUDA-Shapes | Matrix der unterstützten Shapes + Negative-Fixtures; weiterhin fail-closed | CTest |
| L-16 | CUBIN/SASS auf AMD nie | Bestätigen: kein CUBIN-Loader, `hcsport --inspect` read-only | Test |
| L-17 | Nur 680M getestet | P4 (NVIDIA, TCC) und P400 (NVIDIA, WDDM) jetzt real testen; Intel weiter offen | `hcsdoctor --json`, CTest |
| L-18 | Keine ICD-/Software-Adapter-Filterpolicy | `hcsdoctor` mit `physical/type` ausgeben, Software-Adapter markieren | Evidence |
| L-19 | Linux nur CPU, macOS nicht | Linux-CPU-Gate weiterlaufen lassen (MSYS2/MinGW oder WSL), macOS bewusst out | CI |
| L-20 | Kein Qt/WebView2-Shell | bewusstes ADR-0003, UI bleibt embedded | Doku |
| L-21 | Kein stabiler Inference-Adapter | `hcsinfer` ehrlich experimentell lassen; OpenAI-kompatible Fassade `hcsdllm` bleibt `synthetic` bis echtes Modell freigegeben | Doku |
| L-22 | Installer unsigned | **SignPath Foundation** (免费 OV-Zertifikat für OSS, GitHub Actions, Approval pro Release) — v12 Ziel, nicht self-signed | Signatur + `Get-AuthenticodeSignature` |
| L-23 | Kein Telemetrie-Default | bewusstes Non-Goal | Doku |
| L-24 | `agent-bench` 3 Prompts nicht SWE-bench | JSON `kind` Already honest; Doku + README | Doku |
| L-25 | GGUF ohne Memory-Estimate im stabilen API | Memory-Ledger-Estimate in `hcsdoctor`/REST als `estimate_only` exponieren | Test |
| L-26 | Kein Resume-Downloader / SSD-Tier | `.part` + SHA + Cancel in Studio/Mobile (teilweise vorhanden) + Doku | E2E |
| L-27 | MCP stdio 2025-11-25, kein Streamable HTTP | als Non-Goal für V1+ dokumentieren; Tool-Anzahl konsistent halten | Doku/test |
| L-28 | UI ohne Translate/Bench/Diagnostics-Seiten | bewusstes Scope, nicht bewerben; Canvas jetzt same-origin verdrahtet (v11.5, Build lief) | CTest |
| L-29 | LAN ohne TLS, 6-stelliger Pair-Code | Default loopback; LAN opt-in; TLS als v12-Owner-Gate oder Doku-Warnung | Security-Doku |
| L-30 | APK debug-signed, kein physisches Gerät | Headless-Build + debug-sign behalten; physisches Gerät bleibt A3 | Evidence |

### 1.2 Nicht in v12 lösbar (Owner-/Umwelt-Gates, ehrlich)

| ID | Grund |
|---|---|
| A1 | Code-Signing-Zertifikat: SignPath-Beantragung braucht Owner-Approval und 1–2 Wochen; bis dahin unsigned + SHA256. |
| A2 | Clean-VM-Install: Hyper-V/VM-Ware oder Owner-Freigabe nötig; keine automatische VM-Erstellung ohne Owner. |
| A3 | Physische Intel-/NVIDIA-GPU-QA: NVIDIA P4/P400 sind jetzt real da (Tesla P4 via torch), Intel Arc/Iris nicht. |
| M-9B | Kein 9B-Modell-Download/Training ohne explizite, sichtbare Freigabe (AGENTS.md Regel 11 + §2). |
| DLM-019/020/023 | Promotions-/Trainings-Gates bleiben blocked. |
| B-007 | Vulkan-Full-Model/9B bleibt halt; Round-1-Fund `--load-mode mmap` ist Workaround, kein Freibrief. |
| B-006 | WSL-Pfad-Infrastruktur (81/1) bleibt. |

---

## 2. Websearch-Runde 1 — Limitation-Fixes

| Quelle | Finding | v12-Entscheidung |
|---|---|---|
| `opencodex.me/reference/code-signing/`, `github.com/evi-assistant/evi-ai/blob/main/docs/code-signing.md`, `daintree#5831` | SignPath Foundation stellt OSS-Projekten **kostenlose OV-Authenticode-Zertifikate** aus; Signing läuft in GitHub Actions, Approval per Hand pro Release; test certificate never ships; ohne Zertifikat blockt Smart App Control (SAC) vollständig | A1 wird **konkreter v12-Task**: SignPath-Beantragung vorbereiten (Policy, Workflow, `test-signing`), Production-Signatur erst nach Owner-Approval; bis dahin SHA256 + ehrliche Warnung. Kein Self-Signed-Zertifikat (kein öffentlicher Trust). |
| `localai.io/docs/start/install/windows/` | Native Windows-Backends mit `ggml-vulkan.dll`, Autodetect, Fallback CPU, SHA256-Verifikation; CUDA-Build mit zu enger Architektur bricht mit `0xc0000409` | Für HCSUDA: Vulkan-Fallback und `hcsdoctor --json`-Architekturausgabe als Gate; keine CUDA-13-P4-Behauptung. |
| `ggml-org/llama.cpp#27360`, `ollama#17748` | `--load-mode auto` deaktiviert mmap auf iGPUs → Gewichte in `Vulkan_Host`/GTT → `ErrorDeviceLost`; `--load-mode mmap` behebt es; GTT-Grenze auf AMD nötig | B-007 bleibt halt, aber v12 dokumentiert den **exakten Mechanismus** und verlangt `load_mode:mmap` oder explizitescia GPU-Budget vor jedem Vulkan-Modell-Load. Kein "Vulkan funktioniert auf 680M für 9B"-Claim. |
| `alekk89/.../docs/SIGNING.md` | `Get-AuthenticodeSignature` + `test-release-gate.ps1 -RequireSigned` als prüfbarer Gate | v12-Signing-Gate: `Get-AuthenticodeSignature ... \| Select-Object Status` + `SHA256SUMS`. |

## 3. Websearch-Runde 2 — Long-Horizon Self-Healing-Loops / Agent-MD-Pläne

| Quelle | Finding | v12-Loop-Entscheidung |
|---|---|---|
| `github.com/OthmanAdi/planning-with-files` | Context = RAM, Filesystem = Disk; **3-Dateien-Muster** `task_plan.md`, `findings.md`, `progress.md`; alles Wichtige auf Platte | v12 nutzt `docs/v12/PLAN.md`, `FINDINGS.md`, `PROGRESS.md` als autoritative Fortsetzung nach `/clear`. |
| `deepworkplan.com/spec/dwp-specification/` | Touched Surface (planned vs. actual, affected consumers, risk class isolated/seam/shared/unknown), Gates nach Risikoklasse, Final-State-Validation, **Gates sind Hypothesen** — vor uso am seeded defect / pre-change tree falsifizieren; `pipefail`, keine leeren Test-Selektoren; Review vor irreversiblem Schritt | v12-Tasks tragen Risk Class + Selected Gate + Reason; neue Gates müssen vor Vertrauen auf Rot laufen. Merge/Tag/Publish erst nach Final Review. |
| `github.com/Harduex/skills/autonomous-build-loop/REFERENCE.md` | `contract.md` (Done = Befehl + Exit 0), `CHECKPOINT.md` als Zustandsbeschreibung, **fertige Arbeit verlässt den Baum** (Task-Datei wird im Completion-Commit gelöscht; History via `git show`) | v12: `docs/v12/CHECKPOINT.md` wird jeden Zyklus neu geschrieben; abgeschlossene Task-Dateien werden im selben Commit entfernt. |
| `github.com/pedro-angel/agent-methodology/AGENTS.md`, `getagentdepot.com/playbooks/agent-self-improvement.md` | Fuzzy Output → verifizierbares Signal: externe Oracles (Compiler, Tests, Schema, Held-Out); 6-Stufen-Zyklus Capture→Grade/Falsify→Reflect/Cluster→Synthesize→Replay/Holdout→Crystallize/Witness; `regressionCount===0` vor Promotion | v12-Self-Healing-Loop: externer Verifier (ctest/pip/nvidia-smi/Get-AuthenticodeSignature), Holdout-Fixtures, Promotion nur bei 0 Regressionen, Receipt in `PROGRESS.md`. |
| `github.com/wikieden/vloop` | Judge ≠ Executor (anderer Backend, read-only), Control-Files hash-guard, Caps (max_iterations, max_redesign_rounds=3, budget), L3-Aktionen (merge/deploy/publish) immer menschlich | v12: Evaluator-Plane (gates/) read-only für Proposer; 3 Repairs; Merge/Publish bleiben Owner-Approval (hier durch Owner-Vollmacht gedeckt, aber protokolliert). |

**Netto:** Ein guter Long-Horizon-Plan ist **kein langes Prosa-Dokument allein**, sondern Plan + Findings + Progress + CHECKPOINT + ausführbare Contract-Zeilen, mit Risk-Class-gesteuerten Gates und externem Judge.

---

## 4. Self-Healing-Loop-Design (v12, operativ)

```text
CAPTURE     → Befehl, Exit-Code, Rohausgabe, UTC, Commit-SHA in PROGRESS.md
FALSIFY     → Gate vor dem Fix gegenSeed-Defekt/pre-change tree laufen lassen (rot sehen)
CLASSIFY    → stabile ID + Risk Class (isolated/seam/shared/unknown)
HYPOTHESIS  → ein Satz: "Änderung X lässt Gate Y grün, weil Z", vor dem Edit in PLAN.md
MINIMAL     → ein Work Item, gates/ nie editieren, keine Secrets, kein Global-Env
VERIFY      → exakter Gate-Befehl aus Touched Surface; leere Selektion = Fehler
RECORD      → PASS/FAIL + Evidence-Pfad + Exit-Code; CHECKPOINT.md neu schreiben
REFLECT     → rot: andere Hypothese (max 3), grün: Task [x], Datei löschen, Commit
REPLAY      → Holdout + Regression Count === 0 vor Promotion
REVIEW      → Final Review vor Tag/Publish; Judge ≠ Executor soweit möglich
REPEAT      → bis DoD oder präziser Owner-Blocker
```

**Harte Rails:** kein CUBIN/SASS; kein CUDA-13 auf sm_61; kein bf16/FP8-Hardware-Claim; kein 9B-Load ohne Freigabe; kein `SKIP→PASS`; kein Self-Declared-Stable; kein Token in URL/Repo; keine Global-Env-/Treiber-/BIOS-Änderung; `gates/` read-only.

---

## 5. Waves, Touched Surfaces und Gates

| Wave | Ziel | Touched Surface | Risk Class | Gate |
|---|---|---|---|---|
| W0 | Ledger-Dateien + CHECKPOINT + Contract | docs/v12/* | not applicable | Dateien + `git diff --check` |
| W1 | versions-Konsistenz `12.0.0`, Release-Notes | Header/CMake/pyproject/PyInit/README/Docs | shared/core | `DOC_CONSISTENCY_PASS`, `VERSION_MANIFEST_PASS` |
| W2 | L-02/L-04 Fence- und Device-Local-Pfad auf P4/P400 testen | src/backends/vulkan, tests/unit/test_vulkan.cpp | seam | CTest CPU 14+/Release 15+ |
| W3 | L-11 echte Vulkan-Timestamp-Benchmarks | src/cli/hcsbench, docs/benchmarks | seam | `hcsbench --json` mit `timing_source:vulkan_timestamp` |
| W4 | L-22 SignPath-Vorbereitung + unsigned Gate | .github/workflows, docs/release/SIGNING.md | seam | `Get-AuthenticodeSignature` oder präziser `A1_OPEN` |
| W5 | L-13/L-25 Memory-Budget auf P4 kalibrieren | scripts/hcs_mem_budget, hcsdoctor, REST | seam | 12/12 Ledger + `BUDGET_UNKNOWN` |
| W6 | L-28 Canvas-/UI-Regression + Screenshots | studio/index.html, ui_page.cpp, tests/ui | isolated/seam | UI-CTest + Screenshots |
| W7 | A2 Clean-VM (falls Owner freigibt) | installer, VM-Setup | shared/core | Install/Upgrade in VM oder `A2_OPEN` |
| W8 | A3 NVIDIA real: P4/P400 Doctor + Benchmark | hcsdoctor, docs | isolated | `hcsdoctor --json` + torch-Probe |
| W9 | **Final Review + v12.0.0 stable release + cloud + README** | tags, release assets, Vercel, README | shared/core | §7 Hard Gate |

Maximal 3 Repairs pro Task; danach Blocker in `docs/v12/FAILURES.md` und sichere Read-Only-Arbeit.

---

## 6. Echte Benchmarks (Pflicht für v12 stable)

- `hcsbench --json --reps 30 --warmup 5` auf P4 (Vulkan) **und** CPU-Fallback, chronologische `samples_ms`, `verified:true`.
- Mindestens 8 Kernel (vecadd, scale, reduce_sum, dot, matmul, gemm, scan, transpose) mit Roh-JSON unter `docs/v12/evidence/bench-*.json`.
- `timing_source` explizit: `vulkan_timestamp` wenn Query verfügbar, sonst `wall_clock_submit_and_wait` (L-11 ehrlich).
- `nvidia-smi` pre/post (Temperatur, VRAM, Util), `git rev-parse HEAD`, Toolchain-Versionen im selben JSON.
- `torch 2.7.1+cu126` FP32-Matmul-Parität als separater Proof (bereits v11.3).
- Keine Zahl ohne Datei; `upstream-reported` nie als `HCSUDA-measured` labeln.

---

## 7. Hard Gate v12.0.0

| Gate | Befehl/Exit 0 | Bei Fail |
|---|---|---|
| Version | `DOC_CONSISTENCY_PASS version=12.0.0`, `VERSION_MANIFEST_PASS` | Blocker |
| Lokaler Proof | MSVC `windows-cpu-only` + `windows-release` CTest 100 %, Installer + Wheel + SHA256 | `BUILD_BLOCKED` mit Pin |
| Benchmarks | 8 Kernel × 2 Backends, Roh-JSON + Timing-Source | `BENCH_MISSING` |
| Limitations | Jede fixbare L-ID hat Evidence; nicht fixbare als Owner-Gate in FAILURES | `LIMITATION_UNRESOLVED` |
| Signing | `Get-AuthenticodeSignature` Valid **oder** `A1_OPEN` + SHA256 + Warnung | nie Fake-Signatur |
| Online Release | `v12.0.0` stable GitHub, Assets + SHA256SUMS | Blocker |
| Cloud | Vercel `READY`, Alias `hcsuda-webgpu-demo.vercel.app`, Source = Release-Commit | `requires_user_action` |
| README | `v12.0.0`, Counter, Release-Link, ehrliche Blocker | Doc-Gate |

Reihenfolge: Local Proof → Benchmarks → Final Review → Tag → Push → Cloud → README → Report.

---

## 8. Definition of Done

- [ ] `PLAN.md`/`FINDINGS.md`/`PROGRESS.md`/`CHECKPOINT.md`/`CONTRACT.md` existieren und stimmen.
- [ ] Jede fixbare Limitation aus §1.1 hat PASS-Evidence; jede nicht fixbare präzisen Blocker.
- [ ] Echte Benchmarks auf P4 + CPU mit Roh-JSON und Timing-Source.
- [ ] Two-Plane-Loop: `gates/`未被 Proposer editiert; Regression Count 0 vor Promotion.
- [ ] SignPath-Entscheidung dokumentiert; keine Self-Signed-Fake-Signatur.
- [ ] v12.0.0 stable + Cloud READY + README aktuell.
- [ ] A1/A2/A3/M-9B/B-007/B-006/DLM-Gates ehrlich berichtet.

---

## 9. Quellen

`docs/KNOWN_LIMITATIONS.md` (vollständig, 249 Zeilen) · Round 1: opencodex code-signing, evi-ai code-signing, daintree#5831, alekk89 SIGNING.md, localai Windows install, llama.cpp#27360, ollama#17748 · Round 2: OthmanAdi/planning-with-files, deepworkplan DWP spec, Harduex autonomous-build-loop, pedro-angel agent-methodology AGENTS.md, getagentdepot self-improvement playbook, wikieden/vloop.

---

*Made with love by HCSMedia & timfromhcs.*

## 10. Zusätzliche Websearch-Runden 3–5 (2026-12-10) — Hardware, Image/Video-Gen, Abliteration

### Round 3 — echte Hardware-Klassifikation

| Karte | Fakten | Konsequenz |
|---|---|---|
| Tesla P4 | 8 GiB GDDR5, 256-bit, **192,3 GB/s**, 75 W, Pascal GP104, cc 6.1, TCC, kein Lüfter | einzige brauchbare lokale Gen-Karte; Thermik-Guard ≥ 80 °C zwingend; FP32-Pfad (kein bf16/FP8-Hardware-Claim) |
| Quadro P400 | 2 GiB GDDR5, 64-bit, **32 GB/s**, 30 W, 256 CUDA-Cores, Pascal, WDDM | Display-/Vulkan-Testkarte, **kein** Modell-Load; nur Vulkan-Backend-Proof |
| Ryzen 7 7735HS + Radeon 680M | iGPU, geteilter Speicher, Vulkan 1.4; Referenzmaschine laut KNOWN_LIMITATIONS | DirectML-/ONNX-Pfad (SD-Turbo) möglich, aber `Vulkan_Host`/GTT-Problem (Round 1) — `--load-mode mmap` nötig |
| Treiber-Klippe | Pascal braucht CUDA 12.x; CUDA 13.5 verlangt Treiber ≥580 und unterstützt sm_61 nicht | CUDA-12.9/12.4-Fenster bleibt; kein cu128/129/13x auf P4 |

### Round 4 — Image/Video-Gen-Backends SOTA 2026 (für P4 8 GiB)

| Modell | VRAM (publiziert/gemessen, nicht unsere Messung) | Lizenz | v12-Entscheidung |
|---|---|---|---|
| **Z-Image-Turbo** | GGUF Q4_K_M ~5,0–6,9 GiB, Q8_0 ~7,2 GiB, 8 Schritte | **Apache 2.0** | bester Kandidat für P4; explizite Owner-Freigabe für Download nötig (Q-17) |
| **FLUX.2 [klein] 4B** | FP8 ~4,1–6,2 GiB, 4 Schritte | **Apache 2.0** | zweiter Kandidat; Pascal FP32-Pfad beachten (kein BF16-Tensor-Core) |
| SDXL / SD-Turbo | SDXL fp16 ~5,6–6,9 GiB; SD-Turbo ONNX ~4,8 GiB | OpenRAIL++/Stability | ist bereits in `hcsinfer` als externer Adapter dokumentiert; ONNX-DirectML für 680M |
| FLUX 3 Image Klein 5.6B | int8 ~5,8 GiB, 16 Schritte | FLUX Kommunity (<$5M Umsatz, Filter/Pflichten) | nicht v12 — Lizenzbedingungen |
| Qwen-Image 2.1 | int8 ~7,3 GiB + 9,4 GiB Encoder → Offload nötig | Qwen Research, **keine kommerzielle Nutzung** | nicht v12 |
| HunyuanVideo 1.5 | ~8,3–14 GiB mit Offload, 480p | Tencent, **EU/UK/KR ausgeschlossen** | nicht v12 (Recht) |
| Wan 2.2 TI2V-5B | GGUF Q4_K_M 3,4 GiB / Q8_0 5,4 GiB, 832×480 49 Frames ~1 min auf 8 GiB (upstream-reported) | **Apache 2.0** | bester Video-Kandidat für P4; `--load-mode mmap` + Offload, kein 9B-/Full-Model |
| LTX-2.5 / LTX-2.3 distilled | 8–12 GiB bei niedriger Auflösung | varies | Research-only, nicht v12 |

**Wichtig:** Text-Encoder sind der eigentliche VRAM-Fresser (T5-XXL 9,8 GiB fp16 / 2,9 GiB Q4; Qwen3-VL-8B 17,5 GiB bf16). Encoder einmal laufen lassen, dann entladen, bevor der Denoiser lädt. Das ist genau die `plan → admit → resident → cancel`-Leiter aus dem v11-Admission-Pfad. GGUF ist meist **Speicher-, nicht Geschwindigkeitsgewinn** (Dequant-On-The-Fly).

**v12-Entscheidung:** Image/Video-Gen bleibt **Research-/Fixture-Lane** (kein Modell-Download ohne sichtbare Freigabe). Der Admission-Pfad wird so erweitert, dass er `encoder → unload → denoiser → VAE` als Phasen mit je eigenem Budget-Snapshot modellieren kann; echte Generierung erst nach Owner-Freigabe in v13.

### Round 5 — Abliterated Modelle

| Quelle | Finding | Entscheidung |
|---|---|---|
| `arxiv 2612.06691` (Heretic 1.x/2.0) | Selektionsregel/KL-Cap ändert Ergebnisse stärker als Tool-Version; 972 Held-out-Prompts nötig; Keyword-Counts überschätzen Ablehnung | falls wir je ablitieren: Held-out + selektionsregel dokumentieren, nie Keyword-only |
| `arxiv 2612.10050` (Sparbliteration) | <1 % Gewichtsänderung genügt; Utility-Verlust klein; Refusal ist keine Sicherheitsgrenze | Sicherheit **außerhalb** des Modells: Input/Output-Filter, Logs, Rechte, keine Tools |
| `arxiv 2611.20148` (Centered Ablation) | Directional Ablation unter-/überfeuert; Common-Mode ausprojizieren; zwei Judge-Scores können kollabierte Texte gegensätzlich bewerten | kein Self-Judge ohne externen Verifier |
| `pasqualepillitteri.it`, `aviperera.com`, `abliterator.ai`, `Limitlessmatrix/abliteration-study` | "Uncensored" ist kein technischer Begriff; EU AI Act: Modifikation meist keine Provider-Pflicht, aber Deployer-Verantwortung;商用禁止; keine Tools an un geprüfte Modelle; Lizenz/AUP beachten; nie als safety-tuned Assistant ausgeben | **v12 lädt, baut oder deployt keine abliterated Modelle.** Research-Notiz + AUP-Regel in `docs/v12/FINDINGS.md`; Falls ein Owner es explizit will: eigenes, isoliertes, netzwerkfreies Package mit `ablation_card.json`, Held-out-Eval und externem Judge |

### Update der Wave-Tabelle

- **W10 (neu, Research):** Hardware-/Gen-Modell-Matrix, `plan→encoder→unload→denoiser→VAE`-Admission-Design, AUP-Regel für abliterated Modelle. Gate: Doku + ADR, **kein** Modell-Download.
- **W11 (v13, Owner-Gate):** Z-Image-Turbo oder FLUX.2-klein-4B auf P4 mit `--load-mode mmap`, Encoder-Offload, echte 512/1024px-Evidenz; Wan 2.2 TI2V-5B 480p nur nach Freigabe.

*Made with love by HCSMedia & timfromhcs.*
