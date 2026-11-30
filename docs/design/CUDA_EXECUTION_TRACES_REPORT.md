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
