![HCSUDA — HCS Unified Compute Runtime](ui/assets/brand/hcsuda-logo.svg)

# HCSUDA

[![CI](https://github.com/timfromhcs/HCSUDA/actions/workflows/ci.yml/badge.svg)](https://github.com/timfromhcs/HCSUDA/actions/workflows/ci.yml)
[![Python Wheels](https://github.com/timfromhcs/HCSUDA/actions/workflows/wheels.yml/badge.svg)](https://github.com/timfromhcs/HCSUDA/actions/workflows/wheels.yml)
[![Release: v4.0.0-rc.2](https://img.shields.io/badge/release-v4.0.0--rc.2-brightgreen.svg)](https://github.com/timfromhcs/HCSUDA/releases/tag/v4.0.0-rc.2)
[![Cloud Studio](https://img.shields.io/badge/cloud-WebGPU%2FWASM%20%2B%20Browser%20AI-brightgreen.svg)](https://hcsuda-webgpu-demo.vercel.app)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

**Repository:** <https://github.com/timfromhcs/HCSUDA>  
**Cloud Playground (WebGPU + WASM + Browser AI + J-Space + Autoresearch + FLUX/Lightroom Studio):** <https://hcsuda-webgpu-demo.vercel.app>

**HCS Unified Compute Runtime** — an independent, local-first **Vulkan 1.4 + CPU (AVX2/FMA)** compute runtime, AI inference/training/image-studio CLI (`hcsinfer`), memory-safe HDD-to-RAM live quantization buffer (`HddRamStreamBuffer`), `ImageStudio` Auto-Fit + 2× Lightroom Upscaler, CUDA-source migration & opt-in Runtime/Driver API compatibility layer, J-Space SAE/GGUF tensor tooling, and cross-platform Python wheel (`hcsuda`).

> **Status: `v4.0.0-rc.2` (product version `4.0.0`).**  
> **Native gates:** **209/209 tests, 2/2 CTest** (`windows-tests`), **205/205** unit tests (`windows-cpu-only`), **2/2 CTest** under `windows-validation` (`VK_LAYER_KHRONOS_validation`, zero errors), plus `PYTHON_HCSUDA_TEST_PASS` (`hcsuda-4.0.0a1-py3-none-any.whl`) and `WASM_TEST_PASS kernels=21`.  
> **Non-affiliation notice:** HCSUDA is an independent project and is **not** affiliated with, endorsed by, or sponsored by NVIDIA Corporation. "CUDA" is a trademark of NVIDIA and appears here strictly for descriptive migration and opt-in source-compatibility documentation.

---

## Visuals (Real Captures — Zero Mockups)

### 1. HCSUDA Control Center (Local OLED-Dark Runtime Console)
![HCSUDA Control Center](docs/screenshots/ui-dashboard.png)
*Captured from the live local REST service (`http://127.0.0.1:<port>/ui/`, `hcs_ui_capture`) running on AMD Radeon 680M (Vulkan 1.4.315). Unavailable hardware sensors are explicitly marked `"Not exposed by this driver/API"`.*

### 2. Cloud WebGPU / WASM, Browser AI & FLUX/Lightroom Studio (Vercel)
![HCSUDA Cloud WebGPU Studio](docs/screenshots/webgpu-studio.png)
*Live at <https://hcsuda-webgpu-demo.vercel.app>: 6-tab playground featuring Transformers.js WebGPU/WASM Chat + J-Space token feature visualizer, in-browser ONNX/GGUF inspector + Q4_0/Q8_0 dequantize lab, Karpathy-style synthetic `autoresearch`, CUDA-clone playground, Agent Skills, and Photoshop/Lightroom Auto-Fit + 2× Upscale Studio.*

### 3. `ImageStudio` Auto-Fit + 2× Lightroom Upscale Proof
![HCSUDA ImageStudio 2x Upscale Proof](docs/screenshots/studio-upscale-2x.png)
*Real 512×320 2× upscaled & Lightroom-graded output generated locally by `hcsinfer image-studio --fit-w 1920 --fit-h 1080 --proof-dir docs/screenshots` (`fit=[1024,576], align=16`).*

---

## SOTA Comparison (2026 Local AI & Compute Landscape)

| Feature | **LM Studio** | **Ollama** | **NVIDIA AI Workbench** | **Jan** | **HCSUDA (`v4.0.0-rc.1`)** |
|---|---|---|---|---|---|
| **Compute Backend** | `llama.cpp` / MLX | `llama.cpp` / custom | CUDA / TensorRT-LLM | `llama.cpp` / MLX | **Vulkan 1.4 + CPU AVX2 + `llama.cpp` / `sd.cpp`** |
| **Cross-Vendor GPU** | Metal / CUDA / Vulkan | CUDA / ROCm / Metal | NVIDIA-only | CUDA / Vulkan / Metal | **AMD / Intel / NVIDIA / CPU** |
| **CUDA Migration & Compat** | No | No | Native CUDA | No | **`hcsport` + `hcscc` + opt-in `hcsuda_cuda_compat.h`** |
| **HDD → RAM Live Quant** | No | No | No | No | **`HddRamStreamBuffer` (`F16`, `Q8_0`, `Q4_0`)** |
| **Train from Scratch / Autoresearch** | No | No | PyTorch / NeMo | No | **`hcsinfer train`, `train-scratch`, `autoresearch`** |
| **J-Space / GGUF Tensor Tools** | No | No | No | No | **`hcsgguf --tensors` + `JSpaceProjector` SAE** |
| **License & Privacy** | Proprietary client | MIT | Proprietary | Apache-2.0 | **MIT, 100% local-first, zero forced telemetry** |

---

## Measured Benchmarks (Real Hardware — No Synthetic Claims)

Reference machine: **AMD Ryzen 7 7735HS** (8C/16T) + **AMD Radeon 680M** (RDNA 2, UMA, Vulkan 1.4.315, Windows 11 Pro 10.0.26200).

### Compute Kernels (`hcsbench --reps 5 --warmup 2`)

| Kernel | Workload | Vulkan (680M) | CPU (7735HS AVX2) | Speedup |
|---|---|---|---|---|
| `vecadd_f32` | `n = 1,048,576` | **0.276 ms** (`45.59 GB/s`) | 0.958 ms (`13.14 GB/s`) | **3.47×** |
| `matmul_f32` | `256 × 256 × 256` | **0.154 ms** (`217.89 GFLOP/s`) | 1.817 ms (`18.46 GFLOP/s`) | **11.80×** |
| `reduce_sum_f32` | `n = 1,048,576` | **0.207 ms** (`20.28 GB/s`) | 0.971 ms (`4.32 GB/s`) | **4.69×** |
| `scan_f32` | `n = 1,048,576` | **0.426 ms** (`19.67 GB/s`) | 0.971 ms (`8.64 GB/s`) | **2.28×** |
| `transpose_f32` | `256 × 256` | **0.139 ms** | 0.884 ms | **6.36×** |

### Local AI Inference, Streaming Quantization & Training (`hcsinfer`)

| Model / Task | Quant / Mode | Prompt | Generation / Time | Notes |
|---|---|---|---|---|
| `SmolLM2-135M-Q4_K_M.gguf` | `Q4_K_M` (`llama-cli` Vulkan) | **701.5 t/s** | **179.9 t/s** | `887.0 ms` total (`ctx=512`) |
| `SmolLM2-135M-BF16.gguf` | `BF16` (`llama-cli` Vulkan) | **201.7 t/s** | **173.4 t/s** | Full BF16 weights on UMA |
| `SmolVLM-256M-Instruct-Q8_0.gguf` | `Q8_0` (`llama-cli` Vulkan) | **526.9 t/s** | **146.6 t/s** | Text-mode GGUF |
| `qwen2.5-1.5b-instruct-q4_k_m.gguf` | `Q4_K_M` (`llama-cli` Vulkan) | **51.5 t/s** | **63.1 t/s** | 1.5B class on UMA |
| `Qwen3-1.7B-Q4_K_M.gguf` | `Q4_K_M` (`llama-cli` Vulkan) | **172.7 t/s** | **59.6 t/s** | 1.7B class on UMA |
| `hcsinfer stream-quant` (`SmolLM2-135M`) | 1 MiB HDD → RAM → `Q4_0` | — | **41.90 ms** | Peak RAM `1 MiB` (Cap `64 MiB`) |
| `hcsinfer stream-quant` (`Qwen3-1.7B`) | 2 MiB HDD → RAM → `Q4_0` | — | **56.28 ms** | Peak RAM `2 MiB` (Cap `64 MiB`) |
| `hcsinfer train` (Native LoRA) | 30 steps on Vulkan | — | **79.88 ms** | `matmul_f32` / `transpose_f32` |
| `hcsinfer train-scratch` (Random Init) | 30 steps synthetic curriculum | — | **77.12 ms** | Loss `0.052753 → 0.052621` |
| `hcsinfer autoresearch` (5 trials × 25) | Karpathy-style ratchet loop | — | **71.4–73.6 ms / trial** | `best_loss = 0.040578` (`KEEP`) |

*External Cloud Reference (NVIDIA L40S, 46,068 MiB, Driver 580.173.02, SM 8.9, CUDA 12.8):*
* `GEMM 1024³`: `FP32` `0.0701 ms` (`30.62 TFLOP/s`), `FP16` `0.0144 ms` (`148.95 TFLOP/s`), `BF16` `0.0143 ms` (`150.36 TFLOP/s`) (`nvidia-l40s-cuda12-reference.json`).
* `Qwen/Qwen2.5-Coder-0.5B-Instruct` PEFT LoRA (24 steps, agentic tool-call dataset): `2.74 s`, Loss `8.5058 → 2.8556` (`nvidia-l40s-lora-train.json`, adapter pulled to `models/`).
* `black-forest-labs/FLUX.2-klein-4B` (`7.751 GB` → `2.18 GB` `Q4_0`, `3.56×` in `4.46 s`): 4-step rectified-flow LoRA (`dim=3072, rank=16`), Loss `2.3645 → 1.7136` in `0.17 s` (`nvidia-l40s-flux2-klein.json`, 4-step LoRA pulled to `models/` and verified locally via `hcsinfer stream-quant` in `0.52 ms`).
* Roadmaps: [V4 Unified Plan](docs/PLAN_V4_UNIFIED.md) · [V5 Multi-Modal Video/Image Plan](docs/PLAN_V5_MULTIMODAL.md) · [CUDA 12 Internals Report](docs/design/CUDA_INTERNALS_TO_VULKAN_REPORT.md) · [CUDA Execution Traces](docs/design/CUDA_EXECUTION_TRACES_REPORT.md).

---

## Truthful Compatibility Matrix

| Area | Status | Detail |
|---|---|---|
| Vulkan GPU Compute & C ABI v1 | **Native / Stable** | 25 built-in kernels, `HCSFlow` async, `HEvent`, linear `HCSGraph`, `VkPipelineCache`, `VK_EXT_memory_budget` |
| CPU Fallback Backend | **Native / Stable** | Scalar + runtime-CPUID AVX2/FMA; works with zero Vulkan driver |
| `HddRamStreamBuffer` Live Quant/Dequant | **Native / Stable** | Overflow-safe `F16`, `Q8_0`, `Q4_0` streaming within `hostAvailableMemory()` budget |
| `hcsinfer` (LLM, Train, Autoresearch, Stream-Quant) | **Experimental** | `llama-cli` Vulkan + native HCSUDA LoRA / synthetic pretrainer; `sd-cli` image/video requires user-supplied `--vae` and `--llm`/`--t5xxl` |
| `hcsgguf --tensors` & J-Space SAE | **Experimental** | Bounded GGUF v2/v3 tensor table (`272` tensors on `SmolLM2-135M`), F32 weight edit, `JSpaceProjector` |
| CUDA Source (`hcsport`) & Compat Header | **Translated / Experimental** | 13 elementwise/2-D shapes + scalar PTX subset + opt-in `hcsuda_cuda_compat.h` (`cudaMalloc`, `cudaMemcpyAsync`, `cuInit`, `cuCtxCreate`, `cuMemAlloc`) |
| NVIDIA CUBIN / SASS Execution | **Unsupported** | Never executes NVIDIA binaries or replaces `nvcuda.dll` / kernel drivers |
| Python Package (`hcsuda` wheel) | **Experimental (V4.1)** | `hcsuda-4.0.0a1-py3-none-any.whl` (`ctypes` C ABI + `Q8_0` quant/dequant); CI matrix for Windows, Linux, macOS |

---

## Quick Start (Build, CLI, Python Wheel, Installer)

```powershell
# 1. Build & test (Windows Vulkan + tests)
cmake --preset windows-tests
cmake --build --preset windows-tests --parallel
ctest --preset windows-tests --output-on-failure

# 2. Run diagnostics, benchmarks, inference & autoresearch
.\build\windows-tests\RelWithDebInfo\hcsdoctor.exe
.\build\windows-tests\RelWithDebInfo\hcsbench.exe --reps 5 --warmup 2
.\build\windows-tests\RelWithDebInfo\hcsinfer.exe llm --model models\SmolLM2-135M-Q4_K_M.gguf --prompt "Hello"
.\build\windows-tests\RelWithDebInfo\hcsinfer.exe autoresearch --trials 5 --steps 25
.\build\windows-tests\RelWithDebInfo\hcsgguf.exe --tensors models\SmolLM2-135M-Q4_K_M.gguf

# 3. Install Python wheel
pip install artifacts\wheels\hcsuda-4.0.0a1-py3-none-any.whl
python -c "import hcsuda; print(hcsuda.platform_info())"
```

* **Installer:** `HCSUDA-Setup-x64.exe` (single-file user-mode installer, unsigned, SHA-256 published on the GitHub release).
* **Agent Skill & MCP:** See [docs/skills/hcsuda-agent-skill.md](docs/skills/hcsuda-agent-skill.md) and [docs/PLAN_V4_UNIFIED.md](docs/PLAN_V4_UNIFIED.md).

---

*Made with love by HCSMedia & timfromhcs.*
