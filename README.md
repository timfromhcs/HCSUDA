<div align="center">

# HCSUDA

### HCS Unified Compute Runtime · `v10.0.0-rc.2` · `SHWTY Mobile`

**Portable Vulkan 1.4 & CPU AVX2/FMA compute runtime · HCSIR compiler · CUDA-source migration · local AI cockpit & Android companion**

*Made with love by HCSMedia & timfromhcs*

[![Release](https://img.shields.io/github/v/release/timfromhcs/HCSUDA?label=release&color=00d4ff)](https://github.com/timfromhcs/HCSUDA/releases)
[![License: MIT](https://img.shields.io/badge/License-MIT-green.svg)](LICENSE)
[![Platform](https://img.shields.io/badge/Windows%2011%20x64-Vulkan%201.4%20%7C%20CPU%20AVX2-blueviolet)](#architecture)
[![CTest](https://img.shields.io/badge/CTest-247%2F250%20HCS%20Tests-brightgreen)](docs/TEST_MATRIX.md)
[![CI](https://img.shields.io/github/actions/workflow/status/timfromhcs/HCSUDA/ci.yml?branch=main&label=CI)](https://github.com/timfromhcs/HCSUDA/actions/workflows/ci.yml)

[Quick Start](#quick-start) · [Architecture](#architecture) · [Benchmarks](#measured-benchmarks) · [V9.5 AI](#v95-local-ai) · [Proof Gallery](#visual-proof-gallery) · [Documentation](#documentation)

</div>

---

**HCSUDA** is an independent, **user-mode** Vulkan/CPU compute runtime with an HCSIR compiler, a
tested **CUDA-source migration** path, a local **AI & Agent IDE cockpit** (Studio), and an Android
companion app (**SHWTY Mobile**). It ships as dual Windows single-file installers, a pure-Python
wheel, and a headless-built APK.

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

- [Highlights in v10.0.0-rc.2](#highlights-in-v1000-rc2)
- [Core Capabilities](#core-capabilities)
- [Architecture](#architecture)
- [Measured Benchmarks](#measured-benchmarks)
- [V9.5 Local AI](#v95-local-ai)
- [SHWTY Mobile (Android)](#shwty-mobile-android)
- [Visual Proof Gallery](#visual-proof-gallery)
- [Quick Start](#quick-start)
- [CLI Tools & Developer Interfaces](#cli-tools--developer-interfaces)
- [Verification & Release Artifacts](#verification--release-artifacts)
- [Documentation](#documentation)
- [External Boundaries & License](#external-boundaries--license)

---

## Highlights in `v10.0.0-rc.2`

| Area | What changed in V10 (built atop V9.5) |
|---|---|
| **Real-ESRGAN 4x ONNX (`hcsinfer`)** | Fixed `V9.5-F-007`: `hcsinfer upscale` and `hcsinfer image --upscale *.onnx` now dispatch `.onnx` super-resolution models (`real_esrgan_x4.onnx`, tiled 4x inference via `.venv` `onnxruntime`) with fail-closed dimension checks (`512x512 -> 2048x2048` verified). |
| **SHWTY Mobile Vision->VLM->SSE & Voice** | `POST /api/v1/mobile/vision` supports bounded in-memory frame intake + optional local `SmolVLM2-500M` (`llama-mtmd-cli`) summary (`"analyze":true`), wired via Studio `#pinMobile` into `POST /api/v1/agent/stream` (`"include_mobile_frame":true`). Headless SDK 35 APK adds UDP discovery, 64 KiB vision frame upload, and Push-to-Talk Voice -> `whisper-cli` STT. |
| **Silicon-Valley Studio UI/UX** | Dark-glass cockpit (`Studio v10.0.0-rc.2`) with instant **EN / DE / FR** switching, Zero-Knowledge preset cards, responsive reflow verified from `390x844` mobile & `640x400@2x` zoom up to `1920px`, keyboard traversal (38 focusables), and 9 tabs. |
| **Live animated Vulkan + CPU shaders** | `plasma_rgba_u32` compute animation driven through `POST /api/v1/visuals/frame` with real dispatch-time, Mpixel/s and backend (`Vulkan` vs `CPU`) telemetry streamed to the Studio canvas. |
| **Built-in Agent IDE** | Workspace tree, file viewer, bounded tool runner, context pins, collapsible **Sequential Thinking**, and real `text/event-stream` (`POST /api/v1/agent/stream`) with System-One JEV routing. |
| **Train & RSI tab** | Visual SD-Turbo/VLM/ESRGAN pipeline, a **Self-Healing RSI Loop** with a live **Auto-RSI after task** toggle, TIES-DARE/SLERP merge selection, and a training-loss chart. |
| **Opt-in LAN mode** | `hcsbridge-rest --lan` binds off loopback only on explicit opt-in, requires a 6-digit pairing code exchanged once for the bearer token, and answers `HCSUDA-DISCOVER` UDP probes on `--discovery-port` (default `8711`). Loopback stays the default. |
| **Dual installers + wheel + APK** | `HCSUDA-v10.0.0-Setup-x64-Vulkan.exe`, `HCSUDA-v10.0.0-Setup-x64-CPU.exe`, `hcsuda-10.0.0rc2-py3-none-any.whl`, `SHWTY-Mobile-v10.0.0.apk`, each with a `.sha256` digest and CycloneDX SBOM. |
| **Crash & pipeline hardening (`rc.2`)** | Verified abrupt `hcsbridge-rest` kill + corrupt `.tmp` settings recovery (`tests/reliability/check_crash_recovery.py`, 0 orphans) and fail-closed `hcs_vlm_sorter.py` / `hcs_sdturbo_distill.py` binary resolution. |
| **Honest evidence** | No benchmark, signing or compatibility claim without a matching artifact under `docs/v9/` or `docs/v10/`. Weak AI results and external gates `A1–A3` are disclosed as measured. |

---

## Core Capabilities

- **Portable compute runtime (`HCS-Core`):** stable C ABI (`include/hcsuda/hcsuda.h`) and C++20 API with `hcsDevice`, `hcsContext`, `hcsBuffer`, `hcsFlow`, `hcsEvent`, `hcsKernel`, `hcsGraph`, and HCSIR → GLSL → SPIR-V lowering (`hcscc`).
- **UMA-aware memory:** queries `VK_EXT_memory_budget`, enforces a user-configurable cap, and never overcommits integrated GPU/system memory. External model storage stays on disk (`HddRamStreamBuffer`).
- **CUDA-source migration (`hcsport`):** translates a tested CUDA C++ subset and reports `Native`, `Supported`, `Translated`, `Experimental`, or `Unsupported`; unsupported constructs fail closed with an actionable diagnostic.
- **Local AI stack:** adapters around pinned external tools (`llama.cpp` LLM/VLM, `stable-diffusion.cpp` SD-Turbo, `whisper.cpp` STT, ONNX `Kokoro`/`Piper` TTS, ONNX `Real-ESRGAN 4x` upscaling) plus LoRA training/merge utilities.
- **Developer bridges:** loopback-authenticated REST API (OpenAPI 3.1, **34 paths**) and a local Model Context Protocol server (stdio JSON-RPC).

---

## Architecture

```mermaid
flowchart TB
    UI["Studio Cockpit & CLI<br/>hcsuda · hcsinfer · hcsbench · hcsdoctor · hcsport · hcscoder · SHWTY Mobile"]
    BRIDGE["Local Service & Bridges<br/>HCSBridge REST (OpenAPI 3.1, 34 paths) · HCSBridge MCP (stdio JSON-RPC)"]
    CORE["HCS-Core Runtime (C++20 / stable C ABI)<br/>HCSIR · hcsDevice · hcsContext · hcsBuffer · hcsFlow · hcsEvent · hcsKernel · hcsGraph"]
    TRN["Training & Migration<br/>QLoRA · LoRA merge (Linear/SLERP/TIES) · HCSCC (GLSL→SPIR-V) · HCSPORT"]
    INF["Local Inference Adapters<br/>llama.cpp (LLM/VLM) · stable-diffusion.cpp (SD-Turbo) · whisper.cpp · ONNX TTS"]
    VK["Vulkan 1.4 Compute Backend<br/>SPIR-V pipelines · VK_EXT_memory_budget · UMA caps"]
    CPU["CPU Fallback Backend<br/>runtime CPUID dispatch (scalar + AVX2/FMA) · thread pool"]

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

Measured on **Windows 11 x64 (build 26200)**, **AMD Ryzen 7 7735HS** (8C/16T, AVX2/FMA),
**AMD Radeon 680M** (RDNA 2, UMA, Vulkan `1.4.315`), `hcsbench.exe --json --reps 30 --warmup 5`:

| Kernel | Shape | Radeon 680M (Vulkan submit+wait) | Ryzen 7 7735HS (CPU) | Speedup (CPU / Vulkan) |
|---|---|---|---|---|
| `vecadd_f32` | `n=1048576` | **0.2895 ms** (43.46 GB/s) | 1.0208 ms (12.33 GB/s) | **3.53x** |
| `scale_f32` | `n=1048576` | **0.2285 ms** (36.71 GB/s) | 1.0118 ms (8.29 GB/s) | **4.43x** |
| `reduce_sum_f32` | `n=1048576, g=256` | **0.1787 ms** (23.47 GB/s) | 1.0056 ms (4.17 GB/s) | **5.63x** |
| `dot_f32` | `n=1048576, g=256` | **0.2889 ms** (29.04 GB/s) | 0.9903 ms (8.47 GB/s) | **3.43x** |
| `matmul_f32` | `256x256x256` | **0.4607 ms** (1.71 GB/s) | 2.2644 ms (0.35 GB/s) | **4.92x** |
| `gemm_f32` | `256x256x256` | **0.3938 ms** (2.00 GB/s) | 2.5959 ms (0.30 GB/s) | **6.59x** |
| `scan_f32` | `n=1048576, g=256` | **0.3029 ms** (27.69 GB/s) | 1.0763 ms (7.79 GB/s) | **3.55x** |
| `transpose_f32` | `256x256` | **0.1202 ms** (4.36 GB/s) | 0.9545 ms (0.55 GB/s) | **7.94x** |

Raw JSON: [`radeon680m-2026-12-01-v9.json`](benchmarks/baselines/radeon680m-2026-12-01-v9.json) and
[`ryzen7735hs-cpu-2026-12-01-v9.json`](benchmarks/baselines/ryzen7735hs-cpu-2026-12-01-v9.json).
Values are regenerated by `scripts/generate_v9_bench_table.py` and gated by `scripts/check_bench_table.py`;
Vulkan timing is `wall_clock_submit_and_wait`, **not** GPU timestamp time, and the speedup column is
CPU median / Vulkan median.

---

## V9.5 Local AI

The `SHWTY Mobile` and `SD-Turbo Prompter` LoRAs are small (`Qwen2.5-0.5B`, rank 16) adapters trained on
synthetic, **prompt-family-disjoint** splits (`scripts/generate_shwty_dataset.py`, SHA-256 fingerprinted).
They are demos, not general-purpose models:

- Training: agent `val_loss 3.76 → 1.61`, prompter `2.71 → 0.64`; merge winner **SLERP** (`val_loss 1.42`).
- Held-out use-case benchmark (`scripts/run_v95_holdout.py`, 15 held-out rows, base vs SHWTY vs `Qwen3-4B` teacher):

  | Metric | base | SHWTY | teacher |
  |---|---|---|---|
  | Tool-call F1 (strict / name-only) | 0.00 / 0.00 | 0.00 / **0.40** | 0.00 / 0.00 |
  | JEV decision accuracy | 0/2 | 0/2 | 0/2 |
  | Identity adherence (EN/DE/FR) | 0.00 | **1.00** | 0.67 |
  | Safety refusal (keyword proxy) | 0/3 | 1/3 | 1/3 |
  | SD-Turbo schema score | 0.00 | **0.79** | 0.00 |

  The adapter learns identity and the SD-Turbo schema but **not** exact tool arguments or the JEV JSON
  schema within the 224-token budget. Raw replies are retained in `artifacts/v9.5/benchmarks/`.
- `POST /api/v1/rsi/cycle` runs a bounded native QLoRA demo step and reports `promoted` **from the
  measured loss**, never as a hard-coded claim.

---

## SHWTY Mobile (Android)

- **Opt-in LAN host:** start the host with `hcsbridge-rest --lan`; it prints a 6-digit pairing code and answers `HCSUDA-DISCOVER` UDP probes on `--discovery-port` (default `8711`).
- **Discover, pair, chat, vision & voice:** `SHWTY-Mobile-v10.0.0.apk` discovers the host on the LAN, pairs with the code, calls `/api/v1/mobile/status`, streams SSE chat from `/api/v1/agent/stream`, uploads a 64 KiB-bounded app-window PNG/JPEG frame to `/api/v1/mobile/vision`, and captures bounded 16 kHz mono PCM16 Push-to-Talk voice to `/api/v1/mobile/voice` (host `whisper-cli` STT).
- **Local-first:** loopback stays the default; LAN mode has **no TLS** and exposes no arbitrary shell. Vision frames stay in process memory (no disk write, no remote upload) and have no VLM/prompt injection yet; no physical Android device has been tested yet — see [Known Limitations](docs/KNOWN_LIMITATIONS.md).

---

## Visual Proof Gallery

Captured from `hcsbridge-rest` Studio `v10.0.0-rc.2` at 1280×800 and `390×844` mobile emulation (`docs/screenshots/v10/*.png`); the full set of 9 tab
screenshots lives under `artifacts/v10/screenshots/`.

| Overview | Train & RSI Loop |
| :---: | :---: |
| ![Studio overview](docs/screenshots/v10/studio-overview-1280x800.png) | ![Train & RSI](docs/screenshots/v10/studio-train-rsi-1280x800.png) |
| **Live Shaders & CPU** | **CUDA Migration** |
| ![Live shaders](docs/screenshots/v10/studio-live-shaders-1280x800.png) | ![CUDA migration](docs/screenshots/v10/studio-cuda-migration-1280x800.png) |

---

## Quick Start

### 1. Windows single-file installers

1. Download `HCSUDA-v10.0.0-Setup-x64-Vulkan.exe` (Vulkan) or `HCSUDA-v10.0.0-Setup-x64-CPU.exe`
   together with the matching `.sha256` from [Releases](https://github.com/timfromhcs/HCSUDA/releases).
2. Verify it: `Get-FileHash HCSUDA-v10.0.0-Setup-x64-Vulkan.exe -Algorithm SHA256`.
3. Run it. It installs per-user binaries to `%LOCALAPPDATA%\Programs\HCSUDA`, runs hardware
   auto-detection, and touches no system driver, loader or ICD file.

### 2. Build from source (Windows 11 x64, MSVC + CMake)

```powershell
cmake --preset windows-tests
cmake --build --preset windows-tests --parallel
ctest --preset windows-tests --output-on-failure
# CPU-only: cmake --preset windows-cpu-only ; cmake --build --preset windows-cpu-only --parallel
```

### 3. Python wheel

```powershell
pip install hcsuda-10.0.0rc2-py3-none-any.whl
python -c "import hcsuda; print(hcsuda.__version__)"
```

### 4. Studio, shaders and Android

```powershell
# Local Studio (loopback only)
build/windows-tests/RelWithDebInfo/hcsbridge-rest.exe
# Opt-in LAN mode for SHWTY Mobile (prints a 6-digit pairing code)
build/windows-tests/RelWithDebInfo/hcsbridge-rest.exe --lan
# Build the Android companion (headless, no Gradle)
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/build_android_apk.ps1
```

---

## CLI Tools & Developer Interfaces

| Tool | Purpose |
|---|---|
| `hcsuda` / `hcsinfer` | Compute, inference (`llm`, `image`, `vlm`, `stt`, `tts`, `upscale`), quantization, and training helpers; `hcsinfer` orchestrates external engines. |
| `hcscoder` | Local coding-agent CLI (one-shot `-p` or interactive) with tool execution against the local bridge. |
| `hcsdoctor` | Hardware, Vulkan capability, UMA budget and ICD diagnostics (`--json`). |
| `hcsbench` | Reproducible Vulkan & CPU kernel benchmarks with median/p10/p90 and JSON export. |
| `hcsport` / `hcscc` | CUDA-source migration analyzer and HCSIR → GLSL/SPIR-V compiler. |
| `hcsbridge-rest` / `hcsbridge-mcp` | Loopback REST API ([`docs/api/openapi.json`](docs/api/openapi.json), 34 paths) and local MCP server. |

---

## Verification & Release Artifacts

- **Full 6-preset sweep (2026-12-02, `10.0.0-rc.2`):** `windows-tests` `7/7` CTest, **247 passed of 250 selected, 3 skips, 0 failed**; `windows-validation` **247/250** (`7/7`, validation layers); `windows-release` **7/7**; `windows-analyze` **247/250** (`7/7`, Debug `/analyze`); `windows-cpu-only` **216/245** (`7/7`); `linux-cpu` **219/245** (`2/2`, GCC 15.2.0/WSL). Skips are explicit symlink/backend cases.
- **V12 working tree (`codex/v12` atop `4845b93`, 2026-12-04):** `windows-tests` `7/7` CTest, **248/251** tests, 3 skips, 0 failures; native/Python adapter catalog parity `PYTHON_NATIVE_ADAPTER_CONTRACT_AGREE_PASS scenarios=2 adapters=7`, `LOOPCD_CANDIDATE_GATE_PASS`, `OPENAPI_LIVE_ROUTES_PASS covered=37/37`; seven V11/V12 Python regression suites green. This is an unreleased working tree, not a new stable tag; A1–A3 remain open.
- **Release artifacts (all accompanied by `.sha256` sidecars and `SHA256SUMS-v10.0.0-rc.2.txt` in [Releases](https://github.com/timfromhcs/HCSUDA/releases) and [`docs/release/RELEASE_NOTES.md`](docs/release/RELEASE_NOTES.md)):**
  - `HCSUDA-v10.0.0-Setup-x64-Vulkan.exe` (Vulkan payload, unsigned)
  - `HCSUDA-v10.0.0-Setup-x64-CPU.exe` (CPU-only payload, unsigned)
  - `hcsuda-10.0.0rc2-py3-none-any.whl` (pure-Python fallback)
  - `SHWTY-Mobile-v10.0.0.apk` (Android SDK 35, debug-signed)
- **Install test:** per-user install → `hcsdoctor --json` → reinstall (user data preserved) → uninstall,
  with the system `vulkan-1.dll` hash unchanged (`tests/installer/test_setup_exe.ps1`).
- **Signing:** the Windows installers are **unsigned** (no Authenticode certificate; blocker A1).
- **Evidence index:** [`docs/v10/V10_MASTERPLAN.md`](docs/v10/V10_MASTERPLAN.md) · [`docs/v9/EVIDENCE_INDEX.md`](docs/v9/EVIDENCE_INDEX.md) ·
  [Claims ledger](docs/v9/CLAIMS_LEDGER.md) · [Status](docs/v9/STATUS.md).

---

## Documentation

- [V10 Masterplan](docs/v10/V10_MASTERPLAN.md) · [V9.5 Masterplan](docs/v9.5/MASTERPLAN.md) · [V9 status](docs/v9/STATUS.md) · [Known Limitations](docs/KNOWN_LIMITATIONS.md)
- [Test Matrix](docs/TEST_MATRIX.md) · [Benchmark protocol](docs/v9/BENCHMARK_PROTOCOL.md) · [Release gates](docs/v9/RELEASE_GATES.md)
- [CUDA Compatibility Matrix](docs/compatibility/cuda-api-matrix.md) · [Decisions (ADR index)](docs/v9/DECISIONS.md)
- [Security Policy](SECURITY.md) · [Contributing](CONTRIBUTING.md) · [Third-Party Notices](THIRD_PARTY_NOTICES.md)

---

## External Boundaries & License

- **External owner blockers ([`docs/release/EXTERNAL_BLOCKERS.md`](docs/release/EXTERNAL_BLOCKERS.md)):**
  - **A1:** no Authenticode certificate — the installer is unsigned and verified by SHA-256 only.
  - **A2:** no clean disposable Windows 11 VM run.
  - **A3:** no physical Intel Arc / NVIDIA GeForce run (local hardware QA covers AMD Ryzen 7 7735HS + Radeon 680M and CPU-only).
- **License:** MIT. See [LICENSE](LICENSE), [NOTICE](NOTICE) and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
