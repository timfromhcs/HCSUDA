<div align="center">

# HCSUDA

### HCS Unified Compute Runtime · `v9.5.0-rc.1`

**Portable Vulkan 1.4 & CPU AVX2/FMA GPU Compute Runtime · From-Scratch Dense & MoE Training · Local AI Inference & Agentic CLI**

*Made with love by HCSMedia & timfromhcs*

[![Release](https://img.shields.io/github/v/release/timfromhcs/HCSUDA?label=release&color=00d4ff)](https://github.com/timfromhcs/HCSUDA/releases/tag/v8.0.0)
[![License: MIT](https://img.shields.io/badge/License-MIT-green.svg)](LICENSE)
[![Platform](https://img.shields.io/badge/Windows%2011%20x64-Vulkan%201.4%20%7C%20CPU%20AVX2-blueviolet)](#architecture)
[![CTest](https://img.shields.io/badge/CTest-223%2F225%20HCS%20Tests-brightgreen)](docs/TEST_MATRIX.md)
[![CI](https://img.shields.io/github/actions/workflow/status/timfromhcs/HCSUDA/ci.yml?branch=main&label=CI)](https://github.com/timfromhcs/HCSUDA/actions/workflows/ci.yml)

[Quick Start](#quick-start) · [Architecture](#architecture) · [Benchmarks](#measured-benchmarks) · [Proof Gallery](#visual-proof-gallery) · [CLI & APIs](#cli-tools--developer-interfaces) · [Documentation](#documentation)

</div>

---

**HCSUDA** offers a **Vulkan-based, cross-vendor compute runtime with an expanding CUDA-source migration and compatibility layer**, paired with a local AI, training, and developer platform (`Dense` and `Mixture-of-Experts` from-scratch training, Flux-distilled image generation, `QLoRA`, `VLM`, `TTS/STT`, `hcscoder` agentic CLI, OpenAPI 3.1 REST bridge, and MCP server) delivered in a single self-contained Windows user-mode installer (`HCSUDA-Setup-x64.exe`).

> [!IMPORTANT]
> **Truthful Compatibility & Non-Affiliation Notice**  
> HCSUDA is an independent **user-mode** compute runtime built on top of standard Vulkan ICDs and CPU fallbacks. It does **not** install or replace kernel-mode GPU drivers (`vulkan-1.dll`, `nvcuda.dll`, or vendor drivers), and it is **not** a universal CUDA binary (`CUBIN`/`SASS`) emulator. CUDA is a trademark of NVIDIA Corporation; HCSUDA is not affiliated with or endorsed by NVIDIA, AMD, or Khronos. See [Known Limitations](docs/KNOWN_LIMITATIONS.md) and the [CUDA Compatibility Matrix](docs/compatibility/cuda-api-matrix.md) for exact support tiers.

---

## Table of Contents

- [Highlights in v8.0.0](#highlights-in-v800)
- [Core Capabilities](#core-capabilities)
- [Architecture](#architecture)
- [From-Scratch Training & Evaluation Gate](#from-scratch-training--evaluation-gate)
- [Measured Benchmarks](#measured-benchmarks)
- [Visual Proof Gallery](#visual-proof-gallery)
- [Quick Start](#quick-start)
- [CLI Tools & Developer Interfaces](#cli-tools--developer-interfaces)
- [Verification & Release Artifacts](#verification--release-artifacts)
- [Documentation](#documentation)
- [External Boundaries & License](#external-boundaries--license)

---

## Highlights in `v8.0.0`

| Area | What Changed in `v8.0.0` |
|---|---|
| **From-Scratch Dense & MoE LLMs** | Native C++/Vulkan & Python training from random initialization on custom or generated JSONL datasets (`--arch dense` / `--arch moe --experts 4 --top-k 2`). |
| **Flux-Distilled Image Generator** | `FluxDistilledGenerator` trains from random noise against locally generated Flux teacher images and exports quantized `Q8_0` (`HCSQ8V1`) checkpoints. |
| **Before-vs-After Eval Gate** | [`scripts/eval_v8_models.py`](scripts/eval_v8_models.py) promotes compact quantized checkpoints into [`models/trained/`](models/trained/) only when held-out metrics strictly beat the untrained baseline. |
| **Unified Diffusion Routing** | [`inference_runtime.cpp`](src/inference/runtime/inference_runtime.cpp) automatically routes single-file checkpoints (`-m`, e.g. `sd_turbo-f16-q8_0.gguf`) vs. split DiT models (`--diffusion-model`, e.g. Flux) while preserving 1:1 input dimensions on edits. |
| **Pure-English Documentation** | Complete `README.md` rewrite following GitHub best practices, with Mermaid diagrams, fresh `v8.0.0` Radeon 680M benchmarks, and verified local outputs. |

---

## Core Capabilities

- **Portable Compute Runtime (`HCS-Core`):** Stable C ABI (`include/hcsuda/hcsuda.h`) and C++20 API (`include/hcsuda/hcsuda.hpp`) with `HDevice`, `HFlow`, `HEvent`, `HGraph`, `HMemoryPool`, and `HCSIR` -> GLSL -> SPIR-V lowering (`hcscc`).
- **UMA-Aware Memory Management:** Queries `VK_EXT_memory_budget` and enforces conservative user-configurable caps without overcommitting integrated GPU/system memory; treats HDDs strictly as persistent model storage (`HddRamStreamBuffer`).
- **CUDA-Source Migration (`hcsport`):** Translates a tested subset of CUDA C++ kernels and reports `Native`, `Supported via Vulkan`, `Translated`, `Experimental`, or `Unsupported` status transparently.
- **Local AI & Agentic Stack:** Integrated adapters for `llama.cpp` (LLM & `SmolVLM` VLM), `stable-diffusion.cpp` (Flux, SD-Turbo, Video), `ONNX Runtime` (`Piper` TTS), `whisper.cpp` (STT), and the `hcscoder` local coding agent CLI.
- **Developer Bridges:** Authenticated localhost REST API (`OpenAPI 3.1`) and 12-tool Model Context Protocol server (`MCP 2025-11-25` over stdio).

---

## Architecture

### System Layers

```mermaid
flowchart TB
    UI["Desktop & CLI Layer<br/>hcscoder · hcsuda · hcsinfer · hcsbench · hcsdoctor · hcsport"]
    BRIDGE["Local Service & Bridges<br/>HCSBridge REST (OpenAPI 3.1) · HCSBridge MCP (stdio JSON-RPC 2.0)"]
    CORE["HCS-Core Runtime (C++20 / Stable C ABI)<br/>HCSIR · HCS-PIR · HDevice · HFlow · HEvent · HGraph · HMemoryPool"]
    TRN["Training & Migration<br/>Dense / MoE Scratch · QLoRA · Image Distill · HCSCC (GLSL->SPIR-V) · HCSPORT"]
    INF["Local Inference Adapters<br/>llama.cpp (LLM/VLM) · stable-diffusion.cpp (Flux/SD/Video) · ONNX TTS"]
    VK["Vulkan 1.4 Compute Backend<br/>SPIR-V Pipelines · VK_EXT_memory_budget · UMA Caps"]
    CPU["CPU Fallback Backend<br/>Runtime CPUID Dispatch (Scalar + AVX2/FMA) · Thread Pool"]

    UI --> BRIDGE
    UI --> CORE
    BRIDGE --> CORE
    TRN --> CORE
    INF --> CORE
    CORE --> VK
    CORE --> CPU
```

### From-Scratch Training & Evaluation Gate

```mermaid
flowchart LR
    DATA["Custom / Synthetic JSONL<br/>& Flux Teacher Images"] --> TRAIN["From-Scratch Trainer<br/>Dense · MoE (Top-k) · Image-Gen"]
    TRAIN --> QUANT["Q8_0 Quantizer<br/>(HCSQ8V1 .bin)"]
    QUANT --> GATE{"Before vs. After<br/>Benchmark Gate<br/>(after > before?)"}
    GATE -- Pass --> REPO["Promoted to<br/>models/trained/"]
    GATE -- Fail --> DISCARD["Discarded<br/>(Not Committed)"]
```

---

## From-Scratch Training & Evaluation Gate

All runs were executed locally on `2026-12-01` and gated via [`scripts/eval_v8_models.py`](scripts/eval_v8_models.py) ([`benchmarks/baselines/v8-eval-gate.json`](benchmarks/baselines/v8-eval-gate.json)):

| Model / Architecture | Training Setup | Before (Untrained) | After (`Q8_0` Quantized) | Size | Gate |
|---|---|---|---|---|---|
| **Dense Scratch LLM** (`DenseTinyLLM`, 495k params) | Random init + `hcsuda_agent_dataset.jsonl` (60 steps) | Loss `5.7144` · Acc `0.00%` | Loss **`2.5889`** · Acc **`29.41%`** | `496 KB` | **PASS** (in `models/trained/`) |
| **MoE Scratch LLM** (`MoeTinyLLM`, 4 experts, top-2, 429k params) | Random init + `hcsuda_agent_dataset.jsonl` (60 steps) | Loss `5.6972` · Acc `1.18%` | Loss **`2.3282`** · Acc **`32.55%`** | `430 KB` | **PASS** (in `models/trained/`) |
| **Flux-Distilled Image Gen** (`FluxDistilledGenerator`) | Random noise on `flux-generated.png` & `flux-edited.png` (80 steps) | MSE `0.114538` · PSNR `9.41 dB` | MSE **`0.004579`** · PSNR **`23.39 dB`** | `8.05 MB` | **PASS** (local `logs/v8-trained/`) |
| **Native C++ Vulkan Scratch (`train-scratch --arch moe`)** | Random init + JSONL on AMD Radeon 680M Vulkan (20 steps) | Loss `0.029115` | Loss **`0.029114`** (`144.34 ms`) | — | **PASS** (`hcsuda.exe`) |

---

## Measured Benchmarks

Measured on **Windows 11 Pro 10.0.26200**, **AMD Ryzen 7 7735HS** (8C/16T, AVX2/FMA), **AMD Radeon 680M** (RDNA 2 UMA, Driver `32.0.21043.12001`, Vulkan `1.4.315`), `50` iterations per kernel (`hcsbench.exe --iters 50 --json`):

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

Raw JSON baselines: [`radeon680m-2026-12-01-v9.json`](benchmarks/baselines/radeon680m-2026-12-01-v9.json) and [`ryzen7735hs-cpu-2026-12-01-v9.json`](benchmarks/baselines/ryzen7735hs-cpu-2026-12-01-v9.json). Values are regenerated by `scripts/generate_v9_bench_table.py`; Vulkan timing is `wall_clock_submit_and_wait`, not GPU timestamp time. The speedup column is CPU median / Vulkan median.

---

## Visual Proof Gallery

All images below were generated or distilled locally on the reference AMD Radeon 680M (Vulkan):

| `sd_turbo-f16-q8_0.gguf` (512x512, Vulkan) | From-Scratch Generator (Trained on Flux Teachers) |
| :---: | :---: |
| ![SD-Turbo Local Vulkan Render](docs/screenshots/v8-sdturbo.png) | ![From-Scratch Flux-Distilled Image](docs/screenshots/v8-scratch-image-gen.png) |
| **Flux Local Generation** | **Flux 1:1 Image Edit** |
| ![Flux Generated](docs/screenshots/flux-generated.png) | ![Flux Edited](docs/screenshots/flux-edited.png) |

---

## Quick Start

### 1. Windows Installer (`HCSUDA-Setup-x64.exe`)

1. Download `HCSUDA-Setup-x64.exe` and `HCSUDA-Setup-x64.exe.sha256` from [GitHub Releases](https://github.com/timfromhcs/HCSUDA/releases/tag/v8.0.0).
2. Verify the SHA-256 checksum (`Get-FileHash HCSUDA-Setup-x64.exe -Algorithm SHA256`).
3. Run the installer. It installs user-mode binaries to `%LOCALAPPDATA%\Programs\HCSUDA`, runs hardware auto-detection (`hardware-profile.json`), and never modifies system GPU drivers.

### 2. Build from Source (Windows 11 x64, MSVC + CMake)

```powershell
cmake --preset windows-tests
cmake --build --preset windows-tests --parallel
ctest --preset windows-tests --output-on-failure
```

### 3. Python Package

```powershell
pip install hcsuda
python -c "import hcsuda; print(hcsuda.__version__, hcsuda.platform_info())"
```

### 4. From-Scratch Training & Local Inference Examples

```powershell
# Native C++ Vulkan MoE from-scratch training on custom JSONL
hcsuda.exe train-scratch --arch moe --experts 4 --top-k 2 --steps 20 --data logs/hcsuda_agent_dataset.jsonl

# Python Karpathy-style Dense / MoE / Flux-distilled Image-Gen + Before/After eval gate
python scripts/hcs_train_suite.py moe-llm --data logs/hcsuda_agent_dataset.jsonl --steps 60
python scripts/hcs_train_suite.py image-gen --steps 80 --out-img docs/screenshots/v8-scratch-image-gen.png
python scripts/eval_v8_models.py

# Local SD-Turbo image generation on Vulkan
hcsuda.exe image --model D:\HCSModels\diffusion\turbo\sd_turbo-f16-q8_0.gguf --prompt "futuristic glass GPU compute lab" --width 512 --height 512 --steps 4 --cfg 1.0
```

---

## CLI Tools & Developer Interfaces

| Tool | Purpose |
|---|---|
| `hcsuda` / `hcsinfer` | Unified compute, inference (`llm`, `image`, `vlm`, `video`, `stt`, `tts`, `agent`, `agent-bench`), quantization (`quantize`, `stream-quant`), and training (`train`, `qlora-train`, `train-scratch`, `autoresearch`, `finetune`, `lora-merge`). |
| `hcscoder` | Interactive & one-shot (`-p`) local coding agent CLI with automatic `hcsbridge-rest` startup and tool execution. |
| `hcsdoctor` | Hardware, Vulkan capability, UMA memory budget, and ICD diagnostics (`--json`). |
| `hcsbench` | Reproducible Vulkan & CPU kernel benchmark suite with median/p10/p90 timings and JSON export. |
| `hcsport` / `hcscc` | CUDA C++ migration analyzer and HCSIR-to-GLSL/SPIR-V compiler. |
| `hcsbridge-rest` / `hcsbridge-mcp` | Localhost OpenAPI 3.1 REST API (`docs/api/openapi.json`) and 12-tool MCP server (`2025-11-25`). |

---

## Verification & Release Artifacts

- **Test Suite (`windows-tests`, `2026-12-01`):** `7/7` CTest targets passed; **243/246** tests, 3 skips, 0 failed (`windows-validation` 7/7, `windows-analyze` 7/7, `windows-release` 7/7; `windows-cpu-only` 7/7 and `linux-cpu` 2/2, whose unit counts (`207/236`, `210/236`) are from the pre-RSI-fix `V9-065` sweep and are re-measured in the V9.5 final sweep).
- **Cloud CI:** **9/9** jobs passing on `main` + **3/3** cross-platform Python wheel builds (`ubuntu-latest`, `macos-latest`, `windows-latest`).
- **Installer (`HCSUDA-Setup-x64.exe`):** Unsigned user-mode single-file installer, `2,683,904` bytes, SHA-256 `39c66a1845106072a2e1a20e98ac7225fea26d83df7ede376da0250bdbde7f1a` (`ARTIFACT_PASS`, `INSTALLER_TEST_PASS`, `UPGRADE_TEST_PASS`).
- **Python Wheel:** `hcsuda-9.0.0rc1-py3-none-any.whl` (`3,252` bytes).

---

## Documentation

- [Masterplan V8](docs/MASTERPLAN_V8_STABLE.md)
- [Release Notes (`v8.0.0`)](docs/release/RELEASE_NOTES.md)
- [Test Matrix](docs/TEST_MATRIX.md)
- [Stable Gate Status](docs/release/STABLE_GATE_STATUS.md)
- [CUDA Compatibility Matrix](docs/compatibility/cuda-api-matrix.md)
- [Known Limitations](docs/KNOWN_LIMITATIONS.md)
- [Security Policy](SECURITY.md) · [Contributing](CONTRIBUTING.md) · [Third-Party Notices](THIRD_PARTY_NOTICES.md)

---

## External Boundaries & License

- **External Owner Blockers ([`docs/release/EXTERNAL_BLOCKERS.md`](docs/release/EXTERNAL_BLOCKERS.md)):**
  - **A1:** OV/EV Authenticode code-signing certificate is not configured (installer is unsigned, verified via SHA-256).
  - **A2:** Clean disposable Windows 11 VM validation has not been executed locally.
  - **A3:** Physical Intel Arc and NVIDIA GeForce/RTX hardware runs have not been executed locally (hardware QA covers AMD Ryzen 7 7735HS + Radeon 680M and CPU-only).
- **License:** Released under the [MIT License](LICENSE). See [NOTICE](NOTICE) and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
