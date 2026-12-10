# Masterplan — HCSUDA v13 (Agentic · Mobile · Studio · Server · Train · Convert · HF everywhere)

> **Status:** proposed → active with `goal v13`. Created 2026-12-10.
> **Owner:** HCSMedia & `timfromhcs`. Working copy `D:\HCSUDA` (C: backup).
> **Predecessor:** `v12.0.0` stable (release + cloud + echte Benchmarks, `docs/v12/MASTERPLAN_V12_STABLE.md`).
> **Owner request (verbatim essence):** model train dQwen; Mobile app; Studio EXE; Server; Hugging Face Integration überall, alle Versionen; GGUF/ONNX convert; diffusion train/finetune; agentic für Mobile und Desktop mit Websearch/Browser/Files/Google Drive/GitHub/HF/Termux/MCP/Skills; lokaler Coding-Agent, trained hier → da drauf; Converter HF→Mobile GGUF→ONNX→umtrain; LLM→diffusion RSI + Agent + LoRA train; auto-download everything; GUI in Studio besser als KiloCode, Design wie OpenCode; schöne eigene embedded Icons, Signatur, Beschreibung; Mobile-Overhaul wie ChatGPT mobil nur besser; alle Addons.
> **Authority:** Owner → `AGENTS.md` (16 rules) → `MODEL_TO_DIFFUSION.md` → dieser Plan → `docs/v12/*`.
> **Hard rule:** `SKIP` ≠ `PASS`. Kein Training, Download, Deploy oder Signing ohne sichtbare Owner-Freigabe. Keine abliterated Modelle laden/deployen. Kein CUDA-13 auf Pascal, kein bf16/FP8-Hardware-Claim.

---

## 0. Ausgangslage

- v12.0.0 stable: MSVC 14/14 + 15/15, echte Benchmarks (CPU wall clock, P400 `gpu_timestamp`), Cloud READY, Release-Assets, README aktuell.
- Echte Hardware: Tesla P4 8 GiB cc 6.1 (TCC, torch cu126 FP32-Parität), Quadro P400 2 GiB WDDM, Ryzen 7735HS/680M Referenz.
- Bestehende Bausteine: `hcsdllm` (OpenAI-kompatibel, scoped tokens, canvas), `hcsbridge-rest`/MCP, Studio (embedded UI), SHWTY Mobile (debug-signed APK), `hcs_mem_budget`, RSI-Harness, `hcsuda-ptx`/`hcsuda-trans`, HF-Catalog/Install/Convert-Skripte.
- Offene Owner-Gates: A1 Signing (SignPath), A2 Clean-VM, A3 physische QA, Modell-Downloads, 9B-/DLM-Promotions.

---

## 1. Forschung (3 Runden 2026-12-10) — Erkenntnisse

### Runde 1 — dQwen / Diffusion-Train / GGUF↔ONNX

| Quelle | Erkenntnis | Entscheidung |
|---|---|---|
| Unsloth `fine-tune-diffusion-models-with-lora` / Qwen-Image-2.1 | Image-LoRA: 10–50 Bilder, Triggerwort in jedem Caption, 500 Schritte/rank16/lr1e-4/768px; **nf4 6,5 GiB Loop, aber Caption-Encoding peak ~17,6 GiB**; Qwen-Image-2.1 ~20 GiB nötig; distilled Modelle sind keine Trainingsbasis; `--resolution` Vielfaches von 32; RGBA-VAE | auf P4 (8 GiB) **kein** Qwen-Image-2.1-LoRA-Training; nur leichtgewichtige Z-Image-/FLUX-klein-4B-Forschung nach Freigabe; Training braucht größere GPU → eigener Owner-Gate |
| HF diffusers `train_dreambooth_lora_qwenimage21.py` | accelerate + PEFT ≥0.14, rank/alpha-Skalierung, Hub-Push möglich, `hf auth login` | HF-Integration v13: Login/Token via stdin/Env, nie in CMD-Line/Repo; Push nur nach Owner-Approve |
| ComfyUI-GGUF-Next 0.2 | GGUF-Loader, 35 Storage-Types, `mmap_policy`, `lora_mode`, `GGUF Inspect`, bit-genau zu 0.1.3; LoRA-Verlust bei Quantisierung → `precise_dequant`/`lora_vram_reserve` | Converter muss `mmap_policy`, `dequant_dtype`, `lora_mode` als Manifest-Felder führen; kein "ein GGUF für alles" |
| MNN / ondevice-imagen | ONNX-Export `optimum-cli`, fp16-Cast, MNNConvert `--transformerFuse`, LoRA muss **vor** Export in Base gefusen werden (Mobile akzeptiert keinen Runtime-LoRA-Hotswap) | Mobile-Pfad: HF → LoRA-Fuse → ONNX → fp16 → ORT Mobile/NNAPI;每一步 Evidence |

### Runde 2 — Agentic Mobile

| Quelle | Erkenntnis | Entscheidung |
|---|---|---|
| Aether / Locus / ForgeMind / DroidAgent / HMXHARNESS | Kotlin+Compose, echter Shell (Shizuku/Termux), Workspace/SAF, Tool-Cards mit Approval, `/goal`-Loop, Resume, Subagents, Search providers, Browser den man zusehen kann, MCP stdio+HTTP, Skills/Plugins, Byok/Keyless, encrypted Key-Store, `Allow/Ask/Deny` pro Tool | SHWTY Mobile v13 übernimmt **diese Muster**: Chat/Code-Tabs, Tool-Karten, Approval-Sheet, `AGENTS.md`-Regeln im Prompt, Goal/Resume, Termux-Shell, Browser, MCP, Skill-Lader, verschlüsselte Tokens, keine Telemetrie |
| pocket-agent | on-device GGUF-Katalog mit Fit-Rating, resumable Downloads, HF-Suche, Prompt-Cache | Mobile-Modell-Download nur mit Consent, Fit-Rating via `hcs_mem_budget`-Schema |
| DroidAgent | Streamable HTTP MCP 2025-03-26, `Mcp-Session-Id`, Tool-Namen `mcp_<server>_<tool>` | MCP-Client in Mobile und Desktop mit identischem Namensschema |

### Runde 3 — Desktop-GUI / Signing / Auto-Update

| Quelle | Erkenntnis | Entscheidung |
|---|---|---|
| opencode Desktop (`IconName`-Typ) / Kilo Desktop (Tauri, WebView2, MSI+NSIS, Deep-Links, Tray, Auto-Update, Sign-Script) | Studio v13 bekommt **embedded Icon-Set** (ein Icon-Library-Typ, `currentColor`, `aria-label`), Deep-Link `hcsuda://`, Tray, Auto-Update mit Signaturprüfung, MSI+NSIS | GUI-Overhaul: dunkles Developer-Instrument, eine Akzentfarbe, tabular-nums, 3-Layer-Tokens, keine externen Assets |
| DESIGN.md (eHub) / recast / Pier-X | "dense, calm, native-feeling", ein Accent, semantische Farben nur für Zustände, lucide-artige Icons, 4px-Grid, Kontrast statt Schatten, `prefers-reduced-motion` | Studio-Design-System `docs/v13/DESIGN.md` mit exakten Token-Werten, Komponenten-Regeln, Screenshots als Gate |
| SignPath (aus v12 Runde 1) | kostenlose OV-Authenticode für OSS, Approval pro Release, test-certificate never ships | A1 bleibt: v13 bereitet Workflow vor, Production-Signatur erst nach Owner-Approval |

---

## 2. Zielbild

| Ebene | v13-Ziel |
|---|---|
| **Train** | dQwen-/Diffusion-LoRA-Pipeline als **Plan + Fixture + CLI-Skeleton** (kein echtes Training ohne GPU-Freigabe); LoRA-Fuse→ONNX→GGUF-Converter-Matrix |
| **Mobile** | SHWTY Mobile Overhaul: ChatGPT-artiger Chat + Code-Tab, Tool-Karten, Approvals, Goal/Resume, Termux-Shell, Browser, MCP, Skills, HF/GitHub/Drive-Connectors, eigene Icons, embedded Modelle |
| **Studio EXE** | Native Desktop mit eigenem Icon-Set, Deep-Link, Tray, Auto-Update, besser als KiloCode in Look & Feel, Design wie OpenCode |
| **Server** | `hcsbridge-rest` + `hcsdllm` als einheitlicher Server mit Admission, Rollen, Canvas, HF-Catalog, Converter-Jobs |
| **HF everywhere** | Ein HF-Client (Suche/Version/Revision/SHA/Lizenz/Download/Upload) in CLI, Server, Studio, Mobile; Token via stdin/KeyStore |
| **RSI/Agent** | LLM→dLLM RSI + Agent loop in Desktop **und** Mobile, gleicher Two-Plane-Gate, gleicher Rule-Carrier |
| **Auto-Install** | Installer lädt Toolchain/Modelle nur mit Consent, resumable, SHA-256, `.part`, Abbruch sichtbar |
| **Signing** | SignPath vorbereitet; unsigniert transparent mit SHA256 + Warnung |

---

## 3. Architektur (vereinfacht)

```
HF Hub / Drive / GitHub / Web / Files / Termux / MCP / Skills
                    │  (Connectors, alle mit Allow/Ask/Deny)
        ┌───────────┼────────────┐
        ▼           ▼            ▼
   SHWTY Mobile   Studio EXE   hcsbridge-rest + hcsdllm (Server)
        │           │            │
        └─── gemeinsamer Agent-Core (Goal, Resume, Two-Plane-RSI, Budget, Tools)
                    │
        Train/Convert Core: HF → LoRA-fuse → ONNX → GGUF → Mobile/Desktop
                    │
        Vulkan/CPU/CUDA Runtime (v12 Evidence, keine Fake-Claims)
```

---

## 4. Waves, Touched Surfaces, Gates (Self-Healing-konform)

| Wave | Ziel | Risk | Gate |
|---|---|---|---|
| W0 | Plan + DESIGN.md + Loop-Dateien | not applicable | Dateien + `git diff --check` |
| W1 | HF-Client-Spezifikation + Token-Regeln (stdin/KeyStore) | seam | Contract-Test, kein Token in argv |
| W2 | Converter-Manifest (HF→LoRA-fuse→ONNX→GGUF→MNN/ORT) + Negative-Fixtures | seam | `hcs_convert.py --selftest`, schema-validiertes JSON |
| W3 | dQwen/Diffusion-Train-Skeleton + RSI-LoRA-Plan (Fixture, kein echtes Train) | shared/core | Selftest + ADR, `TRAIN_BLOCKED` ohne GPU |
| W4 | Agent-Core: Goal/Resume/Two-Plane/Allow-Ask-Deny, Connector-Registry | shared/core | RSI selftest + Tool-Policy-Tests |
| W5 | Server: HF-/Converter-Jobs, scoped Rollen, Canvas, Loopback-only | seam | 20/20 dLLM + REST C++ Tests |
| W6 | Mobile Overhaul: Chat/Code, Tool-Karten, Termux, Browser, MCP, Skills, Icons | seam/shared | `shwty_selftest`/Instrumentation or `MOBILE_BLOCKED` |
| W7 | Studio EXE: Design-System, Icon-Set, Deep-Link, Tray, Auto-Update | seam/shared | UI-CTest + Screenshots + `DESIGN_AUDIT` |
| W8 | Auto-Install + SHA256 + Consent-Flow + SignPath-Vorbereitung | seam | Installer-Test + `A1_OPEN` oder Signatur |
| W9 | Version 13.0.0 + Final Review + Release + Cloud + README | shared/core | §6 Hard Gate |

Max 3 Repairs pro Task, dann Blocker in `docs/v13/FAILURES.md`; `gates/` read-only für Proposer.

---

## 5. Self-Healing-Loop (aus v12 übernommen, verbindlich)

CAPTURE → FALSIFY (Gate vor Fix rot sehen) → CLASSIFY (ID + Risk Class) → HYPOTHESIS (ein Satz vor Edit) → MINIMAL (ein Work Item) → VERIFY (exakter Befehl, leere Selektion = Fehler) → RECORD (Exit-Code + Evidence) → REFLECT → REPLAY (Holdout, regressionCount=0) → REVIEW (vor Tag/Publish) → REPEAT. Durable State: `PLAN.md`, `FINDINGS.md`, `PROGRESS.md`, `CHECKPOINT.md`, `CONTRACT.md`.

---

## 6. Hard Gate v13.0.0

| Gate | Check (Exit 0) | Bei Fail |
|---|---|---|
| Version | `DOC_CONSISTENCY_PASS version=13.0.0`, `VERSION_MANIFEST_PASS` | Blocker |
| Build | MSVC CPU + Release CTest 100 %, Installer + Wheel | `BUILD_BLOCKED` mit Pin |
| Converter | `hcs_convert.py --selftest` green, Manifest-Schema, Negativ-Fixtures | `CONVERT_BLOCKED` |
| Agent/Rsi | Two-Plane, Holdout, 0 Regressionen, Tool-Approval-Tests | `RSI_GATE_REFUSED` |
| Mobile/Studio | UI-Selftests + Screenshots + Design-Audit oder `MOBILE_BLOCKED`/`DESIGN_BLOCKED` mit Grund | Blocker |
| Signing | `Get-AuthenticodeSignature` Valid oder `A1_OPEN` + SHA256 + Warnung | nie Fake |
| Release | `v13.0.0` stable, Assets + SHA256SUMS | Blocker |
| Cloud | Vercel READY, Release-Commit | `requires_user_action` |
| README | `v13.0.0`, Counter, Blocker | Doc-Gate |

Reihenfolge: lokal → Review → Tag → Push → Cloud → README → Report.

---

## 7. DoD

- [ ] Jede Wave hat PASS-Evidence oder präzisen Blocker.
- [ ] Kein Modell-Download/Training ohne sichtbare Freigabe; keine abliterated Modelle.
- [ ] HF-Token nie in Repo/argv/URL; Mobile im Keystore, Desktop via stdin/Env.
- [ ] Converter beweist LoRA-Fuse/ONNX/GGUF/Manifest mit Fixtures.
- [ ] Agent-Core in Mobile und Desktop nutzt denselben Two-Plane-Gate.
- [ ] Studio-Design-System + eigene Icons + Screenshots dokumentiert.
- [ ] SignPath-Entscheidung transparent; keine Fake-Signatur.
- [ ] v13.0.0 stable + Cloud + README.

---

## 8. Non-Goals / Owner-Gates

Kein 9B-Training ohne Freigabe; kein Qwen-Image-2.1-LoRA auf P4 (20 GiB nötig); keine echte Bild-/Video-Generierung ohne Modell-Download; keine abliterated Modelle; kein Google-Drive-Zugriff ohne OAuth; kein echtes physisches Gerät (A3); Clean-VM (A2); Produktions-Signatur (A1) erst nach Approval.

---

*Made with love by HCSMedia & timfromhcs.*
