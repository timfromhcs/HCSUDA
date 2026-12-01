# HCSUDA `v8.0.0` — HCS Unified Compute Runtime

> **Made with love by HCSMedia & timfromhcs**  
> **Portable Vulkan 1.4 & CPU AVX2/FMA GPU Compute Runtime · From-Scratch Dense & MoE Training · Local LLM, VLM, Diffusion, TTS/STT & Agentic CLI**

[![Version](https://img.shields.io/badge/version-v8.0.0-00d4ff)](https://github.com/timfromhcs/HCSUDA/releases/tag/v8.0.0)
[![License: MIT](https://img.shields.io/badge/License-MIT-green.svg)](LICENSE)
[![Platform](https://img.shields.io/badge/Windows%2011%20x64-Vulkan%201.4%20%7C%20CPU%20AVX2-blueviolet)](#architecture)
[![Tests](https://img.shields.io/badge/CTest-223%2F225%20HCS%20Tests-brightgreen)](docs/TEST_MATRIX.md)

**HCSUDA** offers a **Vulkan-based, cross-vendor compute runtime with an expanding CUDA-source migration and compatibility layer**, paired with a local AI & from-scratch training suite (`Dense` & `MoE` transformers, Flux-distilled image generation, `QLoRA`, `VLM`, `TTS/STT`, `hcscoder` agent CLI, REST API, and MCP server) packaged in a single self-contained Windows installer (`HCSUDA-Setup-x64.exe`).

> [!IMPORTANT]
> **Truthful Compatibility & Scope Notice (Non-Affiliation):**  
> HCSUDA is an independent user-mode compute runtime built on top of standard Vulkan ICDs and CPU fallbacks. It does **not** install or replace kernel-mode GPU drivers (`vulkan-1.dll`, `nvcuda.dll`, or vendor drivers), and it is **not** a universal CUDA binary (`CUBIN`/`SASS`) emulator. CUDA is a trademark of NVIDIA Corporation; HCSUDA is not affiliated with or endorsed by NVIDIA, AMD, or Khronos. See [Known Limitations](docs/KNOWN_LIMITATIONS.md) and the [CUDA Compatibility Matrix](docs/compatibility/cuda-api-matrix.md) for exact support tiers.

---

## Table of Contents

1. [What's New in v8.0.0](#whats-new-in-v800)
2. [Architecture](#architecture)
3. [From-Scratch Training & Before-vs-After Evaluation Gate](#from-scratch-training--before-vs-after-evaluation-gate)
4. [Measured Benchmarks (AMD Ryzen 7 7735HS + Radeon 680M)](#measured-benchmarks-amd-ryzen-7-7735hs--radeon-680m)
5. [Local AI & Visual Proof Gallery](#local-ai--visual-proof-gallery)
6. [Quick Start](#quick-start)
7. [CLI Tools & Developer Interfaces](#cli-tools--developer-interfaces)
8. [Verification & Release Artifacts](#verification--release-artifacts)
9. [Documentation & External Boundaries](#documentation--external-boundaries)

---

## What's New in `v8.0.0`

- **Karpathy-Style From-Scratch Training (Dense & Mixture-of-Experts):**
  - Native C++/Vulkan & Python (`scripts/hcs_train_suite.py`) training from **random initialization** on custom or generated JSONL datasets (`--arch dense` and `--arch moe --experts 4 --top-k 2`).
  - **Image Generator Trained From Random Noise on Flux Teachers:** `FluxDistilledGenerator` trains from scratch against real locally generated Flux images (`docs/screenshots/flux-generated.png` and `flux-edited.png`) and exports compact `Q8_0` (`HCSQ8V1`) checkpoints.
- **Strict Before-vs-After Benchmark Gate (`scripts/eval_v8_models.py`):**
  - Compact quantized checkpoints are only promoted into [`models/trained/`](models/trained/) when held-out evaluation loss and accuracy strictly beat the untrained baseline.
- **Unified Diffusion Routing (`sd-cli` `-m` vs. `--diffusion-model`):**
  - `src/inference/runtime/inference_runtime.cpp` automatically detects single-file checkpoints (e.g., `sd_turbo-f16-q8_0.gguf` via `-m`) vs. split DiT architectures (e.g., Flux via `--diffusion-model`, `--llm`, `--vae`) and preserves 1:1 input image dimensions on `--init-img` edits.
- **Pure-English Documentation & Fresh `v8.0.0` Baselines:**
  - Complete rewrite of `README.md` in English with Mermaid architecture/pipeline diagrams, updated `v8.0.0` Radeon 680M + Ryzen 7 7735HS benchmarks, and verified local image/training proofs.
- **Inherited `v7.0.0` Foundation:**
  - `hcscoder` agentic CLI (auto-starts `hcsbridge-rest`), hardware auto-detect installer, 4-bit/8-bit `qlora-train`, built-in `SmolVLM-256M` VLM, `Piper` ONNX TTS, `ImageStudio` transforms, 12-tool MCP server (`2025-11-25`), and Python wheel (`hcsuda-8.0.0-py3-none-any.whl`).

---

## Architecture

### System Layers

```mermaid
flowchart TB
    UI["HCSUDA Studio & CLI<br/>hcscoder · hcsuda · hcsinfer · hcsbench · hcsdoctor · hcsport"]
    SVC["Local Service & Bridges<br/>HCSBridge REST (OpenAPI 3.1) · HCSBridge MCP (stdio JSON-RPC 2.0)"]
    CORE["HCS-Core Runtime (C++20 / Stable C ABI)<br/>HCSIR · HCS-PIR · HDevice · HFlow · HEvent · HGraph · HMemoryPool"]
    TRN["Training & Migration<br/>Dense / MoE Scratch · QLoRA · Image Distill · HCSCC (GLSL->SPIR-V) · HCSPORT"]
    VK["Vulkan 1.4 Compute Backend<br/>SPIR-V Pipelines · VK_EXT_memory_budget · UMA Caps"]
    CPU["CPU Fallback Backend<br/>Runtime CPUID Dispatch (Scalar + AVX2/FMA) · Thread Pool"]
    INF["Local Inference Adapters<br/>llama.cpp (LLM/VLM) · stable-diffusion.cpp (Flux/SD/Video) · ONNX TTS"]

    UI --> SVC
    UI --> CORE
    SVC --> CORE
    TRN --> CORE
    INF --> CORE
    CORE --> VK
    CORE --> CPU
```

### Training, Evaluation Gate & Inference Pipeline

```mermaid
flowchart LR
    DATA["Synthetic / Custom JSONL<br/>& Flux Teacher Images"] --> TRAIN["From-Scratch Trainer<br/>Dense / MoE (Top-k) / Image-Gen"]
    TRAIN --> QUANT["Q8_0 Quantizer<br/>(HCSQ8V1 .bin)"]
    QUANT --> GATE{"Before vs. After<br/>Eval Gate<br/>(after > before?)"}
    GATE -- Pass --> REPO["Promoted to<br/>models/trained/"]
    GATE -- Fail --> DISCARD["Discarded<br/>(Not Committed)"]
```

---

## From-Scratch Training & Before-vs-After Evaluation Gate

All from-scratch runs were executed locally on `2026-12-01` and verified via [`scripts/eval_v8_models.py`](scripts/eval_v8_models.py) (`benchmarks/baselines/v8-eval-gate.json`):

| Model / Architecture | Training Mode | Before (Untrained) | After (`Q8_0` Quantized) | Artifact Size | Gate Status |
|---|---|---|---|---|---|
| **Dense Scratch LLM** (`DenseTinyLLM`, 495k params) | Random init + `hcsuda_agent_dataset.jsonl` (60 steps) | Loss `5.7144` · Acc `0.00%` | Loss **`2.5889`** · Acc **`29.41%`** | `496 KB` | **PASS** (promoted to `models/trained/`) |
| **MoE Scratch LLM** (`MoeTinyLLM`, 4 experts, top-2, 429k params) | Random init + `hcsuda_agent_dataset.jsonl` (60 steps) | Loss `5.6972` · Acc `1.18%` | Loss **`2.3282`** · Acc **`32.55%`** | `430 KB` | **PASS** (promoted to `models/trained/`) |
| **Flux-Distilled Image Gen** (`FluxDistilledGenerator`) | Random noise on `flux-generated.png` & `flux-edited.png` (80 steps) | MSE `0.114538` · PSNR `9.41 dB` | MSE **`0.004579`** · PSNR **`23.39 dB`** | `8.05 MB` | **PASS** (local `logs/v8-trained/`) |
| **Native C++ Vulkan Scratch (`train-scratch --arch moe`)** | Random init + JSONL on AMD Radeon 680M Vulkan (20 steps) | Loss `0.029115` | Loss **`0.029114`** (`144.34 ms`) | — | **PASS** (`hcsuda.exe`) |

---

## Measured Benchmarks (AMD Ryzen 7 7735HS + Radeon 680M)

Measured on **Windows 11 Pro 10.0.26200**, **AMD Ryzen 7 7735HS** (8C/16T, AVX2/FMA), **AMD Radeon 680M** (RDNA 2 UMA, Driver `32.0.21043.12001`, Vulkan `1.4.315`), `50` iterations per kernel (`hcsbench.exe --iters 50 --json`):

| Kernel | Shape | Radeon 680M (Vulkan) | Ryzen 7 7735HS (CPU) | Speedup (Vulkan / CPU) |
|---|---|---|---|---|
| `vecadd_f32` | `n = 1,048,576` | **0.2825 ms** (`44.54 GB/s`) | 1.0246 ms (`12.28 GB/s`) | **3.63x** |
| `scale_f32` | `n = 1,048,576` | **0.2221 ms** (`37.77 GB/s`) | 1.0661 ms (`7.87 GB/s`) | **4.80x** |
| `reduce_sum_f32` | `n = 1,048,576, g = 256` | **0.1754 ms** (`23.91 GB/s`) | 1.0053 ms (`4.17 GB/s`) | **5.73x** |
| `dot_f32` | `n = 1,048,576, g = 256` | **0.3090 ms** (`27.15 GB/s`) | 1.0357 ms (`8.10 GB/s`) | **3.35x** |
| `matmul_f32` | `256 x 256 x 256` | **0.1845 ms** (`181.87 GFLOP/s`) | 2.2486 ms (`14.92 GFLOP/s`) | **12.19x** |
| `gemm_f32` | `256 x 256 x 256` | **0.3838 ms** (`87.43 GFLOP/s`) | 2.5665 ms (`13.07 GFLOP/s`) | **6.69x** |
| `scan_f32` | `n = 1,048,576, g = 256` | **0.3264 ms** (`25.70 GB/s`) | 1.0427 ms (`8.05 GB/s`) | **3.19x** |
| `transpose_f32` | `256 x 256` | **0.0922 ms** (`5.69 GB/s`) | 0.9650 ms (`0.54 GB/s`) | **10.47x** |

Raw JSON baselines: [`benchmarks/baselines/radeon680m-2026-12-01-v8.json`](benchmarks/baselines/radeon680m-2026-12-01-v8.json) and [`benchmarks/baselines/ryzen7735hs-cpu-2026-12-01-v8.json`](benchmarks/baselines/ryzen7735hs-cpu-2026-12-01-v8.json).

---

## Local AI & Visual Proof Gallery

All images below were generated or captured locally on the reference AMD Radeon 680M (Vulkan):

| `sd_turbo-f16-q8_0.gguf` (512x512, Vulkan) | From-Scratch Generator (Trained on Flux Teachers) |
|---|---|
| ![SD-Turbo Local Vulkan Render](docs/screenshots/v8-sdturbo.png) | ![From-Scratch Flux-Distilled Image](docs/screenshots/v8-scratch-image-gen.png) |

| Flux Local Generation | Flux 1:1 Image Edit |
|---|---|
| ![Flux Generated](docs/screenshots/flux-generated.png) | ![Flux Edited](docs/screenshots/flux-edited.png) |

---

## Quick Start

### 1. Windows Installer (`HCSUDA-Setup-x64.exe`)

Download `HCSUDA-Setup-x64.exe` from the [GitHub Releases](https://github.com/timfromhcs/HCSUDA/releases) page, verify its SHA-256 checksum, and run it. It installs user-mode binaries into `%LOCALAPPDATA%\Programs\HCSUDA`, runs hardware auto-detection (`hardware-profile.json`), and never touches system GPU drivers.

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

---

## CLI Tools & Developer Interfaces

- **`hcsuda.exe` / `hcsinfer.exe`**: Unified compute, inference (`llm`, `image`, `vlm`, `video`, `stt`, `tts`, `agent`, `agent-bench`), quantization (`quantize`, `stream-quant`), and training (`train`, `qlora-train`, `train-scratch --arch dense|moe`, `autoresearch`, `finetune`, `lora-merge`).
- **`hcscoder.exe`**: Interactive and one-shot (`-p`) local coding agent CLI with automatic `hcsbridge-rest` startup and tool execution.
- **`hcsdoctor.exe`**: Hardware, Vulkan capability, UMA memory budget, and ICD diagnostics.
- **`hcsbench.exe`**: Reproducible Vulkan & CPU kernel benchmark suite with median/p10/p90 timings and JSON export.
- **`hcsport.exe` / `hcscc.exe`**: CUDA C++ migration analyzer and HCSIR-to-GLSL/SPIR-V compiler.
- **`hcsbridge-rest.exe` & `hcsbridge-mcp.exe`**: Localhost OpenAPI 3.1 REST API (`docs/api/openapi.json`) and 12-tool MCP server (`2025-11-25`).

---

## Verification & Release Artifacts

- **Test Suite (`windows-tests`, `2026-12-01`):** `2/2` CTest targets passed; **223/225** tests, 2 Windows symlink skips, 0 failed (`windows-cpu-only`, `windows-validation`, `windows-release`, and `windows-analyze` all green).
- **Installer (`HCSUDA-Setup-x64.exe`):** Unsigned user-mode single-file installer, `2,677,760` bytes, SHA-256 `cc4a320775a20cd2f30cb1effa7f95daad9a1a3f95c95e7619475d3b1d7b4a87` (`ARTIFACT_PASS`, `INSTALLER_TEST_PASS`, `UPGRADE_TEST_PASS`).
- **Python Wheel (`hcsuda-8.0.0-py3-none-any.whl`):** Built in `artifacts/wheels/`.

---

## Documentation & External Boundaries

- [Masterplan V8](docs/MASTERPLAN_V8_STABLE.md) · [Test Matrix](docs/TEST_MATRIX.md) · [Release Notes](docs/release/RELEASE_NOTES.md) · [Stable Gate Status](docs/release/STABLE_GATE_STATUS.md) · [Known Limitations](docs/KNOWN_LIMITATIONS.md)
- **External Owner Blockers ([`docs/release/EXTERNAL_BLOCKERS.md`](docs/release/EXTERNAL_BLOCKERS.md)):**
  - **A1:** OV/EV Authenticode code-signing certificate is not configured (installer is unsigned, verified via SHA-256).
  - **A2:** Clean disposable Windows 11 VM validation has not been executed locally.
  - **A3:** Physical Intel Arc and NVIDIA GeForce/RTX hardware runs have not been executed locally (hardware QA covers AMD Ryzen 7 7735HS + Radeon 680M and CPU-only).
