# Full Seamless CUDA-to-HCSUDA Bridge Plan (SOTA 2026)

> **Compliance Notice:** Per `AGENTS.md` §0.1, HCSUDA is an independent cross-vendor compute runtime. It never installs kernel-mode drivers, never replaces `vulkan-1.dll`, never injects a global fake `nvcuda.dll`, and never claims universal execution of proprietary NVIDIA CUBIN/SASS binaries on AMD/non-NVIDIA GPUs.

---

## 1. Latest CUDA Ecosystem Landscape (CUDA 13.x / 2026)

| Category | Tools / APIs | Key 2025–2026 Capabilities |
|---|---|---|
| **Compilers** | `nvcc`, `ptxas`, `nvrtc` | PTX ISA 9.5, Blackwell (`sm_100+`) support, 1/2/16-byte explicit memory-order atomics, FP32/FP64 atomic min/max, deprecated `-pic`, `__sin2pif`/`__cos2pif`/`__sincos2pif`, MSVC `v180` |
| **Binary Inspection** | `cuobjdump`, `nvdisasm`, `fatbinary` | Blackwell SASS/ELF parsing, fatbin section extraction, tensor-memory layout metadata |
| **Debug & Profiling** | `compute-sanitizer`, `cuda-gdb`, Nsight Perf / NVTX | Cluster/TMA bounds checking, Always-On AI HWPM tracing |
| **High-Level DSLs** | `cuTile` (Python tile DSL), CUTLASS, cuBLAS, cuDNN | Tile-level Python kernel authoring abstracting warp/thread indexing |
| **System / Topology** | `cuDeviceCanAccessPeer`, `cuCtxEnablePeerAccess` | IOMMU/PCI ACS P2P topology validation (`CUDA_DISABLE_IOMMU_ACS_P2P_CAPABILITY_CHECK=1`) |

---

## 2. SOTA Cross-Vendor Bridge Research & Open-Source Codebases

1. **VUDA (`vkcompute/vuda`)** — Header-only C++ library mapping CUDA Runtime API (`cudaMalloc`, `cudaMemcpy`, `cudaStream*`, compute dispatches) directly onto Vulkan Compute queues.
2. **SCALE (Spectral Compute)** — Clean-room `nvcc` replacement compiling `.cu` source directly to AMD RDNA/CDNA with a clean-room runtime/math implementation.
3. **ZLUDA (`vosen/ZLUDA`)** — Runtime/Driver API interception + PTX-to-LLVM-bitcode translation (targeting ROCm/HIP; note ZLUDA maintainers explicitly document why raw PTX→Vulkan SPIR-V hits SPIR-V capability walls such as generic pointers and arbitrary virtual calls).
4. **CuPBoP (`cupbop/CuPBoP`)** — CUDA → NVVM/LLVM IR → CPU/RISC-V/accelerator thread-pool execution.
5. **Khronos `SPIRV-LLVM-Translator` & `NVPTX-SPIRV-Translator` (Vortex)** — Translates LLVM IR (from Clang CUDA device-only pass) to SPIR-V compute modules.
6. **Vcc ("No More Shading Languages: Compiling C++ to Vulkan Shaders") & Google `clspv`** — Compiles standard C++/OpenCL directly to Vulkan SPIR-V, achieving native Vulkan compute performance without PTX reverse-engineering.

---

## 3. Seamless 4-Layer Bridge Architecture for HCSUDA

### Layer 1: Opt-In Runtime & Driver API Bridge (Implemented: `hcsuda_cuda_compat.h`)
- **Current state:** `include/hcsuda/hcsuda_cuda_compat.h` maps `cudaGetDeviceCount`, `cudaGetDeviceProperties`, `cudaSetDevice`, `cudaMalloc`, `cudaFree`, `cudaMemset`, `cudaMemcpy`, `cudaStreamCreate/Destroy/Synchronize`, `cudaEventCreate/Record/Synchronize/Destroy` onto `hcs*` C ABI calls (`hcsInit`, `hcsCreateContext`, `hcsBufferCreate`, `hcsFlowCreate`, `hcsEventCreate`).
- **Next step:** Optional opt-in `hcsuda_cudart_compat` static/shared library in user-local app directory (never system-wide `nvcuda.dll`), plus `cuInit`/`cuCtxCreate`/`cuMemAlloc`/`cuLaunchKernel` Driver API subset for ported C/C++ apps.

### Layer 2: Kernel Source & IR Bridge (`hcsport` + `hcscc` + LLVM-SPIRV)
- **Current state:**
  - `hcsport --scan` / `--convert` translates 13 elementwise/scalar CUDA C++ shapes (1-D & 2-D row-major) into `HCSIR v1`.
  - Experimental textual PTX importer (`src/translation/ptx_experimental/ptx_import.cpp`) lowers scalar FP32 PTX (`add/sub/mul/div.approx/min/max/fma.rn/mov`) into `HCSIR v1` → GLSL 450 → SPIR-V → Vulkan execution.
  - `hcsport --inspect` performs bounded read-only classification of CUBIN/fatbin/PTX (analogous to `cuobjdump` metadata).
- **Next step (Seamless C++ → SPIR-V path):**
  - Extend `HCSIR v1` with integer/bitwise opcodes, workgroup barriers, and shared memory (`HShared`).
  - Add an optional `clang -x cuda --cuda-device-only -emit-llvm` → `llvm-spirv` pipeline feeding `hcsProgramCreateSpirv` with automatic push-constant/descriptor-set layout reflection.

### Layer 3: AI & Training Workload Bridge (`hcsinfer` + `train_adapter`)
- **Why:** Emulating cuBLAS/cuDNN/CUTLASS via PTX-to-SPIR-V loses 5–10× performance. Routing AI workloads directly to Vulkan-native kernels is SOTA.
- **Current state:**
  - **LLM/VLM:** `llama.cpp` Vulkan backend (`hcsinfer llm`).
  - **Image & Video Diffusion (Flux 3 Klein, Wan 2.2):** `stable-diffusion.cpp` Vulkan backend (`hcsinfer image`, `hcsinfer video`).
  - **STT (Whisper):** `whisper.cpp` Vulkan backend (`hcsinfer stt`).
  - **TTS (Kokoro-82M, Piper):** ONNX Runtime (`hcsinfer tts`).
  - **Training / Finetuning:** Native HCSUDA Vulkan/CPU LoRA trainer (`hcs::train::trainNativeLora` using `matmul_f32`, `transpose_f32`, `matadd_f32`, `matsub_f32`, `matscale_f32` via `hcsDispatch`) + `llama-finetune` hook.

### Layer 4: Developer Tooling Parity
| CUDA Tool | HCSUDA Equivalent | Status |
|---|---|---|
| `deviceQuery` / `nvidia-smi` | `hcsdoctor` | **Native / Stable** |
| `nvcc` / `ptxas` | `hcscc` + `glslc` | **Experimental** |
| `cuobjdump` (metadata) | `hcsport --inspect` | **Experimental (read-only)** |
| `HIPIFY` | `hcsport --convert` | **Experimental (13 shapes)** |
| `cudart.h` | `hcsuda_cuda_compat.h` | **Experimental (opt-in)** |
| Nsight microbench | `hcsbench` | **Native / Stable** |
| Inference & LoRA Train | `hcsinfer` | **Experimental** |
