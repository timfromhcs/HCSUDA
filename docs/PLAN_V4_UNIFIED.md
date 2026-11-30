# HCSUDA V4 — Unified Cross-Platform, Python Wheels, Cloud Parity & SOTA Interpretability Plan

> **Project:** HCSUDA — HCS Unified Compute Runtime (`v4.0.0` Target)  
> **Tagline:** *Made with love by HCSMedia & timfromhcs*  
> **Core Mandate:** Every capability ships in parallel across **Windows Native (Vulkan 1.4 + CPU AVX2)**, **Cross-Platform Python Wheels (`pip install hcsuda` on Windows x64, Linux x86_64/aarch64, macOS arm64)**, and **Vercel WebGPU/WASM Cloud Studio** — with honest capability reporting, zero kernel-driver replacement, and zero fabricated benchmarks.

## Status 2026-11-30 (measured, not promised)

| Pillar | Status |
|---|---|
| V4.1 Python wheels | **Experimental** — `hcsuda-4.0.0a1-py3-none-any.whl` built and CI-tested; no PyPI-GA claim |
| V4.2 Windows + Vercel parity | Local runtime and standalone cloud demo both real; the 25-kernel WGSL/WASM parity claim is limited to the 21 kernels covered by `test-wasm.mjs` |
| V4.3 J-Space CLT / aLoRA / tensor surgeon | **Partially implemented** — GGUF tensor table + F32 edit + single-layer SAE exist; multi-layer CLT attribution graphs and aLoRA are not shipped |
| V4.4 Micro-transformer / multi-layer ratchet | **Experimental** — `train`, `train-scratch`, `autoresearch` run on Vulkan/CPU; no multi-head transformer claim |
| V4.5 Native Qt/WebView2 shell + GUI installer | **Not shipped** — browser console + single-file unsigned installer per ADR-0003; signing/clean VM remain A1/A2 |

Current release identity is `v4.0.0-rc.2`. Stable `v4.0.0` requires the gates in
`docs/MASTERPLAN_V4_STABLE.md`; unimplemented items above stay roadmap, not advertised features.

---

## 0. Non-Negotiable Contract (`AGENTS.md` Continuity)

1. **Truthful Compatibility:** Never claim "100% CUDA" or CUBIN/SASS binary execution on AMD/Intel/Apple hardware. Keep the 6-tier compatibility vocabulary (*Native / Stable*, *Supported via Vulkan*, *Optional capability*, *Translated / Supported subset*, *Experimental*, *Unsupported*).
2. **User-Mode Only:** Never install `.sys` drivers, touch `vulkan-1.dll`, or inject a global `nvcuda.dll`.
3. **Memory Safety & UMA Discipline:** Bounded allocations via `HddRamStreamBuffer` and `VK_EXT_memory_budget`; fail closed with `HCS_E_OUT_OF_MEMORY` before OS swap thrashing.
4. **No Secrets / No Fake Metrics:** Every benchmark row records hardware, warm-up, reps, median/p10/p90; external references (e.g., NVIDIA L40S CUDA 12) are explicitly labeled as external baselines.

---

## 1. V4 Pillar 1 — Cross-Platform Python Wheels (`hcsuda` on PyPI / GitHub Releases)

To make HCSUDA immediately usable from any Python AI/ML workflow, Jupyter notebook, or agent pipeline without requiring CMake/MSVC:

### 1.1 Wheel Matrix & Build Architecture
| Platform | Arch | Backend in Wheel | Build Toolchain |
|---|---|---|---|
| **Windows** | `win_amd64` | Vulkan 1.4 + CPU AVX2/FMA (`hcsuda_core.dll`) | MSVC 19.44 + CMake + `cibuildwheel` / `scikit-build-core` |
| **Linux** | `manylinux_2_28_x86_64` | CPU AVX2/FMA + optional runtime `libvulkan.so.1` dlopen | GCC 14 + Ninja + `linux-cpu` / Vulkan headers |
| **Linux** | `manylinux_2_28_aarch64` | Portable CPU scalar/NEON + optional `libvulkan.so.1` | GCC 14 cross/native |
| **macOS** | `macosx_11_0_arm64` | Portable CPU + optional MoltenVK (`libvulkan.dylib`) | Apple Clang + CMake |

### 1.2 Python API Surface (`python/hcsuda/`)
- `hcsuda.init()`, `hcsuda.version()`, `hcsuda.devices()`, `hcsuda.memory_budget()`
- `hcsuda.Buffer(ctx, size)` with NumPy zero-copy/buffer-protocol `upload()` & `download()`
- `hcsuda.dispatch(kernel, buffers, ...)` for all 25 built-in compute kernels
- `hcsuda.quantize(array, fmt="q4_0"|"q8_0"|"f16")` & `hcsuda.dequantize(...)` backed by `HddRamStreamBuffer`
- `hcsuda.autoresearch(trials=8, steps=30)` & `hcsuda.jspace_project(activation, top_k=8)`
- **V4.1 Milestone (Delivered First):** Pure-Python `ctypes` + C-ABI shared library (`hcsuda_shared`) + `pyproject.toml` producing real `.whl` packages tested via `pip install` & `pytest`.

---

## 2. V4 Pillar 2 — Parallel Windows Native + Vercel WebGPU/WASM Parity

Every feature added to C++ `hcsuda_core` must ship a matching interactive experience in `webgpu-demo/` (`https://hcsuda-webgpu-demo.vercel.app`) verified by `test-wasm.mjs`:

1. **Compute Kernel Parity:** All 25 HCSUDA kernels in both Vulkan/CPU C++ and WebGPU WGSL + `kernel.wasm` (with automatic WASM fallback when WebGPU is unavailable).
2. **Live Quantization Parity:** `Q4_0`, `Q8_0`, and `F16` block packing/unpacking in `HddRamStreamBuffer` (C++) and WGSL/JS (`webgpu-demo`).
3. **Browser & Local AI Inference Parity:**
   - Local: `hcsinfer` (`llama.cpp` Vulkan, `stable-diffusion.cpp` Vulkan, `whisper.cpp`, ONNX TTS).
   - Browser: Transformers.js v3 WebGPU/WASM (`SmolLM2-135M-Instruct`, `Qwen2.5-0.5B-Instruct`) with side-by-side comparison against measured Radeon 680M Vulkan and NVIDIA L40S CUDA 12 baselines.

---

## 3. V4 Pillar 3 — SOTA Mechanistic Interpretability ("J-Space" v2) & Live Weight Editing

1. **Cross-Layer Transcoders (CLTs) & Attribution Graphs:**
   - Extend `JSpaceProjector` (`src/inference/gguf_editor/`) from single-layer SAE projection to multi-layer CLT attribution graphs, tracing directional causal edges from input tokens → intermediate features → output logits.
   - Export attribution graphs as JSON for interactive rendering in the Control Center and Vercel Studio.
2. **Activated LoRA (`aLoRA`) & In-Flight Activation Steering:**
   - Apply LoRA weight deltas only to post-trigger tokens so the base model's KV cache stays valid across multi-adapter agent turns.
   - Live steering sliders inject $\phi_l = \phi_l + \alpha \cdot v_{\text{feature}}$ directly during token generation.
3. **Full GGUF & ONNX Tensor Surgeon:**
   - Inspect all 272+ tensors in `.gguf` / `.onnx`, compute per-layer L2 norms & histograms, re-quantize individual tensors (`F32 ↔ F16 ↔ Q8_0 ↔ Q4_0`) via `HddRamStreamBuffer`, and save verified `.gguf` checkpoints.

---

## 4. V4 Pillar 4 — Autonomous Synthetic `autoresearch` & Train-from-Scratch Scaling

1. **Karpathy-Style Ratchet Loop (`hcsinfer autoresearch`):**
   - Bounded-budget trials starting from Xavier/Kaiming random initialization on synthetic curriculum data (math, logic, sequence prediction).
   - Mutates architecture/hyperparameters (`rank`, `lr`, `scheduler`, `quant_aware`), evaluates validation loss, and keeps only monotonic improvements (`KEEP` / `DISCARD`).
2. **Micro-Transformer Pretraining on Vulkan:**
   - Scale `train_adapter` from 2-layer factorized networks to multi-head attention + RMSNorm + SwiGLU blocks on HCSUDA Vulkan kernels (`gemm_f32`, `matmul_f32`, `transpose_f32`, `reduce_max_f32`).

---

## 5. V4 Pillar 5 — Control Center Desktop App, SOTA Studio Positioning & GUI Installer

### 5.1 SOTA Local AI Studio Comparison (2026)

| Platform | Engine | Cross-Vendor GPU | CUDA Source / PTX | J-Space / Autoresearch | License / Privacy |
|---|---|---|---|---|---|
| **LM Studio** | `llama.cpp` / MLX | Metal / CUDA / Vulkan | No | No | Proprietary client |
| **Ollama** | `llama.cpp` / custom | CUDA / ROCm / Metal | No | No | MIT, CLI-first |
| **NVIDIA AI Workbench** | CUDA / TensorRT-LLM | NVIDIA-only | Native CUDA | No | Proprietary NVIDIA |
| **Jan** | `llama.cpp` / MLX | CUDA / Vulkan / Metal | No | No | Apache-2.0, chat-only |
| **HCSUDA V4** | Vulkan 1.4 + CPU AVX2 + `llama.cpp` / `sd.cpp` | **AMD / Intel / NVIDIA / CPU** | **Yes (`hcsport` + `hcscc` + opt-in compat)** | **Yes (J-Space + `autoresearch`)** | **MIT, 100% local-first** |

1. **HCSUDA Control Center (NVIDIA-App-Style Unified Shell):**
   - Native Qt 6 Quick / WebView2 wrapper around the V3 OLED-dark Control Center (`ui_page.cpp`) with system tray, live `VK_EXT_memory_budget` HUD, AI Workbench, CUDA Migration Studio, and J-Space Attribution Graph viewer.
2. **GUI Installer (`HCSUDA-Setup-GUI-x64.exe`):**
   - Express/Custom install wizard, HDD Model Vault directory selector, UMA memory cap slider, and Authenticode signing.

---

## 6. V4 Execution Waves & Gate Criteria

| Wave | Scope | Verification Gate |
|---|---|---|
| **V4.1** | Shared C ABI (`hcsuda_shared`) + `python/` package + `.whl` build + `pytest` | `pip wheel` builds cleanly; `python -c "import hcsuda"` passes device/buffer/quant tests |
| **V4.2** | CI Wheel Matrix (`win_amd64`, `manylinux_x86_64`, `manylinux_aarch64`, `macosx_arm64`) | GitHub Actions uploads `.whl` artifacts on every tag |
| **V4.3** | J-Space CLT Attribution Graphs + `aLoRA` steering + GGUF tensor re-quantizer | Unit + Vulkan tests + interactive graph in Vercel Studio |
| **V4.4** | Micro-Transformer Train-from-Scratch + `autoresearch` multi-layer ratchet | Convergence from random init on Vulkan + CPU-only |
| **V4.5** | Native WebView2/Qt6 Control Center + GUI Installer + Clean-VM & Signing QA | 9/9+ CI green, signed installer, wheels + EXE + Vercel live |
