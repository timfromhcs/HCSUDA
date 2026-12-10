<div align="center">

# HCSUDA

HCSUDA is a local-first Vulkan and CPU compute runtime with an HCSIR compiler, a Studio cockpit and an Android companion for on-device AI tools.

### HCS Unified Compute Runtime · `v15.0.0` (V27 target) · `SHWTY Mobile`

**Portable Vulkan 1.4 & CPU AVX2/FMA compute runtime · HCSIR compiler · CUDA-source migration · local AI cockpit & Android companion**

*Made with love by HCSMedia & timfromhcs*

[![Release](https://img.shields.io/github/v/release/timfromhcs/HCSUDA?label=release&color=00d4ff)](https://github.com/timfromhcs/HCSUDA/releases)
[![License: MIT](https://img.shields.io/badge/License-MIT-green.svg)](LICENSE)
[![Platform](https://img.shields.io/badge/Windows%2011%20x64-Vulkan%201.4%20%7C%20CPU%20AVX2-blueviolet)](#architecture)
[![CTest](https://img.shields.io/badge/CTest-256%20C%2B%2B%20Tests%20%2B%2048%20Rust-brightgreen)](docs/TEST_MATRIX.md)
[![CI](https://img.shields.io/github/actions/workflow/status/timfromhcs/HCSUDA/ci.yml?branch=main&label=CI)](https://github.com/timfromhcs/HCSUDA/actions/workflows/ci.yml)

[Quick Start](#quick-start) · [Architecture](#architecture) · [Benchmarks](#measured-benchmarks) · [Current status](#current-status) · [Documentation](#documentation)

</div>

---

**HCSUDA** is an independent, **user-mode** Vulkan/CPU compute runtime with an HCSIR compiler, a
tested **CUDA-source migration** path, a local **AI & Agent IDE cockpit** (Studio), and an Android
companion app (**SHWTY Mobile**). It ships as dual Windows single-file installers, a pure-Python
wheel, and a headless-built APK.

### Visual proof (current, 2026-12-10)

![HCSUDA Studio desktop dark, 1280x800](docs/screenshots/v27/studio-desktop-dark-1280x800.png)
*Studio desktop, dark theme — browser viewport, captured from the local loopback server.*

![HCSUDA Studio light theme, 1280x800](docs/screenshots/v27/studio-desktop-light-1280x800.png)
*Studio desktop, light theme — the same controls, token-driven palette.*

![HCSUDA Studio mobile viewport, 390x844](docs/screenshots/v27/studio-mobile-390x844.png)
*Studio mobile viewport — a browser viewport, not an Android or phone screenshot.*

All six current shots, three accessibility snapshots and their SHA-256 prefixes are listed in
[`docs/v27/VISUAL_QA.md`](docs/v27/VISUAL_QA.md). Historical Android-VM captures are labelled as such there.

> [!IMPORTANT]
> **Truthful Compatibility & Non-Affiliation Notice**
> HCSUDA is an independent **user-mode** compute runtime built on top of standard Vulkan ICDs and a
> CPU fallback. It does **not** install or replace kernel-mode GPU drivers (`vulkan-1.dll`,
> `nvcuda.dll`, or vendor drivers), and it is **not** a universal CUDA binary (`CUBIN`/`SASS`)
> emulator. CUDA is a trademark of NVIDIA Corporation; HCSUDA is not affiliated with or endorsed by
> NVIDIA, AMD, or Khronos. See [Known Limitations](docs/KNOWN_LIMITATIONS.md) and the
> [CUDA Compatibility Matrix](docs/compatibility/cuda-api-matrix.md) for exact support tiers.

---

## Table of Contents

- [V27 Self-Healing Loop](#v27-self-healing-loop)
- [Current status](#current-status)
- [Highlights in v14.0.0](#highlights-in-v1400)
- [V25.3 Self-Healing Loop](#v253-self-healing-loop)
- [Core Capabilities](#core-capabilities)
- [Architecture](#architecture)
- [Measured Benchmarks](#measured-benchmarks)
- [Quick Start](#quick-start)
- [CLI Tools & Developer Interfaces](#cli-tools--developer-interfaces)
- [Verification & Release Artifacts](#verification--release-artifacts)
- [Documentation](#documentation)
- [External Boundaries & License](#external-boundaries--license)

---

## V27 Self-Healing Loop

V27 is the active engineering contract: [`docs/v27/MASTERPLAN_SELF_HEALING_LOOP_V27.md`](docs/v27/MASTERPLAN_SELF_HEALING_LOOP_V27.md).
It follows the web search → project search → written plan → autonomous execution order. One bounded
package runs at a time; three evidence-backed repairs per failure, then a precise blocker. `SKIP`
is never `PASS`; no release, main-merge or cloud claim outruns its build and verification.

### What V27 changes in the code

| Area | Real change | Proof |
|---|---|---|
| Version identity | 15.0.0 in CMake, C++ header, Python package, Rust workspace/lock, SBOM and CITATION; stale SHAs labelled historical | `VERSION_MANIFEST_PASS base=15.0.0`, `DOC_CONSISTENCY_PASS version=15.0.0 tag=v15.0.0` |
| Rust/CUDA port | `sm_61` added to the Rust and C++ PTX target allowlists; integer PTX opcodes now fail closed instead of being emitted as `f32` IR; real version getter and program/kernel forwarders in the C ABI shim | `cargo test --workspace`, `cargo fmt -- --check`, `cargo clippy --workspace --all-targets`, MinGW CTest |
| Visual truth | Six current screenshots, three accessibility snapshots, committed deterministic capture contract and shot list; light theme, tablet viewport and reduced motion now have proof | [`docs/v27/VISUAL_QA.md`](docs/v27/VISUAL_QA.md) |
| CTest truth | UI tests print `SKIP:` and CTest now reports them as Skipped rather than Passed | `SKIP_REGULAR_EXPRESSION "SKIP:"` on all five UI tests |
| Benchmarks | Fresh 30-repetition/5-warm-up raw JSON for Quadro P400 Vulkan and Xeon CPU | [`docs/v27/BENCHMARK_PROOF.md`](docs/v27/BENCHMARK_PROOF.md) |
| SEO | GitHub description (111 chars), homepage alias and 20 topics set and verified live; favicon + OG meta in Studio and the WebGPU demo; 1280×640 social preview image | [`docs/v27/SEO.md`](docs/v27/SEO.md) |

### Rust/CUDA port details

The Rust workspace has five crates and no external dependencies. V27 keeps that property: no
`cudarc`, `cuda-oxide` or `cutile-rs` dependency was imported, because supply-chain rules require
an exact pin, licence review and SBOM entry, and the web research only establishes these as
reference architectures. The port extension is therefore additive and offline:

- `crates/hcsuda-ptx/src/lib.rs` and `src/translation/ptx_experimental/ptx_import.cpp` accept
  `.target sm_61` while still rejecting `sm_60` and unknown targets.
- Three integer opcodes (`add.s32`, `mul.lo.s32`, `mad.lo.s32`) were previously lowered to `f32`
  IR with `f32` parameters. That was a parity misrepresentation; they now return
  `unsupported PTX opcode` in both languages, with positive and negative tests.
- `src/core/shim/exports.c` forwards `hcsShimGetVersionString` and `hcsShimGetApiVersion`;
  `hcsuda-rt::api_version_string()` returns the real C ABI version instead of a placeholder.
  Program/kernel creation forwarders were added to the shim as well.
- `cudaLaunchKernel` and the always-success CUDA runtime stubs remain explicitly **BLOCKED**
  in [`docs/v27/FAILURES.md`](docs/v27/FAILURES.md) R-03: a dispatch mapping plus negative tests
  are required, and B-007 forbids machine-risking GPU runs.

### Reproduce the core gates

```powershell
git rev-parse HEAD origin/main
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\check-version-manifest.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\check-doc-consistency.ps1
$env:PATH = "C:\Users\t666m\.cargo\bin;C:\msys64\mingw64\bin;D:\HCSUDA\build\mingw-cpu;" + $env:PATH
$env:RUSTUP_TOOLCHAIN = "stable-x86_64-pc-windows-gnu"
$env:HCSUDA_SHIM_PATH = "D:\HCSUDA\build\mingw-cpu\libhcsuda_shim.dll"
$env:RUSTFLAGS = "-L native=D:\HCSUDA\build\mingw-cpu"
cargo test --workspace
cargo fmt -- --check
cargo clippy --workspace --all-targets -- -D warnings
cmake --build D:\HCSUDA\build\mingw-cpu --parallel 4
ctest --test-dir D:\HCSUDA\build\mingw-cpu --output-on-failure
```

The GNU Rust target is used locally because the MSVC-hosted test binary needs a Visual C++
runtime that is not installed on this machine; this is an environment fact, not a CUDA claim.
The C++ runtime tests are unchanged in scope and the Windows CI definitions remain in
[`.github/workflows/ci.yml`](.github/workflows/ci.yml).

### Hard-gate order

`G-REC` → `G-RUST` → `G-VISUAL` → `G-BENCH` → `G-LOCAL` → `G-README` → `G-VERSION` →
`G-RELEASE` → `G-MAIN` → `G-CLOUD` → `G-HONESTY`. A tag is created only after the local build
and README gates; a cloud claim needs the alias deployment to match the release commit and an
HTTP 200 fetch. The live ledger is [`docs/v27/GATES.md`](docs/v27/GATES.md).

### Honest boundaries of V27

No trained or promoted DLM, no 9B conversion, no Vision DLM, no Vulkan full-model run (B-007),
no CUDA kernel binary/CUBIN/SASS, no model download, no training run, no Authenticode signature,
no clean-VM run, no physical-phone QA, and no claim that a browser viewport screenshot is an
Android screenshot. The Android VM screenshots in `docs/screenshots/v26/` show AOSP system UI
only because no SHWTY APK was rebuilt in these work items.

---

## Current status

**Stable release target: `v15.0.0`** (tag/release `v15.0.0` pending the V27 hard gates). Last published stable: `v14.0.0` from `a1f1882`. V27 base: `origin/main` at `567b06b6554e67b6af1aacd84f2292d5e805b79f` (the local `main` ref is stale).
Cloud: Vercel alias `hcsuda-webgpu-demo.vercel.app` → live deployment `dpl_8PuJc9vC3QtDwUr3gJ4k1bcjvZk5` (the older `dpl_D8b8…` is historical). This is a standalone WebGPU/WASM demo, not the native runtime.
Native builds: historical MSVC `windows-cpu-only` 14/14 and `windows-release` 15/15; current MinGW CPU+Vulkan build 15/15 CTest (2026-12-10).
Authoritative state: [`docs/STATUS_CURRENT.md`](docs/STATUS_CURRENT.md) · [`docs/PROOFS.md`](docs/PROOFS.md) · [`docs/v27/MASTERPLAN_SELF_HEALING_LOOP_V27.md`](docs/v27/MASTERPLAN_SELF_HEALING_LOOP_V27.md) · [`docs/release/RELEASE_HISTORY.md`](docs/release/RELEASE_HISTORY.md).

Still open and **not** claimed as done: unsigned installers (A1), no clean-VM run (A2), no physical Intel/phone QA (A3), B-007/B-006, real diffusion training (needs ≥18 GiB), mobile connector rebuild and production signing — see [`docs/v13/FAILURES.md`](docs/v13/FAILURES.md) and [`docs/KNOWN_LIMITATIONS.md`](docs/KNOWN_LIMITATIONS.md).

## Highlights in `v14.0.0`

| Area | What is actually in v14.0.0 |
|---|---|
| **Agentic foundation** | HF client (10/10 selftests) with token from `HF_TOKEN`/stdin only; GGUF/ONNX conversion manifest (10/10); dQwen/diffusion LoRA train skeleton (5/5 fixture); shared Desktop/Mobile agent core (10/10) with goal/resume, budget, Allow/Ask/Deny and Two-Plane gate. |
| **Runtime proof** | MSVC `windows-cpu-only` 14/14 and `windows-release` 15/15; real 8-kernel benchmarks on CPU and Quadro P400 Vulkan with `gpu_timestamp`; Tesla P4 FP32 parity with torch cu126. |
| **Serving/UI** | `hcsdllm` OpenAI-compatible facade with scoped bearer roles, `plan/dryRun` admission, job cancel, thermal guard and same-origin denoise canvas; `hcsbridge-rest` shares the same roles. |
| **Design** | `docs/v13/DESIGN.md` defines Studio EXE and SHWTY Mobile tokens, embedded icon set, deep-link/tray/auto-update targets and approval UX. |
| **Honest boundaries** | No real training/conversion executed, no abliterated models, no mobile APK rebuild, no production signing in this release — see `docs/v13/FAILURES.md`. |

### Historical highlights (older releases, kept for provenance)

| Area | What changed (V10 highlights · V13 UI/UX · **V19 Rust port**) |
|---|---|
| **Rust compiler-frontend port (V19, new)** | Four new Rust crates mirror the verified CUDA-clone pipeline 1:1: `hcsuda-ir`, `hcsuda-trans`, `hcsuda-ptx`, `hcsuda-rt`. Rust GLSL lowering is **byte-identical** to the C++ oracle. 48 Rust tests + 252 C++ unit tests green. |
| **Studio UI redesign (V13, on `main`)** | Sticky app bar with live light/dark toggle, icon navigation rail, shared token palette. a11y `19 checks`, routes `9/9`, keyboard `40 focusables`, E2E `12 workflows`. |
| **SHWTY Mobile chat redesign (V13, on `main`)** | Modern on-device chat UI; emulator `SELFTEST_PASS`. |
| **UI/UX rounds V14–V16 (`10.1.0`)** | KPI tiles, skeleton/error states, accessible charts, density, transcript persistence, prefill/decode timing. |
| **SHWTY Mobile local chat (`rc.4`+)** | Pinned Apache-2.0 `SmolLM2-135M` ONNX model, fully local chat, RSI loop, tool commands. |
| **Desktop one-click use (`10.0.0`)** | Four user-scoped desktop shortcuts: Studio, Phone Connect, Doctor, Coder. |
| **Direct phone connection (`10.0.0`)** | LAN opt-in with 6-digit pairing code; loopback default. |
| **One-click self-test (`10.0.0`)** | Eight real REST endpoints → `SELFTEST_PASS`. |
| **Real-ESRGAN 4x ONNX (`hcsinfer`)** | Bounded ONNX super-resolution with fail-closed dimensions. |
| **SHWTY Mobile Vision→VLM→SSE & Voice** | Bounded frame intake, optional local VLM, Push-to-Talk STT. |
| **Silicon-Valley Studio UI/UX** | EN/DE/FR, theme toggle, responsive reflow 390–1440 px. |
| **Live animated Vulkan + CPU shaders** | `plasma_rgba_u32` with dispatch-time telemetry. |
| **Built-in Agent IDE** | Workspace tree, bounded tool runner, SSE agent stream. |
| **Train & RSI tab** | Visual pipeline + Self-Healing RSI Loop + merge selection. |
| **Dual installers + wheel + APK** | Vulkan/CPU installers, pure-Python wheel, debug-signed APK, each with SHA-256 + SBOM. |
| **Fresh raw benchmark evidence (`rc.3`)** | 5 warm-ups + 30 reps, chronological `samples_ms`, regenerated table. |
| **Honest evidence** | No claim without artifact; A1–A3 disclosed. |

---

## V26 Self-Healing Loop — current engineering contract

The active contract is [`docs/v26/MASTERPLAN_SELF_HEALING_LOOP_V26.md`](docs/v26/MASTERPLAN_SELF_HEALING_LOOP_V26.md):
reconcile the ledgers, then one bounded Build → Test → Fix package at a time, with hard gates and no `SKIP → PASS`.
Measured result of this round: MinGW `hcs_unit` SIGSEGV fixed, full MinGW build exit 0, CTest 15/15, all doc/secret/version/bench/supply gates green; no commit, merge, release or cloud deploy was claimed before the owner's push instruction.

| Proof | Evidence |
|---|---|
| Android VM | [`docs/v26/VISUAL_QA.md`](docs/v26/VISUAL_QA.md) — real Android 35 AVD screenshots via `adb screencap`, plus Studio browser-viewport screenshots labelled truthfully (not Android VM) |
| Benchmarks | [`docs/v26/BENCHMARK_PROOF.md`](docs/v26/BENCHMARK_PROOF.md) — fresh 30-rep/5-warmup raw JSON for Quadro P400 Vulkan (24/24 verified) and Xeon CPU (18/24 verified, gaps recorded) |
| Gates / ledger | [`docs/v26/GATES.md`](docs/v26/GATES.md) · [`docs/v26/STATUS.md`](docs/v26/STATUS.md) |

The V25.3 loop below remains historical evidence; superseded counts and stale SHAs were reconciled in V26.

### Historical V25.3 Self-Healing Loop

The active engineering contract is [`docs/v25/MASTERPLAN_SELF_HEALING_LOOP_V25_3.md`](docs/v25/MASTERPLAN_SELF_HEALING_LOOP_V25_3.md) — a bounded, evidence-gated
Observe → Choose → Hypothesize → Minimal diff → Verify → Record → Reflect loop. Its two-plane admission design keeps the evaluator, holdouts, safety checks,
budgets and audit log outside the loop's write surface; a candidate is rejected when it regresses a protected case even if it fixes its trigger.

Two new local-first components shipped with this plan:

| Component | Status | What it does |
|---|---|---|
| [`scripts/hcs_mem_budget.py`](scripts/hcs_mem_budget.py) | GREEN (12/12 selftests) | Fail-closed Memory Budget Ledger shared by CUDA/Vulkan/CPU. mmap is never resident RAM; `UNKNOWN` → `REJECT`; reduction order `gpu_layers → n_batch → ctx → stop`. |
| [`tools/hcsdllm`](tools/hcsdllm/) | GREEN (20/20 server selftests + 9/9 contract tests) | Local OpenAI-compatible dLLM facade on `127.0.0.1`, bearer token on **every** endpoint, `canvas_frame` SSE, job cancel, preflight + thermal guard, and a self-contained vanilla [denoise canvas](tools/hcsdllm/canvas_player.html) with scrub/replay. |

The fixture backend is explicitly `synthetic:true`, `supported:false`, `promoted:false` — it is a contract fixture, **not** a model. See
[`docs/v25/HCSDLLM_API.md`](docs/v25/HCSDLLM_API.md),
[`docs/v25/OPEN_QUESTIONS.md`](docs/v25/OPEN_QUESTIONS.md) and
[`docs/v25/STATUS.md`](docs/v25/STATUS.md) for live state, gates, blockers and next actions.

**Machine-scoped note:** a real CUDA lane is authorised only on the owner's Tesla P4 PC (CC 6.1, TCC, driver 582.78). The global "No fake CUDA" rule stays in force everywhere else. The current local build is MinGW CPU+Vulkan (15/15 CTest, exit 0); MSVC builds are historical evidence on this machine and are not re-claimed here.

---

## Core Capabilities

- **Portable compute runtime (`HCS-Core`):** stable C ABI (`include/hcsuda/hcsuda.h`) and C++20 API with `hcsDevice`, `hcsContext`, `hcsBuffer`, `hcsFlow`, `hcsEvent`, `hcsKernel`, `hcsGraph`, and HCSIR → GLSL → SPIR-V lowering (`hcscc`).
- **UMA-aware memory:** queries `VK_EXT_memory_budget`, enforces a cap, never overcommits integrated GPU/system memory.
- **CUDA-source migration (`hcsport`):** translates a tested CUDA C++ subset and fails closed on unsupported constructs.
- **Local AI stack:** adapters around pinned external tools plus LoRA training/merge utilities.
- **Developer bridges:** loopback-authenticated REST API (OpenAPI 3.1) and a local MCP server (stdio JSON-RPC).

---

## Architecture

```mermaid
flowchart TB
    UI["Studio Cockpit & CLI · SHWTY Mobile · hcsdllm"]
    BRIDGE["Local Service & Bridges<br/>HCSBridge REST · HCSBridge MCP · hcsdllm canvas SSE"]
    CORE["HCS-Core Runtime (C++20 / stable C ABI)"]
    TRN["Training & Migration<br/>QLoRA · LoRA merge · HCSCC · HCSPORT"]
    INF["Local Inference Adapters<br/>llama.cpp · SD-Turbo · whisper.cpp · ONNX TTS"]
    VK["Vulkan 1.4 Compute Backend"]
    CPU["CPU Fallback Backend"]
    UI --> BRIDGE
    UI --> CORE
    BRIDGE --> CORE
    TRN --> CORE
    INF --> CORE
    CORE --> VK
    CORE --> CPU
```

---

## Measured Benchmarks

Measured on Windows 11 x64, Ryzen 7 7735HS + Radeon 680M, `hcsbench --json --reps 30 --warmup 5`:

| Kernel | Shape | Radeon 680M (Vulkan submit+wait) | Ryzen 7 7735HS (CPU) | Speedup (CPU / Vulkan) |
|---|---|---|---|---|
| `vecadd_f32` | `n=1048576` | **0.2748 ms** (45.79 GB/s) | 1.1702 ms (10.75 GB/s) | **4.26x** |
| `scale_f32` | `n=1048576` | **0.2318 ms** (36.19 GB/s) | 1.1050 ms (7.59 GB/s) | **4.77x** |
| `reduce_sum_f32` | `n=1048576, g=256` | **0.1633 ms** (25.68 GB/s) | 1.1070 ms (3.79 GB/s) | **6.78x** |
| `dot_f32` | `n=1048576, g=256` | **0.2690 ms** (31.18 GB/s) | 1.1665 ms (7.19 GB/s) | **4.34x** |
| `matmul_f32` | `256x256x256` | **0.1775 ms** (4.43 GB/s) | 1.8213 ms (0.43 GB/s) | **10.26x** |
| `gemm_f32` | `256x256x256` | **0.3407 ms** (2.31 GB/s) | 2.9577 ms (0.27 GB/s) | **8.68x** |
| `scan_f32` | `n=1048576, g=256` | **0.3029 ms** (27.69 GB/s) | 1.0423 ms (8.05 GB/s) | **3.44x** |
| `transpose_f32` | `256x256` | **0.0907 ms** (5.78 GB/s) | 1.0140 ms (0.52 GB/s) | **11.18x** |

Raw JSON: [`radeon680m-2026-12-07-v10rc3.json`](benchmarks/baselines/radeon680m-2026-12-07-v10rc3.json), [`ryzen7735hs-cpu-2026-12-07-v10rc3.json`](benchmarks/baselines/ryzen7735hs-cpu-2026-12-07-v10rc3.json).

---

## Quick Start

```bat
install.bat
```

Build from source (Windows 11 x64, MSVC + CMake):

```powershell
cmake --preset windows-tests
cmake --build --preset windows-tests --parallel
ctest --preset windows-tests --output-on-failure
```

Python wheel: `pip install hcsuda-10.2.0rc3-py3-none-any.whl`.

Local dLLM facade: `python tools\hcsdllm\server.py --selftest` then `python tests\scripts\test_hcsdllm.py`.

---

## CLI Tools & Developer Interfaces

| Tool | Purpose |
|---|---|
| `hcsuda` / `hcsinfer` | Compute, inference, quantization and training helpers. |
| `hcscoder` | Local coding-agent CLI. |
| `hcsdoctor` | Hardware, Vulkan capability, UMA budget diagnostics. |
| `hcsbench` | Reproducible Vulkan & CPU benchmarks. |
| `hcsport` / `hcscc` | CUDA-source migration analyzer and HCSIR compiler. |
| `hcsbridge-rest` / `hcsbridge-mcp` | Loopback REST API and local MCP server. |
| `hcsdllm` | Local OpenAI-compatible dLLM facade with denoise canvas. |

---

## Verification & Release Artifacts

- Current native gates: `windows-cpu-only` **14/14** and `windows-release` **15/15** CTest, exit 0; built on MSVC 17.14.46 + Vulkan SDK 1.4.363.0.
- Legacy full-sweep counter (historical, v10.2.0-rc.3): 256/256 HCS-Tests passed, 0 failed; current gates are the two preset CTest runs above.
- `DOC_CONSISTENCY_PASS version=14.0.0`, `VERSION_MANIFEST_PASS`, `BENCH_TABLE_PASS rows=8`, `SECRET_SCAN_PASS`, `SHADER_COVERAGE_PASS shaders=39`, supply chain clean.
- V25.3 gates: memory ledger 12/12, hcsdllm 20/20, regression 9/9, RSI selftest green, Python package test green.
- Current stable release: **v14.0.0**, 7 assets incl. CPU/Vulkan installers and wheel with SHA-256 sidecars; release history in [`docs/release/RELEASE_HISTORY.md`](docs/release/RELEASE_HISTORY.md); cloud demo READY at `https://hcsuda-webgpu-demo.vercel.app`.
- v11.1 backlog: `hcsdllm` now has scoped tokens (`read`/`inference`/`admin`), a shared `plan/dryRun` admission surface and a 20/20 selftest; remaining native/parity/UI waves are documented with precise blockers in [`docs/v11/W5_W6_W7_BACKLOG.md`](docs/v11/W5_W6_W7_BACKLOG.md).
- v11.3 CUDA lane: real `torch 2.7.1+cu126` on Tesla P4 (cc 6.1) in the isolated venv, FP32 matmul CPU↔GPU max diff `4.196e-05`, thermal peak 43 °C — `docs/v11.3/evidence/cuda-probe.json`.
- v11.4: `hcsbridge-rest` now uses the same `read`/`inference`/`admin` scoped-bearer vocabulary as `hcsdllm` (new C++ test, both presets 100 % green); Studio-canvas embedding remains a documented auth-boundary blocker in `docs/v11.4/EVIDENCE.md`.
- v12.0.0: real `hcsbench --json --reps 30 --warmup 5` on CPU (wall clock) and Quadro P400 Vulkan with `gpu_timestamp` (`--gpu-time`), 8 verified kernels each, raw data in `docs/v12/evidence/`; full plan + 3-file self-healing-loop state in `docs/v12/`.
- v14.0.0: agentic platform foundation — HF client with stdin/keystore token policy (10/10), GGUF/ONNX conversion manifest (10/10), dQwen/diffusion train skeleton (5/5, real training owner-gated), shared Desktop/Mobile agent core with goal/resume, Allow/Ask/Deny and Two-Plane gate (10/10), plus the Studio/Mobile design system in `docs/v13/DESIGN.md`. Real training, mobile connectors and production signing remain documented blockers in `docs/v13/FAILURES.md`.
- External blockers A1 (unsigned), A2 (no clean VM), A3 (no physical NVIDIA/Intel QA) remain open.

---

## V27 proof index

| Claim | Ledger |
|---|---|
| Plan written after web and project search | [`docs/v27/MASTERPLAN_SELF_HEALING_LOOP_V27.md`](docs/v27/MASTERPLAN_SELF_HEALING_LOOP_V27.md) |
| Version and SHA reconciliation | [`docs/v27/STATUS.md`](docs/v27/STATUS.md) · [`docs/v27/DECISIONS.md`](docs/v27/DECISIONS.md) |
| Rust/CUDA port extension and blockers | [`docs/v27/EVIDENCE_INDEX.md`](docs/v27/EVIDENCE_INDEX.md) · [`docs/v27/FAILURES.md`](docs/v27/FAILURES.md) |
| Visual proof and capture contract | [`docs/v27/VISUAL_QA.md`](docs/v27/VISUAL_QA.md) · [`docs/v27/VISUAL_SHOTLIST.json`](docs/v27/VISUAL_SHOTLIST.json) · [`docs/scripts/capture-screenshots.mjs`](docs/scripts/capture-screenshots.mjs) |
| Benchmarks | [`docs/v27/BENCHMARK_PROOF.md`](docs/v27/BENCHMARK_PROOF.md) |
| SEO metadata | [`docs/v27/SEO.md`](docs/v27/SEO.md) · [`docs/assets/social-preview.png`](docs/assets/social-preview.png) |
| Hard gates | [`docs/v27/GATES.md`](docs/v27/GATES.md) |

Every command in those ledgers has an exit code and a UTC timestamp. A missing asset, a skipped
test or an owner-only action stays labelled as such. The V26 and V25 ledgers remain readable as
historical evidence; nothing in them was silently relabelled to pass a V27 gate.

---

## Documentation

[Current status](docs/STATUS_CURRENT.md) · [Proof index](docs/PROOFS.md) · [Release notes](docs/release/RELEASE_NOTES.md) · [Release history](docs/release/RELEASE_HISTORY.md) · [v13 plan](docs/v13/MASTERPLAN_V13.md) · [v13 design](docs/v13/DESIGN.md) · [v13 blockers](docs/v13/FAILURES.md) · [v12 plan](docs/v12/MASTERPLAN_V12_STABLE.md) · [V25.3 Masterplan](docs/v25/MASTERPLAN_SELF_HEALING_LOOP_V25_3.md) · [dLLM API](docs/v25/HCSDLLM_API.md) · [Test Matrix](docs/TEST_MATRIX.md) · [Known Limitations](docs/KNOWN_LIMITATIONS.md) · [Security](SECURITY.md) · [Contributing](CONTRIBUTING.md).

---

## External Boundaries & License

- **A1:** no Authenticode certificate; installers unsigned, SHA-256 only.
- **A2:** no clean disposable Windows 11 VM run.
- **A3:** no physical Intel Arc / GeForce QA outside the locally measured Tesla P4 and Quadro P400.
- **License:** MIT. See [LICENSE](LICENSE), [NOTICE](NOTICE), [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

---

*Made with love by HCSMedia & timfromhcs.*
