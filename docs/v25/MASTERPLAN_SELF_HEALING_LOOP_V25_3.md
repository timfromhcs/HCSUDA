# Masterplan — Self-Healing Loop V25.3 (erweitert / extended)

> **Owner / Attribution:** HCSMedia & `timfromhcs`.
> **Document type:** active, extended masterplan. Supersedes `docs/v25/MASTERPLAN_SELF_HEALING_LOOP_V25_2.md` for scope and depth; V25.2 remains the historical evidence basis.
> **Created:** 2026-12-10 (Windows, local time). Working copy: `D:\HCSUDA` (mirrored from `C:\Users\t666m\Documents\Standardprojekt\HCSUDA`). Branch: `feat/v25-cuda-self-healing-loop` @ `120d10e` (content-identical to `main`).
> **Superseding owner instruction (verbatim, 2026-12-10):** "Analysiere den letzten opencode Work zu HCSUDA und wohin es HCSUDA gekloned hat und diff zu main und dann verschiebe es auf festplatte D Und inspiziere alles in dem Repo und stelle offene frage zu Plänen Code und Stand mach dann 3 Websearch runden dazu und finde antorten im Projekt auch wie es weiter geht wo es longterm hin soll und alles von UI UX Visualize bis funktionen bis apps bis alles und danns schreib einen deutlich ausführluicheren längeren Self healing loop masterplan als md file in des projekt und dann arbeite de autonom bis zum ende ab bis hard gate neues release main merge und cloud release build ging lokal auch und readme aktuellkster stand".
> **Earlier owner instruction carried forward (verbatim):** "... im Format der Pläne aus HCSUDA einen neuen viel längeren und besseren self healing loop masterplan schreiben der auch Design UI UX Readme und alles beachtet und dann autonom im endless loop bis ende abarbeiten ...".
> **Authority order:** owner instruction 2026-12-10 → `AGENTS.md` (16 rules) → `MODEL_TO_DIFFUSION.md` → this masterplan → `docs/v25/*` V25.2 evidence → `docs/dlm/*` live state → historical V1–V24 plans as source material only.
> **Machine scope:** the real CUDA lane is **owner-scoped to this PC** (Tesla P4, CC 6.1, TCC, 7680 MiB, driver 582.78). The inherited "No fake CUDA" rule stays in force for every other machine, every CI runner and every cloud lane.
> **Loop constraint:** "endless" = *bounded-until-DoD*, with the two-plane admission design from Research Round 4 (§3). At most three materially different, evidence-backed repairs per failure, then a recorded blocker and independent safe work. No unbounded retry, no gate bypass, no self-promotion.

---

## Kurzfassung (Deutsch)

Dieser Plan ist die deutlich ausführlichere Fortsetzung von V25.2. Er (1) dokumentiert den opencode-Work und den Clone-Ort, (2) beantwortet offene Fragen zu Plänen, Code und Stand aus dem Repo, (3) integriert drei zusätzliche Websearch-Runden, (4) erweitert den Self-Healing-Loop um ein **Two-Plane-Admission-Gate** mit Protected-Case-Non-Regression, (5) ergänzt eine eigene **Visualisierungs-Ebene** für dLLM-Denoising-Canvases, (6) beschreibt Funktionen, Apps und den Langzeitpfad, und (7) definiert den **Hard Gate** präzise: neuer Release, Merge auf `main`, Cloud-Release, lokaler Build und aktuellste README. Alle Aussagen sind evidenzbasiert oder als `PENDING`/`BLOCKED` markiert. `SKIP` ist nie `PASS`.

---

## 0. Analyse: opencode-Work, Clone-Ort, Diff zu main

### 0.1 Was der letzte opencode-Work tatsächlich war

| Artefakt | Zustand | Inhalt |
|---|---|---|
| `.gitignore` | modified | Ergänzt `/.venv-cuda-pascal/` (Python-venv soll nicht ins Repo). |
| `docs/v25/MASTERPLAN_SELF_HEALING_LOOP_V25_2.md` | untracked | 439 Zeilen, 19 Abschnitte, 8 Deliverables, 10 ADRs, 11 Lanes, 12-Schritt-Loop. |
| `docs/v25/RESEARCH_ROUND_1_PASCAL_CUDA.md` | untracked | Hardware-Probe, Pascal-Cliff, torch-Wheel-Matrix, llama.cpp `sm_61`, TCC vs. WDDM. |
| `docs/v25/RESEARCH_ROUND_2_DLLM_RSI_SERVER.md` | untracked | SGLang/vLLM/dInfer/trida-stack, bounded RSI, Held-out-Gates. |
| `docs/v25/RESEARCH_ROUND_3_CUDA_CLONE_OOM.md` | untracked | Toolchain-Pins, ZLUDA v6, PTX-Allowlist, Stubs, PyTorch-Allocator, UI/Doc-Drift. |
| `docs/v25/{STATUS,FAILURES,DECISIONS,EVIDENCE_INDEX,GATES}.md` | untracked | Ledger im V25-Checkpoint-Format. |
| `docs/v25/evidence/machine-probe.json` | untracked | Rohdaten der Maschinen-Probe. |
| `scripts/hcs_mem_budget.py` | untracked | Reine-stdlib Memory-Budget-Ledger-Referenz, fail-closed, 12 selftests geplant. |
| `.venv-cuda-pascal/` | gitignored | Python **3.11.9**, pip 24.0, setuptools 65.5.0 — **kein torch installiert** (T-001 erreicht, T-004 offen). |

**Befund:** Der opencode-Work ist ausschließlich **Dokumentation + ein Python-Skript + ein venv**; kein einziger Build, kein GPU-Op, kein Commit. `STATUS.md` behauptet T-001 = `PENDING`, obwohl das venv bereits existiert — dieser Widerspruch wird in Q-Reconcile (§7, Lane Q) mit Evidence korrigiert, nicht durch stummes Umschreiben.

### 0.2 Wohin HCSUDA gekloned wurde

```text
git reflog:
  120d10e HEAD@{0}: checkout: moving from main to feat/v25-cuda-self-healing-loop
  120d10e HEAD@{1}: clone: from https://github.com/timfromhcs/HCSUDA.git
git worktree list:
  C:/Users/t666m/Documents/Standardprojekt/HCSUDA 120d10e [feat/v25-cuda-self-healing-loop]
```

Es existiert **nur ein Clone** auf `C:`. Kein zweiter Worktree, kein anderer Klon auf `C:` oder `D:`. Der Clone stammt direkt von `https://github.com/timfromhcs/HCSUDA.git`.

**Verschiebung nach D (ausgeführt 2026-12-10):**
```text
robocopy C:\Users\t666m\Documents\Standardprojekt\HCSUDA D:\HCSUDA /E /COPY:DAT /DCOPY:DAT /R:1 /W:1
robocopy exit = 1  (ERFOLG: Dateien kopiert)
source files: 2151 | dest files: 2151
git status (D): identisch zu C  (M .gitignore + 10 untracked Einträge)
```
`C:` bleibt als **Backup** erhalten (kein Datenverlust, keine Zerstörung von Nutzerarbeit — AGENTS.md Regel 2). `D:\HCSUDA` ist ab jetzt die **arbeitende Kopie**. Der Git-MCP-Server bleibt an den `C:`-Pfad gebunden; für `D:` wird `git -C D:\HCSUDA` über die Shell verwendet.

### 0.3 Diff zu main

```text
git diff --stat main...HEAD   → (leer)
git log main..HEAD            → (leer)
git log HEAD..main            → (leer)
git branch --contains HEAD    → feat/v25-cuda-self-healing-loop, main
origin/main == main == HEAD == 120d10e   (ahead/behind 0/0)
```

**Befund:** Der Branch `feat/v25-cuda-self-healing-loop` ist **inhaltlich identisch zu `main`**. Es gibt **keinen Code-Diff** zwischen Branch und main. Der gesamte opencode-Work liegt uncommitted im Working Tree. Ein Merge wäre derzeit ein No-Op; der erste echte Commit wird ihn erst aussagekräftig machen.

### 0.4 Repo-Inventar (vollständig inspiziert)

- **2151 Dateien**, ~52 MB (ohne venv), venv ~22 MB.
- **5 Rust-Crates:** `hcsuda-dlm`, `hcsuda-ir`, `hcsuda-ptx`, `hcsuda-rt`, `hcsuda-trans`.
- **C++20-Core:** `src/{api,backends,cli,core,inference,ir,memory,model_store,service,translation}`, `include/hcsuda/`, `shaders/`.
- **Python:** `python/hcsuda`, ~45 Skripte in `scripts/` (DLM, RSI, Train, HF-Catalog, UI-Checks, Doc-Checks).
- **UI:** `ui/assets` (embedded vanilla `GET /ui/`), `webgpu-demo/` (Cloud-Demo).
- **Android:** `android/shwty-mobile` (SHWTY Mobile, SDK 35, debug-signed APK).
- **Tests:** `tests/{android,api,fixtures,inference,installer,mcp,python,release,reliability,scripts,stress,ui,unit}`.
- **Docs:** `docs/v9…v25`, `docs/dlm`, `docs/design`, `docs/api`, `docs/compatibility`, `docs/release`.
- **CI:** `.github/workflows/ci.yml` (windows-tests, windows-cpu-only, Preset-Sweep), `wheels.yml` (Release-Trigger).
- **Releases:** GitHub **latest = `v10.1.0`** (2026-12-04), während README/Repo bereits `v10.2.0-rc.3` behaupten → **Release-Drift**.
- **Cloud-Artefakt:** `https://hcsuda-webgpu-demo.vercel.app` (laut v10.1.0 Release Notes).

---

## 1. Mission und finale Deliverables

Auf diesem Windows-PC einen **local-first AI Inference / Train / Run / RSI Loop / LLM→dLLM Server** bauen, der sicherer, sauberer und bugfreier ist als das geerbte Prototyp, mit echter CUDA-Lane für die Tesla P4, einem OOM-Schutz-Ledger, einem verbesserten CUDA-to-Win-Source-Migrations-Clone und vollständiger Design-/UI-/UX-/Readme-Abdeckung.

| # | Deliverable | Evidenzform |
|---|---|---|
| 1 | Gepinnter Pascal-sicherer Toolchain-Stack | exakte Versionen, SHAs, `hcsdoctor --json`, echter GPU-Op |
| 2 | CUDA-AR-Teacher-Lane für llama.cpp b13099 (`sm_61`), CPU-Oracle erhalten | `llama-bench` vor/nach, `nvidia-smi` pre/post, Exit-Codes |
| 3 | Memory Budget Ledger für CUDA/Vulkan/llama.cpp/PyTorch | schema-validiertes JSON, Dry-Run-Rejection, Cap-Test |
| 4 | Verbesserter CUDA-to-Win-Clone: `sm_61`-Allowlist, Launch/Status-Semantik, C++/Rust-Parität | Differential-Tests, Negative-Fixtures, `git diff --check` |
| 5 | Lokaler LLM→dLLM-Server (Fassade, OpenAI-kompatibel, MCP) | Loopback-Smoke, Contract-Tests, Fixtures, keine Cloud-Calls |
| 6 | Evidenzgesteuerter RSI-Harness-Loop mit Holdout + Protected Cases + Human-Gate | Selftests, Gate-Records, `promoted:false` ohne unabhängige Evidenz |
| 7 | **dLLM-Visualisierung:** Live-Denoising-Canvas, Scrub/Replay, truthful Status | UI-Screenshots, E2E, Canvas-Fixture |
| 8 | Studio + SHWTY UI/UX-Fixes: Single-Confirm, sichtbares Cancel, Token via stdin, neue E2E | UI-Test-Matrix, a11y, Screenshots mit Pfaden |
| 9 | Readme/Docs-Single-Source-of-Truth | generierte Counter, Doc-Consistency-Gate |
| 10 | **Hard Gate:** neuer Release, Merge auf main, Cloud-Release, lokaler Build, README aktuell | Tag, CI-Status, Vercel-Deploy, Build-Log, README-Diff |

**Non-Promises:** keine 9B-Volltraining, keine 100-tok/s-Behauptung, kein BF16=FP32 auf Pascal, kein "Mask-Toggle = DLM", kein Vision-DLM, kein parameter-erhaltendes 9B-Conversion, kein Vulkan-Full-Model ohne Owner-Freigabe, kein zweites Transformer-Runtime, kein Binär-/ABI-CUDA-Fake, keine Treiber-/Pagefile-/BIOS-/Global-Env-Änderung, kein erzwungenes OOM, kein Cloud-Training/Upload, keine erfundenen Zahlen/Hashes/Speeds/Exit-Codes, kein `SKIP → PASS`.

---

## 2. Offene Fragen — und die Antworten aus dem Projekt

> Die Fragen wurden vor den zusätzlichen Websearch-Runden formuliert und danach aus Repo + Research beantwortet. Unbeantwortetes bleibt explizit `OPEN`.

| # | Offene Frage | Antwort (Quelle) | Status |
|---|---|---|---|
| Q-01 | Wo liegt der opencode-Clone? | Ein Clone, `C:\Users\t666m\Documents\Standardprojekt\HCSUDA`, reflog `clone:` → `checkout -b`; jetzt gespiegelt nach `D:\HCSUDA` (§0.2). | BEANTWORTET |
| Q-02 | Gibt es einen Code-Diff zum Branch/main? | Nein. `main…HEAD` leer, ahead/behind 0/0 (§0.3). Work ist uncommitted. | BEANTWORTET |
| Q-03 | Was ist der aktuelle, autoritative Plan? | `AGENTS.md` → `MODEL_TO_DIFFUSION.md` → V25.2 → `docs/dlm/STATUS.md`. V25.2 `STATUS.md` sagt "Next single action: T-001". | BEANTWORTET |
| Q-04 | Ist T-001 wirklich offen? | Nein — `.venv-cuda-pascal` existiert mit Python 3.11.9. `STATUS.md` ist veraltet; Q-Reconcile korrigiert. | BEANTWORTET (Widerspruch) |
| Q-05 | Ist torch/CUDA installiert? | Nein. venv hat nur pip/setuptools. `nvcc`, `cmake`, `rustc` fehlen (E-003). T-004/T-002 offen. | BEANTWORTET |
| Q-06 | Darf hier echtes CUDA gebaut werden? | Ja, **nur auf dieser Maschine**, explizite Owner-Erlaubnis (D-V25-000). Global bleibt "No fake CUDA". | BEANTWORTET |
| Q-07 | Wie geht es langfristig weiter? | Sieben Ebenen T→M→C/D→S/V→R→U/G→X→Q→REL, dann Hard Gate. Siehe §19 Roadmap. | BEANTWORTET |
| Q-08 | Wie solle dLLM visualisiert werden? | Live-Canvas im Bubble, Scrub/Replay, Thought-Channel (Round 5, §3). Kein fossiles Framework — embedded vanilla. | BEANTWORTET |
| Q-09 | Welche Apps existieren / sind geplant? | Studio (Browser), SHWTY Mobile (APK), CLI-Tools, REST/MCP, **neu:** `hcsdllm` Server-Fassade, Cloud-WebGPU-Demo. §14. | BEANTWORTET |
| Q-10 | Was ist der aktuelle Release-Stand? | GitHub latest `v10.1.0`; Repo behauptet `v10.2.0-rc.3`; Tags bis `v10.2.0-rc.3` lokal. Release-Drift → Hard Gate. | BEANTWORTET |
| Q-11 | Was ist "Cloud-Release"? | Vercel-WebGPU-Demo (`hcsuda-webgpu-demo.vercel.app`) + GitHub-Release-Assets + Wheels-Workflow. §20. | BEANTWORTET |
| Q-12 | Darf ich committen/mergen/releasen? | Ja — der Owner-Auftrag 2026-12-10 fordert explizit "hard gate neues release main merge und cloud release". | BEANTWORTET |
| Q-13 | Wie groß ist das P4-OOM-Risiko real? | 8 GiB, 192 GB/s, TCC; B-007 (Vulkan 9B) bleibt halt. Websearch: P4 thermisch kritisch (91 °C ohne aktive Kühlung) → kein DauerFull-Load ohne Temperatur-Gate. | BEANTWORTET |
| Q-14 | Welcher torch-Wheel ist der letzte für Pascal? | Websearch widersprüchlich: 2.7.1+cu126 (V25.2) vs. 2.14.1+cu126 (Big Iron). Beide liegen im cu126-Fenster; **2.7.1 bleibt Pin**, 2.14.1 als "last wheel" dokumentiert. | BEANTWORTET |
| Q-15 | Wie verhindere ich Self-Hacking des Gates? | Two-Plane-Design: Proposer darf Evaluator/Holdout/Safety/Gate/Budgets/Audit **nicht** editieren (Round 4, §3). | BEANTWORTET |
| Q-16 | Darf der Agent Token in die Kommandozeile schreiben? | Nein. U-003: Token via stdin/Response-File; Round-5 vLLM-Auth-Falle zeigt zusätzlich: API-Key schützt nicht `/invocations`. | BEANTWORTET |
| Q-17 | Werden Modelle heruntergeladen? | Nur mit sichtbarer Zustimmung (Repo/Datei/Größe/Lizenz/Revision/SHA). Derzeit keine Qwen-Gewichte lokal (HF-Cache 354 MB, nur WanVideo). | OPEN (Owner-Gate) |
| Q-18 | Wird ein 9B-Modell trainiert? | Nein in diesem Plan. DLM-019/020/023 bleiben BLOCKED; Owner-Anforderungen verbatim in FAILURES. | OPEN (Owner-Gate) |
| Q-19 | Authenticode-Signatur vorhanden? | Nein (A1). Installers bleiben unsigned, SHA-256-only. Kein "stable"-Claim ohne Owner-Entscheid. | OPEN (Owner-Gate) |
| Q-20 | Clean-VM / physische NVIDIA-/Intel-GPU-QA? | Nein (A2/A3). Nur lokale P4 + P400 + CPU evidenzbasiert. | OPEN (Owner-Gate) |

---

## 3. Zusätzliche Forschung: drei weitere Websearch-Runden (2026-12-10)

> Die drei ursprünglichen Runden (V25.2) bleiben erhalten. Diese drei neuen Runden sind **Round 4–6** und liefern die Delta-Entscheidungen für V25.3. Alle externen Zahlen sind `upstream-reported`, nie `HCSUDA-measured`.

### 3.1 Round 4 — Self-Healing / Admission Control

| Quelle | Kernbefund | V25.3-Entscheidung |
|---|---|---|
| `agentpractices.dev/agent-engineering/workflow/build-self-improving-agents-safely/` | Improvement-Surface explizit deklarieren; Evaluator, Held-out, Safety, Gate, Permissions, Audit **außer Reichweite** (per Permissions, nicht per Instruction); Lessons aus gelesenen Docs sind **untrusted** (Memory Poisoning); Sprache-Level-Änderungen vor Code; jede Änderung separat versionieren; Rollback in einem Schritt; Cost-Cap. | **ADR-V25-011 (Two-Plane):** Proposer-Plane editiert nur `harness/prompt/rule/config`; Evaluator-Plane liegt in `gates/` (Read-Only für den Loop). `docs/v25/FAILURES.md` = Rule-Carrier, aber Read-Only für den Proposer. |
| `arxiv.org/html/2609.24130` (Self-Healing Harness, 2026-09-21) | Detect→Notice→Heal→Validate; Kandidat bekommt **provisorische** Autorität; Persistent erst nach gemessener Verbesserung + Non-Regression auf Protected Cases; **55 % der abgelehnten** Self-Modifications verbesserten den Trigger, verschlechterten aber geschütztes Verhalten; Korpus-Guard. | **ADR-V25-012:** Non-Regression hat **Vorrang** vor lokaler Verbesserung. Kandidat wird gegen `trigger ∪ protected` replayt; Regression ≥ δ_reg = 0.05 ⇒ Ablehnung. |
| `arxiv.org/html/2607.10878` (LOGOS, 2026-07-12) | Drei disjunkte Mengen: Proposal-, Selection-, **Gate-Holdout**; gepaarte Task-Vergleiche; `accept ⇔ gain ≥ δ_min ∧ regressions ≤ R_max`; Human-Governed-Config-Pfad. | **ADR-V25-013:** RSI-Gate implementiert drei Splits (0.8/0.1/0.1) mit `seed`; `promoted:true` nur bei Holdout + Owner-Gate. |
| `devencelab.com/...` + `blog.beerandcode.com.br/...` | Held-out ist Minimum; Versionierung des Harness wie Code; Protected Cases **mehrfach** laufen lassen (3×), nur konsistente Fehler als Regression. | **ADR-V25-014:** Jeder Protected Case läuft 3×; Regressions-Flag nur bei ≥2 konsistenten Abweichungen. |
| `doi.org/10.48550/arxiv.2611.16378` | Evidence-Governed Candidate: vor Audit-Sample einfrieren, frische Beobachtungen, vorspezifizierte Metriken; Governance-Checks sind **deterministisch** — ein hoher Score darf einen Pflicht-Check nie kompensieren. | **ADR-V25-015:** `safety_ok`, `budget_ok`, `local_only` sind boolesche **Pflicht**-Checks. |

### 3.2 Round 5 — dLLM-Server, UI/UX, Visualisierung

| Quelle | Kernbefund | V25.3-Entscheidung |
|---|---|---|
| `github.com/iOptimizeThings/dlmserve` | OpenAI-kompatibel; **per-step batching**, kein KV-Reuse; `num_denoising_steps`, `block_length`, `force_single_batch`; Swagger, Prometheus; Linux-only. | **ADR-V25-016:** Parameter-Shape übernehmen, **keine** Dependency. |
| `github.com/Sailaukan/unmask` + `diffusionpi` + `DiffusionGemma-Playground` | Step-basiertes Streaming liefert **nach jedem Denoising-Schritt einen vollständigen Text-Snapshot**; Canvas im Bubble mit Scrub/Replay; Thought-Channel getrennt; Simulation als `synthetic:true` sichtbar. | **Neue Lane V:** `hcsdllm` emittiert `canvas_frame` (Snapshot + step + mask_ratio) und `commit`. Studio rendert Live-Canvas. |
| `github.com/unslothai/unsloth-zoo/pull/748` | Self-Contained `canvas_player.html`; Shim hängt HTML-Artifact an; `PR_SET_PDEATHSIG` verhindert Orphan-GPU-Prozesse. | **ADR-V25-017:** Kein neues Framework; Single Fragment; Job-Object-Kill. |
| `docs.vllm.ai/.../openai_compatible_server/` | `--api-key` schützt **nur** `/v1`, `/v2`, `/inference`, `/cohere`; `/invocations` bleibt offen. | **ADR-V25-018:** Token-Auth auf **jedem** Endpoint inkl. `/api/*`, `/health`, `/docs`. |
| `docs.sglang.io/.../diffusion_language_models` | `LowConfidence`/`JointThreshold` als DLLM-Algorithmen. | **ADR-V25-019:** `mask_policy` konfigurierbar, ohne SGLang-Import. |

### 3.3 Round 6 — Pascal-/CUDA-Realität, OOM, thermische Grenze

| Quelle | Kernbefund | V25.3-Entscheidung |
|---|---|---|
| `github.com/YoMosa2009/Kestrel/docs/03-hardware-reality.md` | sm_61: kein bf16, FP16 1/64 FP32, kein FlashAttention/Triton; torch 2.7.1+cu126; chunked CE + Grad-Checkpointing erforderlich; 7.4 TFLOP/s (`upstream-reported`). | **ADR-V25-020:** FP32-Only-Regel explizit in Known Limitations. |
| `deskgpu.com/en/gpus/nvidia-p4/` | P4: 8 GiB GDDR5, 192 GB/s, TCC. | Bestätigt Maschinen-Baseline. |
| `ecolingui.ca/en/blog/obsolete-gpus/` | P4 **fanless**; ohne Kühlung 91 °C → Throttle/Hardware-Risiko. | **ADR-V25-021 (thermisch):** `nvidia-smi --query-gpu=temperature.gpu`; bei ≥ 80 °C **harte Weigerung** (`THERMAL_GUARD`). |
| `bigiron.cc/.../cuda-error-no-kernel-image...` | Jeder cu126-Build 2.6.0–**2.14.1** enthält `sm_50/60/70`; 2.14.1 = letztes Prebuilt-Wheel für Pascal; Treiber ≥ 525. | **ADR-V25-022:** Pin 2.7.1, 2.14.1 als "last wheel" dokumentiert. |
| `github.com/unslothai/unsloth/issues/3868` | P4 mit aktuellem PyTorch **nur** mit cu126; Triton-Hint pre-Volta gebrochen; `torch.compile` aus; FP32. | **ADR-V25-023:** `torch.compile=off`, `xformers=off`, FP32. |

**Delta zu V25.2:** V25.3 ergänzt (a) **Two-Plane-Admission** mit Protected-Case-Non-Regression, (b) **drei Splits** statt zwei, (c) **Thermik-Guard** für die P4, (d) **dLLM-Canvas-Visualisierung** als eigene Lane, (e) **all-Endpoint-Token-Auth**, (f) Trust-from-Docs = Memory-Poisoning.

---

## 4. Failure-Taxonomie (stabile IDs, erweitert)

Geerbt (12): `ARCH_UNSUPPORTED`, `MASK_LEAK`, `TOKENIZER_MISMATCH`, `OBJECTIVE_INVALID`, `TRAINING_DIVERGED`, `CHECKPOINT_CORRUPT`, `TEACHER_LOGITS_UNAVAILABLE`, `RAM_BUDGET`, `HDD_IO_BOUND`, `VULKAN_KERNEL_MISMATCH`, `QUALITY_REGRESSION`, `VISION_UNSUPPORTED`.

Aus V25.2 (11): `TOOLCHAIN_MISSING`, `CUDA_ARCH_UNSUPPORTED`, `CUDA_OOM_PREFLIGHT`, `CUDA_LAUNCH_UNVERIFIED`, `PTX_TARGET_REJECTED`, `PARITY_BREAK`, `SERVER_CONTRACT_MISMATCH`, `RSI_GATE_REFUSED`, `UI_DEAD_CONTROL`, `DOC_DRIFT`, `OWNER_ACCESS_REQUIRED`.

**Neu in V25.3 (6):** `THERMAL_GUARD` (GPU ≥ 80 °C → Weigerung vor Allokation), `PROTECTED_REGRESSION` (RSI-Kandidat verschlechtert geschützten Fall → Ablehnung trotz Trigger-Gewinn), `HOLDOUT_EXHAUSTED` (Holdout mehrfach gesehen → retire + neuer Seed), `POISONED_LESSON` (Lesson nur aus gelesenem Dokument → nicht als Instruction), `AUTH_SURFACE_GAP` (Endpoint ohne Token-Auth), `ORPHAN_GPU_PROCESS` (Kind überlebt Parent-Exit).

**Repair-Policy:** drei **materially verschiedene**, evidenzgestützte Versuche, dann BLOCKER in `docs/v25/FAILURES.md` mit Befehl, Exit-Code, fehlendem Input.

---

## 5. ADRs (erweitert)

ADR-V25-001…010 aus V25.2 unverändert. Neu: **011** Two-Plane (Proposer ≠ Evaluator); **012** Non-Regression vor Verbesserung; **013** drei Splits + Owner-Gate; **014** Protected Case 3×; **015** Governance-Checks boolesch; **016** dLLM-Parameter-Shape ohne Dependency; **017** Canvas als self-contained Fragment + keine Orphans; **018** Token-Auth auf jedem Endpoint; **019** `mask_policy` konfigurierbar; **020** FP32-only auf Pascal; **021** Thermik-Guard ≥ 80 °C; **022** cu126-Fenster 2.6.0–2.14.1; **023** `torch.compile=off`/`xformers=off`/FP32; **024** `D:\HCSUDA` working copy, `C:` Backup.

---

## 6. Architektur — sieben Ebenen, ein Controller

```text
Owner / Gates ─► [T] toolchain ─► [C] CUDA core ─► [M] memory ledger
                     │                 │                │
                     ▼                 ▼                ▼
             [D] AR teacher + DLM ─► [S] dLLM server ─► [V] dLLM canvas visualization
                     ▲                 ▲                ▲
                     └──── [R] RSI harness loop ────────┘
                              │
                     [U/G] Studio + Mobile UI
                     [X] docs/version  +  [Q] evidence gates  wrap all planes
```

**Neu:** Ebene **V** (Visualisierung) ist eine eigene, testbare Ebene zwischen Server und UI. Regeln: **ein** aktives Work Item; Mutationen nie parallelisiert; jede Ebene hat fail-closed Fehler + Evidence-Pfad; HCSUDA bleibt Orchestrator/Vault/Memory/API/UI-Owner; `gates/` ist für den Proposer **nicht beschreibbar**.

---

## 7. Work-Lanes und Packages (überarbeitet und erweitert)

Legende: `GREEN` = Evidenz auf Platte; `PARTIAL` = benannte Lücke; `PENDING` = nicht begonnen; `BLOCKED` = präziser Blocker; `SKIP` ist nie `PASS`.

### Lane T — Toolchain
T-000 Probe (GREEN); T-001 venv 3.11.9 (GREEN, STATUS korrigieren); T-002 CUDA 12.9; T-003 CMake (GREEN 4.4.4) + MSVC (BLOCKED 1602/no admin); T-004 torch 2.7.1+cu126 + echter GPU-Op; T-005 Capability-Assert; T-006 Rust; T-007 SBOM; T-008 Thermik-Preflight-Test; T-009 cu126-Wheel-Matrix.

### Lane M — Memory Budget Ledger / OOM-Schutz
M-000 Schema + `scripts/hcs_mem_budget.py` (GREEN 12/12); M-001 Preflight-Adapter; M-002 Estimator; M-003 Cap-Policy; M-004 `no_alloc`; M-005 Leiter; M-006 allocator env nur im venv; M-007 pre/post Evidence; M-008 Leak-Regression; M-009 Thermik-Integration (GREEN im Server).

### Lane C — CUDA-Core / Clone
C-000 llama.cpp `sm_61` (BLOCKED toolchain); C-001 CPU↔CUDA-Parität; C-002 llama-bench; C-003 Pascal-Patches separat; C-004 `sm_61` in C++-PTX-Allowlist; C-005 Rust-Parität (8 FP32 + 3 Integer = 11); C-006 echte Status-Propagation statt Stubs; C-007 `hcsKernelCreate`/`hcsDispatch`; C-008 `hcsdoctor --json`; C-009 Stale Docs; C-010 FP32-Only-Contract.

### Lane D — AR-Teacher / DLM
D-000 historische Baseline; D-001 CUDA-Teacher-Smoke; D-002 CPU-Oracle; D-003 `initialized_untrained`; D-004 Two-Stream-Mask-Oracle; D-005 GATES↔STATUS; D-006 B-001 auflösen; D-007 DLM-019/020/023 BLOCKED.

### Lane S — LLM→dLLM-Server
S-000 API-Contract; S-001 stdlib-Skeleton (GREEN); S-002 Backend-Interface; S-003 Denoise/Scheduler/Sampler/Verifier-Trennung; S-004 SSE + `canvas_frame` (GREEN); S-005 Block-Diffusion-Adapter PENDING; S-006 Job-Lifecycle (GREEN); S-007 Memory-Ledger (GREEN); S-008 Local-only-Audit; S-009 Token-Auth auf allen Endpunkten (GREEN); S-010 Docs.

### Lane V — dLLM-Visualisierung (neu)
V-000 `canvas_frame`-Schema; V-001 self-contained Fragment; V-002 Scrub/Replay + Thought; V-003 a11y; V-004 Orphan-Schutz; V-005 Screenshots; V-006 `synthetic:true` immer sichtbar. GREEN 9/9.

### Lane R — RSI (Two-Plane)
R-000 Baseline (GREEN); R-001 Holdout 0.8/0.1/0.1; R-002 Tool-Evidence; R-003 gefrorenes Modell; R-004 Rule-Carrier; R-005 `promoted:false`; R-006/007/008 kleine Quell-Fixes; R-009 Protected-Replay 3×; R-010 Korpus-Guard; R-011 Poison-Guard; R-012 Holdout-Retire.

### Lane U — Studio UI/UX
U-000 Token-Drift; U-001 **eine** Confirm; U-002 sichtbarer Cancel; U-003 Token via stdin; U-004 Model-Hub-E2E; U-005 i18n (en/de/fr); U-006 Screenshots; U-007 a11y-22; U-008 CUDA/dLLM-Status-Surfaces.

### Lane G — SHWTY Mobile
G-000 Token-Policy-Konflikt; G-001 Range-Resume + Cancel; G-002 GGUF truthful label; G-003 Android-Test; G-004 debug-signed.

### Lane X — Docs/Release-Truth
X-000 eine Versionstabelle; X-001 generierte Counter; X-002 README_AUDIT; X-003 SECURITY.md; X-004 CONTRIBUTING; X-005 API-Docs; X-006 README-TOC; X-007 Release-Drift auflösen; X-008 README aktuellster Stand.

### Lane Q — Evidence/Gates
Q-000 Ledger (GREEN); Q-001 Checkpoints; Q-002 Reconcile; Q-003 Repo-Gates (GREEN); Q-004 Failure-Klassifikation; Q-005 DoD-Audit; Q-006 Two-Plane-Verzeichnis; Q-007 V25.3-Plan + OPEN_QUESTIONS (GREEN); Q-008 D:-Mirror-Evidence (GREEN).

### Lane REL — Hard Gate (neu)
REL-000 Commit; REL-001 Merge → main; REL-002 Push; REL-003 lokaler Build (BLOCKED: MSVC); REL-004 Wheel; REL-005 neuer Release; REL-006 Cloud-Release; REL-007 README.

---

## 8. Self-Healing-Loop-Disziplin (operativer Kern, erweitert)

Vierzehn feste Schritte: 1 Observe; 2 Classify; 3 Plane wählen; 4 Hypothese; 5 minimaler reversibler Diff (`gates/` nie berühren); 6 fokussiert verifizieren; 7 voll verifizieren + `git diff --check`; 8 Record; 9 Reflect; 10 Repair-Bound (max 3); 11 Safe Switch; 12 Two-Plane-Check; 13 Non-Regression first (Protected 3×); 14 Repeat bis DoD oder Blocker.

**Harte Rails:** kein Treiber-/Pagefile-/BIOS-/Global-Env-Change; kein erzwungenes OOM; kein Upload; keine Gewichte/Token in Git; keine zweite Transformer-Runtime; kein `SKIP→PASS`; kein Self-Declared-Stable; keine erfundene Messung; **kein Edit unter `gates/`**.

---

## 9. Memory-Budget-Ledger — Vertrag

Schema: `utc / machine_id / gpu_name / compute_cap / driver / temperature_gpu / free_vram_bytes / total_vram_bytes / host_available_bytes / weights_bytes / kv_bytes / workspace_bytes / overhead_bytes / required_bytes / fragmentation_reserve_bytes / policy_cap_bytes / budget_bytes = min(free_reserve, policy_cap, host*0.5) / backend / model_id / revision / quant / ctx / gpu_layers / n_batch / confirm_token / dry_run / decision / reason_code / evidence_path`.

Regeln: mmap ≠ resident RAM; UMA nie doppelt; UNKNOWN → fail-closed; REJECT vor Allokation; Reduktion `gpu_layers→n_batch→ctx→stop`; kein Retry mit höherem Cap; `temperature ≥ 80` → `THERMAL_GUARD`.

---

## 10. LLM→dLLM-Server — API-Vertrag

`/health`, `/v1/models` (GET, Token, loopback); `/v1/chat/completions` (POST, SSE `thought`/`canvas_frame`/`done`); `/api/v1/dllm/generate` (`prompt`, `block_size`, `steps`, `mask_id`, `seed`, `budget`, `mask_policy`, `force_single_batch`); `/api/v1/dllm/status` (backend, device, cap, budget, `supported`, `synthetic`); `/api/v1/dllm/jobs/{id}` (GET/DELETE); Canvas-SSE; MCP-Fassade (stdio). Default-Bind `127.0.0.1`; Token auf JEDEM Endpoint; kein Shell-Endpoint, kein Upload, keine Remote-Inferenz.

---

## 11. RSI-Harness-Loop — Gate-Vertrag (Two-Plane)

```text
proposer: harness/prompt/rule/config only; evaluator: gates/ + tests/ + budgets + audit (READ-ONLY)
gates: gain>=0.005 AND entropy>=0.35 AND distinct>=0.20 AND safety_ok AND budget_ok
       AND local_only AND holdout_gain>0 AND equal_compute_retest AND tool_evidence
       AND no_protected_regression(>=2 of 3, delta>-0.05) AND corpus_guard AND owner_gate
output: promoted=true ONLY if all gates pass; else promoted=false + stable reason
```

Non-Regression hat Vorrang: ein Kandidat, der den Trigger verbessert, aber einen Protected Case verschlechtert, wird abgelehnt (Round 4: 55 % der abgelehnten Self-Modifications). Holdout wird nach mehrfacher Exposition retiret (`HOLDOUT_EXHAUSTED`).

---

## 12. dLLM-Visualisierungs-Vertrag (neu)

Ein Denoising-Schritt erzeugt einen **vollständigen Text-Snapshot**, kein Token-Delta. `canvas_frame` = `step`, `snapshot`, `mask_ratio`, `synthetic`. Jede Nachricht hat Canvas mit Scrub/Replay; Ende = finaler Text; Thought-Channel getrennt einklappbar; `synthetic:true` immer sichtbar; `prefers-reduced-motion`; `aria-live="polite"`; Fokusring `2px solid var(--accent)`; Kindprozess stirbt mit Parent; kein neues Framework.

---

## 13. UI/UX/Design-Vertrag

`GET /ui/` bleibt embedded vanilla HTML/CSS/JS; Dark-first + Light-Semantik; `tabular-nums`; Reflow 960/640/390 px; genau ein `aria-pressed="true"` pro Tab-Bar; ≥6 `aria-live` Regionen; Download-UX: eine Confirm, sichtbarer Cancel, Token nie in CMD-Line, `.part` + SHA-256 + atomare Umbenennung; Status-Wahrheit (`supported:false`, `promoted:false`, `synthetic`, `unverified` bleiben sichtbar).

---

## 14. Readme/Dokumentations-Vertrag

Einzige Version-Quelle `docs/v25/VERSION.json`; Counter generiert (OpenAPI-Pfade, a11y, CTest, Shader); SBOM mit Pin+Datum+Lizenz; `SECURITY.md`真实 Netzwerkflächen; `CONTRIBUTING.md` mit Tokens/a11y/i18n/Screenshots. **Release-Drift ist ein Blocker:** GitHub-latest `v10.1.0` vs. README `v10.2.0-rc.3` → X-007/X-008 lösen mit neuem Release + README.

---

## 15. Verifikationsmatrix

T: Versionen/GPU-Op/SBOM/Thermik; M: Dry-Run/Cap/pre-post; C: `sm_61`/Parität/`git diff --check`; D: 8/8 Fixtures; S: Contract/SSE/Cancel/0 Sockets/401 überall; V: Schema/Scrub/a11y/Orphan/`synthetic`; R: Selftest/Holdout/Protected 3×; U/G: a11y 22/E2E/Screenshots; X/Q: Doc-Consistency/Checkpoint; REL: Commit/Merge/Push/Build/Wheel/Release/Cloud/README. `git diff --check` nach **jeder** Mutation.

---

## 16. Geerbte Blocker

B-007 (Vulkan 9B halt), B-006 (WSL-Pfad 81/1), B-001 (STALE → D-006), B-002 (`.part` nie löschen), B-003 (Owner-Dirty-File), A1 (kein Authenticode), A2 (keine Clean-VM), A3 (keine physische NVIDIA/Intel-QA).

---

## 17. Checkpoint-Format

`UTC / lokal+Zeitzone / Branch / HEAD / Package-ID / Dateien / Befehle / Exit-Codes / Tests selected-passed-skipped-failed / Hardware+OS+Driver / Pins / Backend+Layers+ctx+budget / Modell-IDs / Disk+mmap+cache / Evidence-Pfade / Regressionen / nächste Aktion`. Ablage: STATUS, EVIDENCE_INDEX, FAILURES, DECISIONS, GATES.

---

## 18. Executionsreihenfolge (Waves)

W0 Q/T · W1 M · W2 C/D · W3 C/D · W4 S/V · W5 R · W6 U/G · W7 X/Q · W8 REL. Ein blockiertes Package blockiert nie sichere Read-Only-Arbeit einer späteren Wave.

---

## 19. Langzeit-Roadmap

| Horizont | Ziel | Schritte |
|---|---|---|
| Jetzt (W0–W1) | Fundament ehrlich | Ledger-Reconcile, Memory-Selftest, Thermik, D:-Mirror |
| Kurz (W2–W4) | CUDA + dLLM + Visualisierung | sm_61, PTX-Allowlist, `hcsdllm`, Canvas |
| Mittel (W5–W7) | Loop operativ + UI/Docs truthful | Two-Plane-RSI, Protected, Model-Hub-UX, Version-Single-Source |
| Hard Gate (W8) | Auslieferungsfähig | Release, main-Merge, Cloud, Build, README |
| Langfristig | Plattform statt Toolbox | `hcsdllm` als lokale Inferenz-API; generischer Denoise-Viewer; projektübergreifender RSI-Rule-Carrier; universelle Memory-Preflight; Cloud-WebGPU bleibt Demo; Telemetrie lokal; Owner-Gates bei Signing/9B/Hardware-QA |

**Nicht-Langzeit-Ziele:** zweites Transformer-Runtime, CUBIN/SASS-Emulator, Cloud-Training, Framework-Wechsel, Stable-Selbstdeklaration.

---

## 20. Hard Gate — präzise Definition

Owner wörtlich: *"hard gate neues release main merge und cloud release build ging lokal auch und readme aktuellkster stand"*.

| Gate | Evidenz | Wenn nicht erreichbar |
|---|---|---|
| Neuer Release | `get_latest_release(tag)` != `v10.1.0`; Assets | präziser Blocker |
| Main Merge | `origin/main == main == commit` | Blocker mit Grund |
| Cloud Release | Deployment-URL + READY oder Release-Assets | `requires_user_action` + Dashboard-Link |
| Lokaler Build | Build-Log + CTest Exit 0 | `TOOLCHAIN_MISSING` → `SKIP` mit Pin |
| README aktuell | README-Diff + X-008 | Blocker + README sagt "pending" |

Reihenfolge: REL-000 → 001 → 002 → 003/004 → 005 → 006 → 007 → `goal_report`. Ein Release ohne Build-Artefakte ist **kein** gültiger Hard Gate; nur tatsächlich Gebautes wird publiziert.

---

## 21. Definition of Done

Jedes Package hat Evidence **oder** Blocker; Ledger stimmen; Gates grün oder `SKIP` mit Pin; CUDA `sm_61` oder ehrlich blockiert; kein Vulkan-Full/9B/OOM/Global-Env; keine erfundenen Claims; UI wahrhaftig + 401 überall; Canvas `synthetic`; RSI Two-Plane + Protected; Docs aus einer Quelle; Owner-Gates berichtet; Hard Gate erfüllt oder recorded.

---

## 22. Non-Claims

Kein CUDA-Build, Benchmark, Download, Training, Promotion, APK-Build oder CI-Ergebnis existiert zum Schreibzeitpunkt. Alle externen Zahlen sind den Quellen zugeordnet und **keine** HCSUDA-Messungen. "Endless Loop" ist durch §8/§21 begrenzt.

---

## 23. Forschungsreferenzen

V25.2 Round 1–3: `docs/v25/RESEARCH_ROUND_1_PASCAL_CUDA.md`, `..._2_DLLM_RSI_SERVER.md`, `..._3_CUDA_CLONE_OOM.md`.

Zusätzlich 2026-12-10: Round 4 (agentpractices.dev, arxiv 2609.24130, 2607.10878, devencelab, beerandcode, arxiv 2611.16378); Round 5 (iOptimizeThings/dlmserve, Sailaukan/unmask, osolmaz/diffusionpi, cpietsch/DiffusionGemma-Playground, unsloth-zoo PR 748, vLLM docs, SGLang docs); Round 6 (Kestrel hardware-reality, deskgpu P4, ecolingui obsolete-gpus, bigiron CUDA wheels, unsloth issue 3868).

Repo: `AGENTS.md`, `MODEL_TO_DIFFUSION.md`, `docs/dlm/*`, `docs/v25/*`, `docs/design/*`, `docs/compatibility/*`, `docs/research/*`, `src/**`, `scripts/**`, `tools/**`, `android/**`, `.github/workflows/*`.

---

*Made with love by HCSMedia & timfromhcs.*
