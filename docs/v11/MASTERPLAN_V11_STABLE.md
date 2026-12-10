# Masterplan — HCSUDA v11 STABLE (main release · cloud · localer Hard Gate)

> **Status:** proposed → active with `goal v11`. Created 2026-12-10.
> **Owner:** HCSMedia & `timfromhcs`. Working copy `D:\HCSUDA` (C: = Backup).
> **Predecessor:** V25.3 (`docs/v25/MASTERPLAN_SELF_HEALING_LOOP_V25_3.md`) and supplemental release `v10.2.0-rc.3-v25.3`.
> **Goal:** vom aktuellen RC-Stand zu einem **ehrlichen v11-STABLE**: Version `11.0.0`, Release auf `main`, Cloud-Deploy READY, lokaler Build mit Evidence, README auf aktuellem Stand. Kein Self-Declared-Stable ohne harte Gates.
> **Authority:** Owner-Auftrag 2026-12-10 → `AGENTS.md` → `MODEL_TO_DIFFUSION.md` → dieser Plan → V25.2/V25.3 Evidence → `docs/dlm/*` → historische Pläne als Material.
> **Loop:** bounded-until-DoD; max. 3 materially verschiedene Repairs pro Failure; Two-Plane-Admission (Proposer ≠ Evaluator) aus V25.3 bleibt in Kraft; `SKIP` ist nie `PASS`.

---

## 0. Warum v11 — Ausgangslage

| Fakt | Evidenz |
|---|---|
| Aktueller Release-Stand | `v10.2.0-rc.3-v25.3` (Prerelease, 3 Assets), GitHub-latest weiterhin `v10.1.0` (stable) |
| main-Stand | `6f296fa17b20bcd7fd52729f7b4b00274ca0da40` (V25.3 + Portabilität + README) |
| Cloud | `dpl_GJ6qniJocrcy7GdScTDgRCFwkSjq`, READY, `hcsuda-webgpu-demo.vercel.app` |
| Lokal | MinGW 16.2.0 + CMake 4.4.4 user-scope; CPU-only Build, CTest 13/14; MSVC-Installer/-Target weiter admin-gate |
| Produktiv-Backends | CPU (vanilla), Vulkan (SDK nicht installiert), CUDA (Toolkit nicht installiert) |
| Blocker | A1 unsigned, A2 keine Clean-VM, A3 keine physische NVIDIA/Intel-QA, B-007 Vulkan-9B halt, B-006 WSL-Pfad, DLM-019/020/023 pending |

v11 STABLE bedeutet **nicht**: alle Blocker gelöst oder 9B trainiert. Es bedeutet: eine Version, deren Gates gemessen, deren Grenzen dokumentiert und deren Artefakte tatsächlich gebaut und veröffentlicht sind.

---

## 1. Drei Websearch-Runden 2026-12-10 — Ergebnisse und Konsequenzen

### Round 1 — offene Fragen / Themen des Backends

| Quelle | Kernbefund | Konsequenz für v11 |
|---|---|---|
| `zolotukhin.ai/zinc/docs/zinc-rt-design/` (2026-06-14) | Vulkan-Submission-Tax ~33 µs pro `vkQueueSubmit`+Fence; 1500 Shader-Dispatches / ~49 Waits pro Token; ZINC_RT als opt-in Runtime, M1 host-assisted ~80 tok/s vs Vulkan 115 tok/s; multitenant Batching ohne Executor; offene Fragen: T1/T2稳态, Q4_K-Dequant, MoE-Dispatch, IR-C-ABI, Chunk-Cap 8192, TurboQuant, Metal-Flag, Host-Shortcuts | **Kein Runtime-Wechsel in v11.** HCSUDA behält Vulkan als Produktionspfad; HCSIR→GLSL→SPIR-V bleibt unterstützte Route. `submission_tax`, `persistent_kernel`, `continuous_batching`, `ir_abi`, `chunk_cap`, `turboquant` als **benannte v12+-Forschungs-gates** in §9 aufnehmen. Host-Shortcuts nur mit environ-label messen. |
| `zolotukhin.ai/blog/2026-05-12-the-runtime-below-vulkan...` | "Boring proof points first": Queue existiert, Packet sichtbar, Doorbell, Fence, No-op-Submission, Copy, Dispatch, Kernel, Token, Graph | Gate-Reihenfolge in §6 folgt exakt dieser Leiter; kein Schritt ohne Evidence übersprungen. |
| `zolotukhin.ai/blog/2026-05-18-inside-the-decision...` | 117 tok/s = 31 % DRAM-Bandbreite; Rocm/HIP Peer, Vulkan production, eigene Runtime Experiment; Logit-Diff zwischen Backends als IR-Validierung | Cross-Backend-Logit-Parität wird v11-Gate (CPU↔Vulkan↔CUDA, gleiche Fixtures), nicht Speed-Vergleich. |
| `blog.ecitis.org/portable-inference-backends/` (2026-10-21) | Checkpoint-, Graph-, Kernel-, Performance-Portabilität sind **getrennte** Contracts; Manifest mit Tool-Revision, Quant, Tokenizer, Hashes; erfolgreicher Load ≠ gleiche outputs | v11-Manifest-Schema in §5; jeder Backend-Wechsel braucht separates Evidence-Artefakt. |
| `github.com/.../odysseus/issues/4997` + `koboldcpp#1799` | Windows landet oft bei CPU-only `llama-cpp-python`, obwohl GPU/Vulkan vorhanden; keine `ggml-vulkan.dll` | v11-Doctor muss Backend-Realität prüfen (`--list-devices`, DLL/Backend-Sichtbarkeit), nicht nur GPU-Vorhandensein. |
| `ollie.academy` Spectral Compute | CUDA→HIP/HIPIFY Source-Translation scheitert an Inline-PTX u. a. Konstrukten | HCSUDA-Clone bleibt source-level mit fail-closed Diagnose, nie "compile everywhere"-Claim. |

### Round 2 — Backend-Architektur / Serving

| Quelle | Kernbefund | Konsequenz für v11 |
|---|---|---|
| `kapsl.net/docs/engine` | Ein Prozess, zwei Front-Doors (HTTP + IPC), gemeinsame Replica-Pool/Scheduler/Backend | `hcsdllm` und `hcsbridge-rest` teilen einen Admission-Pfad; kein zweiter Scheduler. |
| `LaserLloyd/StudioForge` v2.4.0 | OpenAI-kompatibel vor llama.cpp, On-Demand-Load, VRAM-Planner mit KV-Leiter, GPU-Leases, Scoped Keys (`read/inference/admin`), Audit, 39 MCP-Tools, Watchdog-Prozess getrennt, dryRun-Load | Muster für v11-Server: `plan`/`dryRun` vor Load, Rollen statt单一 Token, Watchdog/Orphan-Schutz, **aber** kein CPU-Spill ohne Offenlegung. |
| `vstep1/local-model-gateway` | SQLite-Queue, Priorität/FIFO, Runtime-Residency, Stop-Cancel, Lazy-MCP-Broker, `/.well-known` Manifest, verweigert unmanaged loopback Upstreams | v11-Job-Queue bekommt `plan → admit → resident → cancel` und Discovery-Manifest; lokale Upstreams nur registriert. |
| `github.com/timfromhcs/HCSInfer` (eigenes Ökosystem) | `1.1.0-rc.2`, stable blocked durch **CVE-2026-133710** in gepinnter llama.cpp-Revision; One-Machine/One-GPU; 0 Vulkan-Kernel promoted; MCP Streamable HTTP nicht implementiert; WebGPU/WebGPU-Inference NOT RUN; Vercel deploy owner-gated | **Wichtigster v11-Blocker:** CVE-Prüfung und Pin-Update vor stable. Keine Stable-Erklärung mit bekannter High-Severity-CVE. WebGPU-Demo bleibt Demo. |
| `llama.cpp v1.0.0` (2026-11-13) | Deprecated API entfernt; OCP FP8-KV, MoE-CPU-Cache, externe PLE-Shards; `llama-server` gegen SSRF/CORS/DNS-Rebinding gehärtet; MCP-Tool-Cancel; `/v1/audio/speech`; Vulkan-Prefill-FlashAttention | Pin-Review: b13099 → v1.0.0 Linie evaluieren; Security-Hardening übernehmen; FP8-KV **nicht** auf Pascal (FP32-Regel). |
| llama-server MCP docs / yaw.sh | MCP-Server stdio-only, child mit gleichen Privilegien,experimental, CORS auf localhost; Auth läuft über User-Umgebung | `hcsdllm` MCP-Fassade bleibt stdio + allowlist, keine Remote-MCP, keine Rechteausweitung. |
| `yaw.sh/mcp-in-production` | stdio-MCP erbt User-Credentials — korrektes Modell, aber Sandbox nötig | Job-Runner mit process group kill und kein Token in argv (aus V25.3) bestätigt. |

### Round 3 — installierbare Komponenten

| Komponente | Installationspfad (belegt) | v11-Einsatz |
|---|---|---|
| `llama.cpp` | `winget install llama.cpp` (Vulkan-Build, ~39 MB, auto-update); alternativ Release-ZIPs `win-cpu-x64`, `win-vulkan-x64`, `win-cuda-12.4-x64` + `cudart-llama-bin-win-cuda-12.4-x64.zip` (~376+391 MB), `win-cuda-13.5-x64` (Driver ≥580, kein Pascal) | **Round 3 Entscheidung:** für Tesla P4 (sm_61) nur CUDA-12.4-Linie oder Vulkan; niemals CUDA-13.5. Winget-Vulkan-Build als schneller Realitätscheck. |
| CUDA Toolkit 12.9 | `developer.nvidia.com/cuda-downloads`; `nvcc --version`; Windows 11 24H2, MSVC 193x; pip-Wheels `nvidia-pyindex` + `nvidia-cuda-runtime-cu12` für Runtime-only | nur user-visible, mit Admin-Pin; kein Global-Env-Write;错位 mit V25.3-Pin auflösen. |
| MSVC BuildTools | `winget install Microsoft.VisualStudio.2022.BuildTools --override "--add Microsoft.VisualStudio.Workload.VCTools --includeRecommended --quiet --wait"` (benötigt Admin — unser Exit 1602) | bleibt Owner-Gate; MinGW-Pfad bis dahin Primary für lokale Evidence. |
| Vulkan SDK | `winget install KhronosGroup.VulkanSDK`; `vulkaninfo --summary` | schaltet Vulkan-Backend im lokalen Build frei; B-007 bleibt trotzdem halt. |
| CMake/Ninja/Git | `winget install Kitware.CMake`, `Ninja-build.Ninja`, `Git.Git` | CMake 4.4.4 bereits installiert; Ninja optional. |
| Python | 3.11/3.12 empfohlen; `setuptools<82` bei torch-Konflikten | `.venv-cuda-pascal` = 3.11.9 bleibt Pin; kein 3.14 für torch. |
| MSYS2/MinGW | `winget install MSYS2.MSYS2 --scope user`; pacman `mingw-w64-x86_64-toolchain`, `mingw-w64-x86_64-make` | bereits installiert, lokaler Build-Pfad von v25.3. |
| conda-forge / pixi | `conda install -c conda-forge llama.cpp`, `pixi global install llama.cpp` | alternative Backend-Installation, falls winget/ZIP nicht greift. |

**Netto-Erkenntnis:** Der kürzeste ehrliche Weg zu v11-stable führt über (1) CVE/Pin-Audit, (2) echte Backend-Erkennung mit winget-llama.cpp, (3) Undefinierte Versionstreiber auflösen, (4) Release-Build + Cloud + README. Ein eigener GPU-Runtime-Wechsel (ZINC_RT-artig) ist v12+.

---

## 2. v11-Zielbild und Non-Goals

**Ziel:** `v11.0.0` als **stable** GitHub-Release mit `main`-Commit, Cloud-Deploy READY, lokalem Build-Log und README auf aktuellem Stand; alle Claims durch Dateien unter `docs/v11/evidence/` gedeckt.

**Non-Goals (bewusst):** kein 9B-Training, kein Vulkan-Full-Model (B-007), kein CUDA-13/Pascal-Fake, keine neue Transformer-Runtime, kein Runtime-Wechsel auf ZINC_RT, kein Authenticode ohne Zertifikat, keine physische Hardware-QA ohne Gerät, kein "stable" bei offener High-CVE, keine erfundenen Benchmarks/Speeds/Hashes.

---

## 3. Version und Release-Identität

| Artefakt | Zielwert | Regel |
|---|---|---|
| `include/hcsuda/hcsuda_version.h` | `HCS_VERSION_STRING "11.0.0"` | Single Source |
| `docs/release/RELEASE_NOTES.md` | `^# HCSUDA 11.0.0 - release notes` | Doc-Consistency-Gate |
| `python/pyproject.toml` | `version = "11.0.0"` | Wheel `hcsuda-11.0.0-py3-none-any.whl` |
| `CMakeLists.txt` / Presets | `project(... VERSION 11.0.0)` |-counter generieren |
| Tag | `v11.0.0` | **nur** wenn alle Hard Gates grün; kein force |
| README | `v11.0.0`, Test-Counter `N/N HCS-Tests` | `check-doc-consistency.ps1` muss PASS sein |

Version-Bump ist ein **eigener Wave** (§6 W1) mit anschließendem `DOC_CONSISTENCY_PASS`; kein Tag vor diesem Gate.

---

## 4. Architektur — was in v11 stabilisiert wird

```
Owner / Gates ─► [T] toolchain ─► [V] Vulkan/CPU/CUDA reality ─► [M] memory ledger
                     │                    │                          │
                     ▼                    ▼                          ▼
             [D] DLM fixtures + parity ─► [S] hcsdllm + hcsbridge admission ─► [VIZ] canvas
                     ▲                    ▲                          ▲
                     └──── [R] Two-Plane RSI loop ───────────────────┘
                              │
                     [U/G] Studio + SHWTY Mobile
                     [X/Q] docs/version/evidence wraps all planes
```

**v11-spezifisch:** ein **einheitlicher Admission-Pfad** für `hcsbridge-rest` und `hcsdllm` (`plan → dryRun → admit → resident → cancel`), ein **Backend-Manifest** (Round 1/2), ein **CVE/Pin-Gate** vor jedem Stable-Tag.

---

## 5. Manifest- und Evidence-Schema (neu in v11)

```text
utc / local_tz / machine / os / driver / gpu_name / compute_cap
backend (cpu|vulkan|cuda) / backend_detection_command / backend_visible (bool)
runtime (llama.cpp version/build sha) / pin_source / retrieval_date / license
model_id / revision / quant / tokenizer_sha / config_sha / output_hashes
checkpoint_contract / graph_contract / kernel_contract / performance_contract  (jeseparat)
evidence_paths[] / exit_codes[] / known_limitations[]
```

Regel aus Round 1: erfolgreicher Load beweist **nur** Checkpoint-Kompatibilität; Graph-, Kernel- und Performance-Contract brauchen je eigene Evidence. Kein "ein Log beweist alles".

---

## 6. Waves und Gates

| Wave | Inhalt | Exit-Gate |
|---|---|---|
| W0 | Research + Plan (dieses Dokument) + Evidence-Index v11 | Datei existiert, Quellen verlinkt |
| W1 | CVE/Pin-Audit: `docs/v11/PIN_AUDIT.md`, llama.cpp b13099 vs v1.0.0, CVE-2026-133710 Status | Entscheidung dokumentiert; keine offene High-CVE ohne Blocker-Eintrag |
| W2 | Backend-Realität: `winget install llama.cpp`, `llama cli --list-devices`, Vulkan-DLL-Sichtbarkeit, `hcsdoctor --json` | `docs/v11/evidence/backend-*.json`; kein "GPU erkannt" ohne Backend-Visible |
| W3 | Toolchain: Vulkan SDK (user-visible/admin falls nötig), CUDA 12.9/12.4 nur mit Admin, MSVC weiter gate | `nvcc`/`vulkaninfo` Evidence oder präziser Blocker |
| W4 | Version-Bump auf `11.0.0` in allen Quellen + Counter-Regeneration | `DOC_CONSISTENCY_PASS version=11.0.0` |
| W5 | Server-Admission: `plan/dryRun` in `hcsdllm` + `hcsbridge-rest`, Rollen/Scoped-Token Konzept, Watchdog/Orphan-Test | Contract-Tests green, 401-all, 0 Orphans |
| W6 | Parität: CPU↔Vulkan↔CUDA gleiche Fixtures, Logit-Diff statt Speed-Claim | `docs/v11/evidence/parity-*.json` |
| W7 | UI/UX: Canvas in StudioSurface, Model-Hub-Confirm/Cancel, i18n, Screenshots | a11y/E2E/Screenshots green |
| W8 | Release-Build: lokaler Build (MinGW/MSVC), Wheel, SHA256SUMS, SBOM | Build-Log + CTest oder präziser SKIP |
| W9 | **Hard Gate:** Stable-Tag `v11.0.0`, main-Push, Cloud-Deploy READY, README aktuell | alle fünf Hard-Gate-Zeilen PASS |

**Repair-Bound:** drei materially verschiedene Versuche, dann Blocker in `docs/v11/FAILURES.md`; Two-Plane (Proposer kann `gates/` nicht editieren) bleibt.

---

## 7. Failure-Taxonomie (v11, erweitert)

Geerbt aus V25.3 (18 Codes) plus neu: `CVE_OPEN` (High-Severity in Pin → kein Stable), `BACKEND_PHANTOM` (GPU sichtbar, Backend nicht geladen), `VULKAN_SUBMISSION_TAX` (Submit/Fence dominate), `PIN_DRIFT` (Versionen auseinander), `CONTRACT_CONFLATION` (Load ≠ Parität ≠ Speed als ein Beweis ausgegeben).

---

## 8. Hard Gate v11 — exakt

| Gate | Messbare Evidenz | Bei Nichterfüllung |
|---|---|---|
| **Stable-Tag `v11.0.0`** | GitHub Release `v11.0.0`, `prerelease:false`, Assets + SHA256SUMS | Blocker mit Name; nie self-declared |
| **main-Release** | `origin/main == <release commit>`, Push mit gh-Credentials | Blocker + Grund |
| **Cloud** | Vercel Deployment `READY`, Alias `hcsuda-webgpu-demo.vercel.app`, Source = Release-Commit | `requires_user_action`/Dashboard-Link |
| **Lokal** | Build-Log + CTest (MinGW und/oder MSVC), Exit 0 bzw. präziser SKIP | `TOOLCHAIN_MISSING` mit fehlendem Pin |
| **README aktuell** | `v11.0.0`, Counter, Release-Link, bekannte Blocker | Doc-Gate muss PASS sein |

Reihenfolge: W8 → Tag → Push → Cloud → README → `goal_report`. Ein Release ohne gebaute Artefakte ist kein Stable.

---

## 9. v12+-Forschungs-Backlog (aus Round 1/2, nicht in v11)

`submission_tax` (ein Submit/Token), `persistent_kernel`, `continuous_batching` mit tenant-aware admission, `ir_abi` öffentliche C-ABI, `chunk_cap` 8192 messen, `turboquant` KV-Pfad, `metal_flag` ds. Flag, `host_shortcuts` env-label, scoping/admission statt单一 Token, MCP-Streamable-HTTP, WebGPU-Real-Inference, 9B-DLM-Finetune.

---

## 10. Definition of Done

- [ ] Jedes W-Package hat Evidence oder präzisen Blocker in `docs/v11/`.
- [ ] Keine offene High-CVE im Release-Pin ohne dokumentierten Blocker.
- [ ] Backend-Realität gemessen (nicht angenommen); CUDA-13 nie auf sm_61 behauptet.
- [ ] Version `11.0.0` in allen Quellen konsistent; `DOC_CONSISTENCY_PASS`.
- [ ] Parität über drei Verträge (Checkpoint/Graph/Kernel) getrennt belegt.
- [ ] Server-Admission mit `plan/dryRun`, 401-all, Orphan-Schutz green.
- [ ] UI/Canvas/Screenshots/a11y green.
- [ ] Hard Gate §8 vollständig oder mit benanntem Owner-Blocker recorded.
- [ ] A1–A3, B-007/B-006, DLM-019/020/023 weiter transparent.

---

*Made with love by HCSMedia & timfromhcs.*
