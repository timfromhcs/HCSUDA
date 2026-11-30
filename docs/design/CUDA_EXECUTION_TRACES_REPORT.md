# CUDA 12.8 Execution Traces & Vulkan Optimization Report

> **Source:** Live PyTorch CUDA 12.8 / cuDNN 9.19 profiler trace captured on an external NVIDIA L40S reference (1024×1024 FP16 GEMM + Softmax + `cuda.synchronize`).

---

## 1. Observed Profiler Breakdown (Cold-Start Module & Kernel Launch)

| CUDA / PyTorch Op | CPU Total | CUDA Total | Calls | Implication for HCSUDA Vulkan |
|---|---|---|---|---|
| `aten::mm` (cuBLAS FP16) | 137.246 ms | 4.672 ms | 1 | Cold-start cuBLAS module load dominates CPU time |
| `cudaFuncSetAttribute` | 46.260 ms | 4.608 ms | 348 | Per-kernel shared-memory/attribute setup overhead |
| `Lazy Function Loading` | 7.170 ms | 4.481 ms | 350 | Lazy PTX/CUBIN JIT/load penalty on first dispatch |
| `Runtime Triggered Module Loading` | 53.199 ms | 207.552 us | 16 | Driver module initialization latency |
| `aten::_softmax` | 13.223 ms | 56.704 us | 1 | Memory-bandwidth bound reduction + exp pass |
| `cudaLaunchKernel` | 12.934 ms | 42.528 us | 1 | Base kernel launch overhead |

---

## 2. How HCSUDA Replicates & Optimizes This on Vulkan 1.4

1. **Eliminating Lazy Module Loading (`VkPipelineCache`):**
   - Unlike CUDA's 350-call lazy function loading on first GEMM, HCSUDA compiles all 25 core `shaders/hksl/*.comp` kernels to SPIR-V at build time and caches compiled GPU ISA pipelines in a device-fingerprinted on-disk `VkPipelineCache`.
2. **Local Quantization & Serving Parity (`hcsinfer quantize`, `hcsinfer serve`):**
   - `hcsinfer quantize` wraps `llama-quantize` (`Q4_0`, `Q8_0`, `Q4_K_M`, etc.) so users can compress BF16/FP16 models locally for UMA budgets (e.g. `SmolLM2-135M-BF16.gguf` `256.6 MiB` → `Q8_0` `136.4 MiB` / `Q4_0` `87.5 MiB`).
   - `hcsinfer serve` wraps `llama-server` on `127.0.0.1` with Vulkan GPU offloading (`-ngl`), giving local OpenAI-compatible serving parity alongside `hcsbridge-rest` and `hcsbridge-mcp`.
3. **Bounded HDD → RAM Streaming (`HddRamStreamBuffer`):**
   - Prevents UMA swap thrashing when staging multi-GB models from HDD into host-coherent Vulkan buffers.

---

## 3. Captured L40S CUDA 12.8 Kernel Trace (`benchmarks/baselines/nvidia-l40s-full-trace.json`)

Measured workloads on NVIDIA L40S (CUDA 12.8):
* **LLM Transformer Block (B=4, S=256, D=1024, FP16, RMSNorm + QKV + SDPA + SwiGLU):** `0.2383 ms`
* **LoRA Training Step (64×1024, rank 16, FP32 Forward+Backward+AdamW):** `6.3293 ms`
* **Video Diffusion `Conv3d` (1×64×8×32×32, FP16):** `0.0492 ms`

Top captured CUDA kernels & direct HCSUDA Vulkan 1.4 shader mappings:

| Captured CUDA Kernel | Device Time | Calls | HCSUDA Vulkan 1.4 Equivalent |
|---|---|---|---|
| `ampere_fp16_s1688gemm_fp16_128x128_ldg8` | `42.43 us` | 2 | `shaders/hksl/gemm.comp` / `matmul.comp` (+ planned `VK_KHR_cooperative_matrix`) |
| `cutlass_80_tensorop_f16_s16816gemm_relu` | `38.62 us` | 3 | Fused GEMM + activation in `hcscc` / HKSL compute pipelines |
| `sm80_xmma_fprop_implicit_gemm` (`Conv3d`) | `16.19 us` | 1 | `sd-cli.exe` (`ggml-vulkan.dll`) / planned im2col+GEMM Vulkan shader |
| `pytorch_flash::flash_fwd_kernel` | `9.76 us` | 1 | `llama-cli.exe` / `sd-cli.exe --diffusion-fa` (`ggml-vulkan.dll`) |
| `at::native::vectorized_elementwise_kernel<4>` | `3.49–5.76 us` | 4 | `vecadd.comp`, `vecmul.comp`, `scale.comp`, `clamp.comp` (vec4/std430) |
| `cudnn::nchwToNhwcKernel<__half>` | `3.46 us` | 2 | `shaders/hksl/transpose.comp` (16×16 shared-memory tile) |
