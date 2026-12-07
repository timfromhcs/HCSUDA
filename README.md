<div align="center">

# HCSUDA

### HCS Unified Compute Runtime · `v10.2.0-rc.3` · `SHWTY Mobile`

**Portable Vulkan 1.4 & CPU AVX2/FMA compute runtime · HCSIR compiler · CUDA-source migration · local AI cockpit & Android companion**

*Made with love by HCSMedia & timfromhcs*

[![Release](https://img.shields.io/github/v/release/timfromhcs/HCSUDA?label=release&color=00d4ff)](https://github.com/timfromhcs/HCSUDA/releases)
[![License: MIT](https://img.shields.io/badge/License-MIT-green.svg)](LICENSE)
[![Platform](https://img.shields.io/badge/Windows%2011%20x64-Vulkan%201.4%20%7C%20CPU%20AVX2-blueviolet)](#architecture)
[![CTest](https://img.shields.io/badge/CTest-256%20C%2B%2B%20Tests%20%2B%2048%20Rust-brightgreen)](docs/TEST_MATRIX.md)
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

- [Highlights in v10.2.0-rc.3](#highlights-in-v1010)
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

## Highlights in `v10.2.0-rc.3`

| Area | What changed (V10 highlights · V13 UI/UX · **V19 Rust port**) |
|---|---|
| **Rust compiler-frontend port (V19, new)** | Four new Rust crates mirror the verified CUDA-clone pipeline 1:1: `hcsuda-ir` (HCSIR v1 model, parser, deterministic CPU interpreter), `hcsuda-trans` (CUDA scanner + 13-shape elementwise translator), `hcsuda-ptx` (textual PTX importer, **extended** with `add.s32`/`mul.lo.s32`/`mad.lo.s32`), `hcsuda-rt` (safe FFI bindings). Rust GLSL lowering is **byte-identical** to the C++ oracle. 48 Rust tests + 252 C++ unit tests green; `cargo clippy -D warnings` and `cargo fmt` clean. |
| **New shared-library shim (V19, new)** | `hcsuda_shim` — a thin C forwarder DLL around the static `hcsuda_core` archive enables foreign-language bindings without a second runtime. A real end-to-end run from Rust (init → device enumeration → buffer upload → built-in `vecadd_f32` dispatch → download) verifies all 64 values on the Vulkan device. Windows-only on Linux until the TLS/PIC pass is measured (documented in `CMakeLists.txt`); the FFI smoke SKIPs honestly there. |
| **HCSIR integer extension (V19, new)** | `and`/`or`/`xor`/`shl`/`shr` opcodes added to HCSIR v1 in **C++ and Rust in the same slice**: same-integer-type operands, result follows operand type, shift counts masked to `0..31` exactly like GLSL, arithmetic `shr` on `i32` / logical on `u32`. 4 C++ + 5 Rust conformance tests; documented in `docs/api/hcsir.md`. |
| **CI + research mirror (V19, new)** | New `rust-toolchain` CI job (windows-2022 + ubuntu-latest matrix): build, `cargo fmt --check`, `cargo clippy -D warnings`, tests — with a GitHub-API-verified action pin. `docs/research/SOTA_CUDA_CLONE_LANDSCAPE.md` records the chipStar/rust-gpu/cuda-rust/ZLUDA/HIPIFY landscape with source, retrieval date, license and the concrete decision each finding drove. No third-party code was copied. |
| **Studio UI redesign (V13, on `main`)** | Rebuilt Studio design system: sticky app bar with a live **light/dark** toggle, icon **navigation rail** (scrollable chips on mobile), and card/pill/toggle/skeleton components on one shared token palette. All four UI contract suites green — a11y `19 checks`, routes `9/9`, keyboard `40 focusables`, E2E `12 workflows` incl. 200 %-zoom (640 px) and `390×844`. Screenshots: `docs/screenshots/v13/`. |
| **SHWTY Mobile chat redesign (V13, on `main`)** | Modern on-device chat UI: app bar + avatar, tappable command chips, captioned message bubbles, rounded composer, `Material.NoActionBar` with edge-to-edge insets. Emulator (API 35): `SELFTEST_PASS` and answer `Hello! How can I help you today?`; see `docs/screenshots/v13/android-emulator-chat.png`. |
| **UI/UX rounds V14–V16 (`10.1.0`)** | Studio: live KPI tiles, skeleton/loading + error/retry states, accessible charts, verified light-theme contrast, skip link + focusable main + table scopes, freshness timestamps, keyboard shortcuts (1–9, `/`), **comfortable/compact density**, copy-telemetry, About provenance. SHWTY Mobile: starter prompts, send→**Stop**, auto-scroll that yields, per-answer **Copy/Retry/Share**, honesty line, timestamp + message grouping, `transcript.jsonl` persistence, separate **prefill/decode** timing, and clear-conversation. See `docs/v14/`, `docs/v15/`, `docs/v16/`. |
| **SHWTY Mobile local chat (`rc.4`+)** | Android APK with a pinned Apache-2.0 `SmolLM2-135M` ONNX model and MIT ONNX Runtime, fully local chat, RSI loop, tool commands, procedural image demo, prompt-adapter training demo and opt-in `web` tool (default off). Emulator-proven: chat answer, `SELFTEST_PASS`, 2-cycle RSI checkpoint; no physical-device or Gemini-quality claim. |
| **Desktop one-click use (`10.0.0`)** | The installer creates four user-scoped **Desktop** and Start Menu shortcuts: `HCSUDA Studio` (`hcsbridge-rest --open-browser`, loopback), `HCSUDA Phone Connect` (`--lan --open-browser`, explicit pairing opt-in), `HCSUDA Doctor` and `HCSUDA Coder`. `SETUP_EXE_PASS ... desktop_shortcuts=4` verifies target, arguments and removal on uninstall in a sandbox. |
| **Direct phone connection (`10.0.0`)** | Studio shows LAN state, bind address, port and the live 6-digit pairing code in **Settings → Phone Connect**; `OPEN_BROWSER_PHONE_STATUS_PASS scenarios=2` proves loopback and LAN modes. The code is never persisted; LAN has no TLS and is never the default. |
| **One-click self-test (`10.0.0`)** | **Settings → Run Quick Self-Test** calls eight real REST endpoints and reports `SELFTEST_PASS` with per-check detail; E2E verifies it in the browser alongside 12 workflows and a fresh screenshot. |
| **Real-ESRGAN 4x ONNX (`hcsinfer`)** | Fixed `V9.5-F-007`: `hcsinfer upscale` and `hcsinfer image --upscale *.onnx` now dispatch `.onnx` super-resolution models (`real_esrgan_x4.onnx`, tiled 4x inference via `.venv` `onnxruntime`) with fail-closed dimension checks (`512x512 -> 2048x2048` verified). |
| **SHWTY Mobile Vision->VLM->SSE & Voice** | `POST /api/v1/mobile/vision` supports bounded in-memory frame intake + optional local `SmolVLM2-500M` (`llama-mtmd-cli`) summary (`"analyze":true`), wired via Studio `#pinMobile` into `POST /api/v1/agent/stream` (`"include_mobile_frame":true`). Headless SDK 35 APK adds UDP discovery, 64 KiB vision frame upload, and Push-to-Talk Voice -> `whisper-cli` STT. |
| **Silicon-Valley Studio UI/UX** | Dark-glass cockpit with instant **EN / DE / FR** switching, a live light/dark theme toggle, Zero-Knowledge preset cards, responsive reflow verified from `390x844` mobile & `640x400@2x` zoom up to `1440px`, keyboard traversal (40 focusables), and 9 sections. |
| **Live animated Vulkan + CPU shaders** | `plasma_rgba_u32` compute animation driven through `POST /api/v1/visuals/frame` with real dispatch-time, Mpixel/s and backend (`Vulkan` vs `CPU`) telemetry streamed to the Studio canvas. |
| **Built-in Agent IDE** | Workspace tree, file viewer, bounded tool runner, context pins, collapsible **Sequential Thinking**, and real `text/event-stream` (`POST /api/v1/agent/stream`) with System-One JEV routing. |
| **Train & RSI tab** | Visual SD-Turbo/VLM/ESRGAN pipeline, a **Self-Healing RSI Loop** with a live **Auto-RSI after task** toggle, TIES-DARE/SLERP merge selection, and a training-loss chart. |
| **Opt-in LAN mode** | `hcsbridge-rest --lan` binds off loopback only on explicit opt-in, requires a 6-digit pairing code exchanged once for the bearer token, and answers `HCSUDA-DISCOVER` UDP probes on `--discovery-port` (default `8711`). Loopback stays the default. |
| **Dual installers + wheel + APK** | `HCSUDA-v10.2.0-rc.3-Setup-x64-Vulkan.exe`, `HCSUDA-v10.2.0-rc.3-Setup-x64-CPU.exe`, `hcsuda-10.2.0rc3-py3-none-any.whl`, `SHWTY-Mobile-v10.2.0-rc.3.apk`, each with a `.sha256` digest and CycloneDX SBOM. |
| **V11/V12 inference contracts (`rc.3`, additive)** | LoopCD reference math/capability probe, one inference-adapter registry, RSI 2.0 integrity, corpus harvest, bounded distillation and training-free image recycling, all with regression suites. Native REST and Python catalogs now agree field-for-field; version/provider/model remain `unverified`, cancel `declared_only`, and a candidate checkpoint is never promoted to runtime support. Experimental surfaces remain Tier A. |
| **Fresh raw benchmark evidence (`rc.3`)** | `hcsbench --json` now exports chronological per-repetition `samples_ms` (5 warm-ups + 30 reps); README table is regenerated from new Radeon 680M / Ryzen 7 7735HS JSON captured for this RC. |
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
| `vecadd_f32` | `n=1048576` | **0.2748 ms** (45.79 GB/s) | 1.1702 ms (10.75 GB/s) | **4.26x** |
| `scale_f32` | `n=1048576` | **0.2318 ms** (36.19 GB/s) | 1.1050 ms (7.59 GB/s) | **4.77x** |
| `reduce_sum_f32` | `n=1048576, g=256` | **0.1633 ms** (25.68 GB/s) | 1.1070 ms (3.79 GB/s) | **6.78x** |
| `dot_f32` | `n=1048576, g=256` | **0.2690 ms** (31.18 GB/s) | 1.1665 ms (7.19 GB/s) | **4.34x** |
| `matmul_f32` | `256x256x256` | **0.1775 ms** (4.43 GB/s) | 1.8213 ms (0.43 GB/s) | **10.26x** |
| `gemm_f32` | `256x256x256` | **0.3407 ms** (2.31 GB/s) | 2.9577 ms (0.27 GB/s) | **8.68x** |
| `scan_f32` | `n=1048576, g=256` | **0.3029 ms** (27.69 GB/s) | 1.0423 ms (8.05 GB/s) | **3.44x** |
| `transpose_f32` | `256x256` | **0.0907 ms** (5.78 GB/s) | 1.0140 ms (0.52 GB/s) | **11.18x** |

Raw JSON (fresh run on 2026-12-07 for this RC, 5 warm-ups + 30 measured repetitions, all rows `verified:true` and 30 chronological `samples_ms` values): [`radeon680m-2026-12-07-v10rc3.json`](benchmarks/baselines/radeon680m-2026-12-07-v10rc3.json) and
[`ryzen7735hs-cpu-2026-12-07-v10rc3.json`](benchmarks/baselines/ryzen7735hs-cpu-2026-12-07-v10rc3.json).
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

- **Opt-in LAN host:** start the host with `hcsbridge-rest --lan` (or the **HCSUDA Phone Connect** desktop shortcut); it prints a 6-digit pairing code and answers `HCSUDA-DISCOVER` UDP probes on `--discovery-port` (default `8711`). Studio → Settings → Phone Connect shows the same live code, port and bind address.
- **Discover, pair, chat, vision & voice:** `SHWTY-Mobile-v10.2.0-rc.3.apk` discovers the host on the LAN, pairs with the code, calls `/api/v1/mobile/status`, streams SSE chat from `/api/v1/agent/stream`, uploads a 64 KiB-bounded app-window PNG/JPEG frame to `/api/v1/mobile/vision`, and captures bounded 16 kHz mono PCM16 Push-to-Talk voice to `/api/v1/mobile/voice` (host `whisper-cli` STT).
- **Local-first:** loopback stays the default; LAN mode has **no TLS** and exposes no arbitrary shell. Vision frames stay in process memory (no disk write, no remote upload) and have no VLM/prompt injection yet; no physical Android device has been tested yet — see [Known Limitations](docs/KNOWN_LIMITATIONS.md).

---

## Visual Proof Gallery

Captured from `hcsbridge-rest` Studio on `main` **V13** at 1440×900, 1280×800 and `390×844` mobile emulation (`docs/screenshots/v13/*.png`, incl. `route-sweep.json` and `e2e-workflows.json`). The V13 UI suites all pass: a11y `19 checks`, routes `9/9`, keyboard `40 focusables`, E2E `12 workflows`.

| Studio overview (V13, 1440×900) | Android SHWTY Mobile (V13) |
| :---: | :---: |
| ![Studio overview](docs/screenshots/v13/studio-overview-1440x900.png) | ![SHWTY Mobile](docs/screenshots/v13/android-emulator-chat.png) |
| **Live Shaders & CPU** | **Train & RSI Loop** |
| ![Live shaders](docs/screenshots/v13/route-visuals-tab-1280x800.png) | ![Train & RSI](docs/screenshots/v13/route-train-tab-1280x800.png) |
| **CUDA Migration** | **Quick Self-Test** |
| ![CUDA migration](docs/screenshots/v13/route-migrate-1280x800.png) | ![Quick self-test](docs/screenshots/v13/studio-selftest-1280x800.png) |
| **Mobile reflow (390×844)** | **200 % zoom reflow (640×400)** |
| ![Mobile reflow](docs/screenshots/v13/studio-mobile-390x844.png) | ![Zoom reflow](docs/screenshots/v13/studio-200pct-zoom-640x400.png) |

---

## Quick Start

### 0. All-in-one local setup from a checkout (`install.bat`)

```bat
install.bat
```

The batch builds the Release installer from source if no artifact is present, installs HCSUDA
per-user, creates the four Desktop/Start Menu shortcuts, copies the current
`SHWTY-Mobile-v10.2.0-rc.3.apk` to your Desktop and opens HCSUDA Studio in the default browser. Use
`HCSUDA_NO_OPEN=1` to suppress opening the browser and `HCSUDA_TEST_LOCAL` /
`HCSUDA_TEST_ROAMING` / `HCSUDA_TEST_DESKTOP` to redirect the install into a sandbox. Verified by
`powershell -File tests\installer\test_local_install_bat.ps1` → `LOCAL_INSTALL_BAT_PASS
desktop_shortcuts=4 apk_digest_match=true`.

### 1. Windows single-file installers

1. Download `HCSUDA-v10.2.0-rc.3-Setup-x64-Vulkan.exe` (Vulkan) or `HCSUDA-v10.2.0-rc.3-Setup-x64-CPU.exe`
   together with the matching `.sha256` from [Releases](https://github.com/timfromhcs/HCSUDA/releases).
2. Verify it: `Get-FileHash HCSUDA-v10.2.0-rc.3-Setup-x64-Vulkan.exe -Algorithm SHA256`.
3. Run it. It installs per-user binaries to `%LOCALAPPDATA%\Programs\HCSUDA`, runs hardware
   auto-detection, and touches no system driver, loader or ICD file.
4. Double-click the new **HCSUDA Studio** desktop shortcut: it starts the loopback service and
   opens the real Studio in your default browser automatically. Use **HCSUDA Phone Connect**
   instead when you want to pair the phone (explicit LAN opt-in). `HCSUDA Doctor` and `HCSUDA Coder`
   are also on the desktop. Uninstall removes all four shortcuts.
5. In Studio open **Settings → Phone Connect** to see the live 6-digit pairing code (LAN mode only),
   then use **Run Quick Self-Test** to verify version, devices, memory, adapters, LoopCD and RSI
   through real API calls.

### 2. Build from source (Windows 11 x64, MSVC + CMake)

```powershell
cmake --preset windows-tests
cmake --build --preset windows-tests --parallel
ctest --preset windows-tests --output-on-failure
# CPU-only: cmake --preset windows-cpu-only ; cmake --build --preset windows-cpu-only --parallel
```

### 3. Python wheel

```powershell
pip install hcsuda-10.2.0rc3-py3-none-any.whl
python -c "import hcsuda; print(hcsuda.__version__)"
```

### 4. Studio, shaders and Android

```powershell
# Local Studio (loopback only) — add --open-browser to launch the browser too
build/windows-tests/RelWithDebInfo/hcsbridge-rest.exe --open-browser
# Opt-in LAN mode for SHWTY Mobile (prints a 6-digit pairing code; shown in Studio)
build/windows-tests/RelWithDebInfo/hcsbridge-rest.exe --lan --open-browser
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
| `hcsbench` | Reproducible Vulkan & CPU kernel benchmarks with median/p10/p90, chronological raw per-repetition samples and JSON export. |
| `hcsport` / `hcscc` | CUDA-source migration analyzer and HCSIR → GLSL/SPIR-V compiler. |
| `hcsbridge-rest` / `hcsbridge-mcp` | Loopback REST API ([`docs/api/openapi.json`](docs/api/openapi.json), 37 paths) and local MCP server. |

---

## Verification & Release Artifacts

- **Full 6-preset sweep for `10.2.0-rc.3` (2026-12-07, reference machine, V19/V20):** `windows-tests` `7/7` CTest, **256/256 tests, 0 failed** (incl. 4 new V19-006 bitwise tests); `windows-validation` `7/7`; `windows-release` `7/7`; `windows-cpu-only` `7/7`; `linux-cpu` `2/2` (224 passed, 0 failed, GCC/WSL). **Rust workspace: 48 tests green**, `cargo clippy -D warnings` clean, `cargo fmt --check` clean. Real end-to-end: Rust FFI smoke dispatches built-in `vecadd_f32` through `hcsuda_shim.dll` on the Radeon 680M Vulkan device — 64/64 values correct. Skips are explicit symlink/backend cases, not failures. (Historical 10.0.0-rc.4 sweep 2026-12-04: `windows-tests` 248/251 `7/7`, `windows-validation` 248/251 `7/7`, `windows-release` 248/251 `7/7`, `windows-analyze` 248/251 `7/7`, `windows-cpu-only` 217/246 `7/7`, `linux-cpu` 220/246 `2/2`.)
- **Interface contracts (same commit):** `OPENAPI_LIVE_ROUTES_PASS covered=37/37`; `REST_HTTP_FRAMING_PASS`, `MCP_HTTP_LOOPBACK_PASS`, `MCP_HTTP_LOCAL_CLIENT_PASS`, `REST_TRANSLATION_JOBS_PASS`; `LOOPCD_CANDIDATE_GATE_PASS` (a candidate file is never runtime LoopCD support); `PYTHON_NATIVE_ADAPTER_CONTRACT_AGREE_PASS scenarios=2 adapters=7`; seven V11/V12 Python suites green. Adapter version/provider/model are reported `unverified` and cancellation `declared_only` — no engine-version or quality proof is implied.
- **Desktop / phone / one-click test (rc.4):** `SETUP_EXE_PASS ... desktop_shortcuts=4` for both installers (targets `--open-browser` and `--lan --open-browser` verified, shortcuts removed on uninstall); `OPEN_BROWSER_PHONE_STATUS_PASS scenarios=2` (loopback and LAN, 6-digit code only in LAN mode); `hcs_ui_e2e` 12/12 workflows including the browser **Quick Self-Test** (`SELFTEST_PASS`, 8 real endpoints) and the Phone Connect panel. No physical phone has been tested; LAN has no TLS.
- **Android local chat / emulator proof:** `docs/v12/ANDROID_EMULATOR_EVIDENCE.md` (chat answer, `SELFTEST_PASS`, 2-cycle RSI checkpoint, API-35 x86_64 emulator screenshot), `docs/v12/ANDROID_MODEL_PROVENANCE.md` (Apache-2.0 model + MIT runtime hashes), `scripts/download_android_assets.py`. No physical phone, no release-signed APK, image/training are demos.
- **Fresh benchmarks (2026-12-07):** 5 warm-ups + 30 measured repetitions per kernel on both backends, `verified:true`, raw chronological `samples_ms` in the linked JSON; table regenerated by `scripts/generate_v9_bench_table.py` and checked by `scripts/check_bench_table.py`. Vulkan timing is `wall_clock_submit_and_wait`, **not** GPU timestamp time; speedup is CPU median / Vulkan median.
- **Release artifacts (all accompanied by `.sha256` sidecars and `SHA256SUMS-v10.2.0-rc.3.txt` in [Releases](https://github.com/timfromhcs/HCSUDA/releases) and [`docs/release/RELEASE_NOTES.md`](docs/release/RELEASE_NOTES.md)):**
  - `HCSUDA-v10.2.0-rc.3-Setup-x64-Vulkan.exe` (Vulkan payload, unsigned)
  - `HCSUDA-v10.2.0-rc.3-Setup-x64-CPU.exe` (CPU-only payload, unsigned)
  - `hcsuda-10.2.0rc3-py3-none-any.whl` (pure-Python fallback)
  - `SHWTY-Mobile-v10.2.0-rc.3.apk` (Android SDK 35, debug-signed)
- **Install test:** per-user install → `hcsdoctor --json` → reinstall (user data preserved) → uninstall,
   with the system `vulkan-1.dll` hash unchanged and all four desktop shortcuts checked (`tests/installer/test_setup_exe.ps1`).
- **One-command local setup:** `install.bat` builds if needed, installs, places the APK on the
   Desktop, creates four shortcuts and opens Studio; sandboxed run
   (`tests/installer/test_local_install_bat.ps1`) → `LOCAL_INSTALL_BAT_PASS desktop_shortcuts=4
   apk_digest_match=true opened=suppressed`. This is a repo convenience script; the published
   installer payload itself is unchanged.
- **Signing:** the Windows installers are **unsigned** (no Authenticode certificate; blocker A1).
- **Evidence index:** [`docs/v10/V10_MASTERPLAN.md`](docs/v10/V10_MASTERPLAN.md) · [`docs/v9/EVIDENCE_INDEX.md`](docs/v9/EVIDENCE_INDEX.md) ·
  [Claims ledger](docs/v9/CLAIMS_LEDGER.md) · [Status](docs/v9/STATUS.md).

---

## Documentation

- [V13 Masterplan](docs/v13/V13_MASTERPLAN.md) · [V13 status](docs/v13/STATUS.md) · [V13 UI design system](docs/v13/UI_REDESIGN_SPEC.md) · [V13 evidence index](docs/v13/EVIDENCE_INDEX.md) · [V13 failures](docs/v13/FAILURES.md)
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
