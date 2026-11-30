# CUDA 12 Internals & Vulkan 1.4 Compute Shader Mapping Report

> **Purpose:** Technical reference mapping observed NVIDIA CUDA 12.8 execution mechanics (probed on an external NVIDIA L40S cloud reference) onto portable Vulkan 1.4 GLSL/SPIR-V compute shaders in HCSUDA (`shaders/hksl/`).  
> **Compliance:** Never claims binary compatibility with NVIDIA CUBIN/SASS; all Vulkan shaders query hardware capabilities at runtime (`subgroup_size`, `shared_memory_bytes`, `shaderFloat16`).

---

## 1. Observed CUDA 12.8 Hardware & Execution Profile (NVIDIA L40S Reference)

* **Runtime:** CUDA `12.8`, cuDNN `9.19.0` (`91900`), Driver `580.173.02`, Compute Capability `8.9` (Ada Lovelace)
* **Compute Units:** `142` SMs, `max_threads_per_sm = 1536`, `regs_per_mp = 65536`, `warp_size = 32`
* **Measured 1024×1024 GEMM (30 iterations + `cuda.synchronize`):**
  * `FP32`: **0.0701 ms** (**30.62 TFLOP/s**)
  * `FP16`: **0.0144 ms** (**148.95 TFLOP/s**, Tensor Core)
  * `BF16`: **0.0143 ms** (**150.36 TFLOP/s**, Tensor Core)

---

## 2. How CUDA Mechanics Map to Vulkan 1.4 Compute Shaders

| CUDA Mechanism | What CUDA Does | HCSUDA Vulkan 1.4 / SPIR-V Equivalent |
|---|---|---|
| **Grid / Block / Thread** (`gridDim`, `blockDim`, `threadIdx`) | Launches 3-D grid of warps (32 threads) scheduled across SMs | `vkCmdDispatch(gx, gy, gz)` + `layout(local_size_x = ..., local_size_y = ...)` (`gl_GlobalInvocationID`, `gl_LocalInvocationID`) |
| **Warp Shuffle & Reduction** (`__shfl_down_sync`) | Lock-step 32-lane register exchange within a warp | `VK_KHR_shader_subgroup` (`subgroupAdd`, `subgroupShuffleDown`) with **runtime-queried** `gl_SubgroupSize` (64 on AMD RDNA 2, 32 on NVIDIA) + `shared` memory tree-reduction fallback |
| **Shared Memory Tiling** (`__shared__ float tile[16][16]`) | On-chip SRAM bank-padded tiles for coalesced global loads | `shared float tileA[16][16];` + `barrier();` in `shaders/hksl/matmul.comp` & `transpose.comp` |
| **Coalesced Global Memory** | Contiguous 128-byte cache-line loads by consecutive `threadIdx.x` | Row-major `layout(std430) buffer` indexed by `gl_GlobalInvocationID.x` |
| **Tensor Cores (FP16/BF16 GEMM)** | `wmma::mma_sync` / `mma.sync.aligned` 16×16×16 tiles | `VK_KHR_cooperative_matrix` (only when `hcsGetDeviceCaps` detects support; otherwise fallback to `matmul.comp` FP32/FP16 ALU tiles) |
| **Streams & Events** (`cudaStream_t`, `cudaEvent_t`) | Ordered async command queues with inter-stream event markers | `HCSFlow` (per-flow Vulkan queue/command-buffer submission) + `HEvent` (fence/timeline marker) |
| **CUDA Graphs** (`cudaGraphExec_t`) | Pre-recorded kernel DAG replayed with minimal CPU launch overhead | `HCSGraph` (reusable recorded command buffer / DAG replay) |
| **Memory Pools** (`cudaMallocAsync`) | Sub-allocation from arena without `cuMemAlloc` per tensor | `HddRamStreamBuffer` (bounded RAM ring) + planned VMA/arena pooling (`VkDeviceMemory` sub-allocation) |

---

## 3. Next Vulkan Shader Optimizations Derived from CUDA

1. **Subgroup-Accelerated `reduce_sum` / `dot` / `scan`:** Use `subgroupAdd()` when `HCS_CAP_SUBGROUP` is present, falling back to `shared` tree reduction when absent or across subgroups.
2. **16×16 / 32×32 Shared-Memory Register-Blocked `gemm.comp`:** Increase arithmetic intensity per global load on RDNA 2 (680M) by loading 4×4 register sub-tiles per invocation.
3. **Optional `VK_KHR_cooperative_matrix` Path:** Probe at runtime via `vkGetPhysicalDeviceCooperativeMatrixPropertiesKHR` before enabling FP16 matrix tiles.
