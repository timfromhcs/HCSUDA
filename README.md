![HCSUDA — HCS Unified Compute Runtime](ui/assets/brand/hcsuda-logo.svg)

# HCSUDA

[![CI](https://github.com/timfromhcs/HCSUDA/actions/workflows/ci.yml/badge.svg)](https://github.com/timfromhcs/HCSUDA/actions/workflows/ci.yml)
[![Release: v3.0.0-rc.2](https://img.shields.io/badge/release-v3.0.0--rc.2-brightgreen.svg)](https://github.com/timfromhcs/HCSUDA/releases/tag/v3.0.0-rc.2)
[![Cloud demo](https://img.shields.io/badge/cloud-WebGPU%2FWASM%20%2B%20Browser%20AI-brightgreen.svg)](https://hcsuda-webgpu-demo.vercel.app)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

**Repository:** <https://github.com/timfromhcs/HCSUDA>
**Cloud Studio (WebGPU + WASM + Browser LLM + J-Space + Autoresearch):** <https://hcsuda-webgpu-demo.vercel.app>

**HCS Unified Compute Runtime** — a Vulkan-based, cross-vendor GPU compute runtime with a
portable C ABI, a CPU reference backend, an expanding CUDA-source migration and opt-in Runtime +
Driver API compatibility layer, a memory-safe HDD-to-RAM live quantize/dequantize streaming buffer,
an integrated `hcsinfer` AI inference & Karpathy-style synthetic `autoresearch` CLI, and J-Space SAE
+ GGUF tensor tools.

> **Status: 3.0.0 release candidate (`v3.0.0-rc.2`).** Single-file Windows installer
> (`HCSUDA-Setup-x64.exe`, unsigned), checksum and SBOM on the
> [`v3.0.0-rc.2`](https://github.com/timfromhcs/HCSUDA/releases/tag/v3.0.0-rc.2) GitHub release.
> Cloud: the 5-tab [WebGPU/WASM + Browser AI Studio](https://hcsuda-webgpu-demo.vercel.app)
> (Chat Benchmark + J-Space Token Visualizer, ONNX/GGUF Inspector & Q4/Q8 Lab, Synthetic
> Autoresearch, CUDA-Clone Playground, and Agent Skills) is live on Vercel.
> Native gates: **207/207 tests, 2/2 CTest** (Vulkan profile), **203/203** unit tests (CPU-only
> profile), and **2/2 CTest** under `windows-validation` (`VK_LAYER_KHRONOS_validation`, zero
> errors) on AMD Ryzen 7 7735HS + Radeon 680M (Vulkan 1.4.315). Agent quick-start:
> `docs/skills/hcsuda-agent-skill.md`.

HCSUDA is an independent project. It is **not** affiliated with, endorsed by, or sponsored by
NVIDIA Corporation. "CUDA" is a trademark of NVIDIA and appears here only to describe
migration tooling and opt-in source compatibility.

---

![HCSUDA local console showing live device and memory data](docs/screenshots/ui-dashboard.png)

*Real V1 console captured from `http://127.0.0.1:8712/ui/` with the live Radeon 680M runtime;
unavailable GPU metrics are explicitly marked rather than invented.*

## What works today

| Capability | Status | Evidence |
|---|---|---|
| Runtime init/shutdown, stable C ABI (v1) | **Native / Stable** | `tests/unit/test_api.cpp` |
| Device enumeration: Vulkan + CPU | **Native / Stable** | `hcsdoctor` on Radeon 680M |
| Capability reporting (workgroups, subgroup, memory budget) | **Supported via Vulkan** | `hcsdoctor`, `vulkaninfo` cross-check |
| FP16 / INT8 / matrix claims | **Not claimed** unless the queried feature exists | capability bits |
| Buffer create/upload/download/clear | **Native / Stable** | unit + integration tests |
| Compute dispatch: vector add, scale, two-stage reduce, FP32 matmul, global scan pipeline, transpose, 256-bin histogram, matrix add/sub/scale, matrix-vector product, GEMM, dot product, min/max reductions, clamp, binary vec ops, fill/copy/clear | **Native / Stable** | CPU + Vulkan tests, KC-01..25 |
| CPU backend (scalar + runtime AVX2/FMA) | **Native / Stable** | `cpu_*` tests |
| Memory cap and clean OOM error | **Native / Stable** | `vulkan_memory_cap_is_enforced` |
| Bounded on-disk Vulkan pipeline cache (device-fingerprinted, corruption-safe) | **Native / Stable** | `vulkan_pipeline_cache_persists_across_contexts` (VK-06) |
| HCSFlow async submit + hcsFlowSynchronize, HEvent flow marker | **Native / Stable** | FL-01..FL-05 |
| Diagnostics CLI (`hcsdoctor`) | **Native / Stable** | this repo |
| Benchmarks (`hcsbench`) | **Native / Stable** | `benchmarks/baselines/` |
| HCSIR v1 parser/verifier + CPU interpreter + HCSCC GLSL lowering → Vulkan execution | **Experimental** | `ir_*` tests, IR-18 GPU run, `docs/api/hcsir.md` |
| CUDA source scan + thirteen-shape elementwise/scalar translation (`hcsport`) | **Experimental** | PORT-01..03, TR-01..08, BIN-01..02, `docs/api/hcsport.md` |
| Experimental textual PTX subset importer (scalar FP32 opcodes, HCSIR v1 lowering) | **Experimental** | PTX-01..04; unknown versions/opcodes fail closed; no CUBIN/SASS execution |
| GGUF header inspection + authenticated local model inventory (`hcsgguf`, REST) | **Experimental** | GGUF-01..03, REST-11; `runnable:false` and `backend:not_configured` always |
| CUBIN/SASS execution on AMD | **Unsupported** | Inspector reports the exact reason; no binary execution or driver modification |
| Model vault catalog (SHA-256, path allowlist, storage only); GGUF inference out of V1 scope | **Experimental** | MV-01..04, `docs/api/model-vault.md` |
| Local-only REST with token auth, rate limit and safe model listing + MCP stdio (7 read-only tools, protocol 2025-11-25) | **Experimental** | REST-01..07, MCP-01..07, `docs/api/openapi.json` |
| Local browser UI (Dashboard, Devices, Memory, Models, Settings, About, Compatibility) | **Experimental** | UI-01..05, SET-01..05, served at `http://127.0.0.1:<port>/ui/` |
| Memory-safe HDD → RAM streaming buffer & live `F16`/`Q8_0`/`Q4_0` quantize/dequantize (`HddRamStreamBuffer`, `hcsinfer stream-quant`) | **Native / Stable** | `tests/unit/test_hdd_ram_quant.cpp`, bounded `hostAvailableMemory()` cap |
| Unified AI Inference, Train-from-Scratch & Autoresearch CLI (`hcsinfer`: `probe`, `llm`, `image`, `video`, `stt`, `tts`, `train`, `train-scratch`, `autoresearch`, `stream-quant`) | **Experimental** | `SmolLM2-135M-Q4_K_M` (`88.8 t/s`), `Qwen3-1.7B-Q4_K_M` (`58.8 t/s`), synthetic `autoresearch` (`best_loss=0.040578`) |
| GGUF Tensor-Table Inspector, In-Place F32 Weight Editor & J-Space SAE Projector (`hcsgguf --tensors`, `src/inference/gguf_editor`) | **Experimental** | `tests/unit/test_v3_jspace_and_gguf_editor.cpp`, `272` tensors on `SmolLM2-135M` |
| Opt-in CUDA Runtime + Driver API source-compat header (`include/hcsuda/hcsuda_cuda_compat.h`) | **Experimental** | `tests/unit/test_train_and_compat.cpp` (`cudaMalloc`, `cudaMemcpyAsync`, `cudaStream*`, `cudaEvent*`, `cuInit`, `cuCtxCreate`, `cuMemAlloc`, `cuMemcpyHtoD`/`DtoH`) |
| One-file native EXE installer (unsigned, SHA-256 published) | **Experimental** | INS-01..04, `docs/release/installer.md` |

## V2 Verified Benchmarks (AMD Ryzen 7 7735HS + Radeon 680M, Vulkan 1.4.315)

Measured directly on the reference machine (`hcsbench --reps 5 --warmup 2`, `hcsinfer`):

| Workload | Vulkan (680M) | CPU (7735HS) | Speedup / Notes |
|---|---|---|---|
| `vecadd_f32` (`n=1,048,576`) | **0.276 ms** (`45.59 GB/s`) | 0.958 ms (`13.14 GB/s`) | **3.47×** (verified) |
| `matmul_f32` (`256×256×256`) | **0.154 ms** (`217.89 GFLOP/s`) | 1.817 ms (`18.46 GFLOP/s`) | **11.80×** (verified) |
| `reduce_sum_f32` (`n=1,048,576`) | **0.207 ms** (`20.28 GB/s`) | 0.971 ms (`4.32 GB/s`) | **4.69×** (verified) |
| `scan_f32` (`n=1,048,576`) | **0.426 ms** (`19.67 GB/s`) | 0.971 ms (`8.64 GB/s`) | **2.28×** (verified) |
| `transpose_f32` (`256×256`) | **0.139 ms** | 0.884 ms | **6.36×** (verified) |
| `hcsinfer llm` (`SmolLM2-135M-Q4_K_M`, `ctx=512`) | **88.8 t/s** gen (`23.7 t/s` prompt) | — | `llama-cli` Vulkan backend |
| `hcsinfer llm` (`Qwen3-1.7B-Q4_K_M`, `ctx=512`) | **58.8 t/s** gen (`34.0 t/s` prompt) | — | `llama-cli` Vulkan backend |
| `hcsinfer stream-quant` (`SmolLM2-135M`, 1 MiB → `Q4_0`) | — | **41.90 ms** | Peak RAM `1 MiB` (Budget `64 MiB`) |
| `hcsinfer stream-quant` (`Qwen3-1.7B`, 2 MiB → `Q4_0`) | — | **56.28 ms** | Peak RAM `2 MiB` (Budget `64 MiB`) |
| `hcsinfer train` (20-step native LoRA) | **71.40 ms** | — | Native HCSUDA Vulkan kernels |
| `hcsinfer autoresearch` (5 trials × 25 steps) | **70–75 ms / trial** | — | Synthetic ratchet loop (`best_loss=0.040578`) |

*Cloud NVIDIA L40S Reference (external PyTorch CUDA 12 baseline, `46,068 MiB`, Driver `580.173.02`, SM `8.9`, 142 SMs):* `vecadd` (1M) `0.3197 ms`, `matmul` (256×256) `1.3962 ms` (includes Python dispatch + `cuda.synchronize`; recorded in `benchmarks/baselines/nvidia-l40s-cuda12-reference.json`).

*Note on `hcsinfer image`:* `sd-cli.exe` Vulkan backend is wired and probed; diffusion models like `z-image-turbo-Q2_K.gguf` require matching `--llm` and `--vae` files from the user (`--model` alone fails closed with a clear metadata error).

### Roadmap (not in V1, no feature claimed today)

* GGUF inference adapter with a tested Vulkan backend and published quantisation support.
* Native Qt/WebView2 desktop shell (ADR-0003 currently selects the local browser console).
* Streamable HTTP MCP transport with localhost-only authentication and Origin validation.
* Additional UI sections: Translate, Benchmarks, Visualizer, API/MCP, Diagnostics.
* Device-local allocation with staging, GPU timestamp queries and allocator pooling.
* Multi-GPU scheduling and selected CUDA Runtime ABI compatibility behind an opt-in launcher.

These items are **not** shipped in this release candidate. See `docs/release/v1-scope.md` and
`docs/KNOWN_LIMITATIONS.md`.

## Compatibility matrix

| Area | Status | Detail |
|---|---|---|
| Vulkan GPU compute | **Supported via Vulkan** | Requires a vendor Vulkan 1.0+ ICD with a compute queue; every capability is queried at runtime, never assumed |
| Reference GPU | **Tested** | AMD Radeon 680M (RDNA 2, UMA), Vulkan 1.4.315, driver 32.0.21043.12001 |
| Other Vulkan GPUs | **Capability-dependent, not verified here** | Intel/NVIDIA devices were not available on the test machine; cross-vendor claims are not made |
| CPU fallback | **Native / Stable** | Scalar + runtime-gated AVX2/FMA; works without any Vulkan driver |
| FP16 / BF16 / INT8 / matrix | **Not claimed** | No tested feature gate or kernel in V1 |
| CUDA source | **Translated subset** | Thirteen documented elementwise/scalar shapes; unsupported constructs fail closed |
| PTX text | **Experimental (small subset)** | `.version` 3.x–8.x and add/sub/mul/div.approx/min/max/fma.rn/mov on %-registers; unknown versions/opcodes fail closed |
| CUBIN / SASS | **Unsupported** | No NVIDIA binary execution on AMD hardware; inspector reports the exact reason |
| GGUF inference | **Out of V1 scope** | Model catalog stores and hashes; every model reports `runnable: false` |

## What HCSUDA is not

* Not a GPU kernel-mode driver. It never installs, replaces, or patches an AMD/Intel/NVIDIA
  display driver, `vulkan-1.dll`, or the Windows Driver Store.
* Not a universal CUDA emulator. NVIDIA CUBIN/SASS binaries cannot execute on AMD hardware.
* Not a drop-in `nvcuda.dll` replacement.
* Not a claim that every Vulkan GPU supports every precision or AI model.
* Not a claim that the GPU is always faster than the CPU.

## Requirements

* Windows 11 x64 (tested: Windows 11 Pro 10.0.26200).
* A vendor GPU driver with a Vulkan 1.0+ ICD for GPU execution. If Vulkan is unavailable the
  CPU backend still runs.
* Build only: Visual Studio 2022 Build Tools (MSVC 14.4x), CMake >= 3.28, Ninja optional,
  Vulkan SDK (headers + `glslc`). None of these are required on end-user machines.

## Build from source (verified)

```powershell
cmake --preset windows-tests
cmake --build --preset windows-tests --parallel
ctest --preset windows-tests --output-on-failure

# Validation-layer profile (requires VK_LAYER_KHRONOS_validation from the Vulkan SDK)
cmake --preset windows-validation
cmake --build --preset windows-validation --parallel
ctest --preset windows-validation --timeout 180 --output-on-failure

# CPU-only build and tests (no Vulkan SDK required)
cmake --preset windows-cpu-only
cmake --build --preset windows-cpu-only --parallel
ctest --preset windows-cpu-only --output-on-failure
```

A portable non-MSVC gate exists for contributors on Linux (core, CPU backend, REST/MCP handler,
IR and translation only — **no** Vulkan backend, native UI or installer):

```bash
cmake --preset linux-cpu
cmake --build --preset linux-cpu --parallel
ctest --preset linux-cpu --output-on-failure   # CPU-only portability gate; count grows with merged slices
```

Outputs land in `build/<preset>/RelWithDebInfo/`:

* `hcsdoctor.exe` — device, capability, memory-budget and built-in kernel inventory report
  (`--json` includes `kernel_count` and `kernels` from `hcsEnumerateKernels`)
* `hcsbench.exe` — reproducible micro-benchmarks (`--json`, `--device`, `--reps`, `--cache-dir`,
  `--list-kernels` prints the runtime kernel inventory; combine with `--json` for structured output)
* `hcscc.exe` — HCSIR v1 → GLSL 450 compute shader (`--input`, `--output`, `--stats`)
* `hcsport.exe` — CUDA source compatibility scan (`--scan <file.cu> [--json]`) and narrow,
  conformance-tested elementwise translation (`--convert <file.cu> [--output out.hcsir]`)
* `hcs_tests.exe` — unit/integration suite

## Quick start: run the tools

```powershell
build\windows-tests\RelWithDebInfo\hcsdoctor.exe
build\windows-tests\RelWithDebInfo\hcsbench.exe --device 0 --reps 25
```

Example output on the reference machine:

```
[0] AMD Radeon(TM) Graphics
    backend      : Vulkan
    kind         : Integrated GPU (unified memory)
    api/driver   : 1.4.315 / 0x00800161
    capabilities : base memory_budget subgroup
    workgroup    : 1024 invocations, max 1024x1024x1024, shared 32 KiB
    subgroup     : 64
    memory       : heap 9569.9 MiB, budget 9091.4 MiB, used 0.0 MiB
```

## First run — check my GPU

After installing the single EXE, run the installed diagnostic:

```powershell
& "$env:LOCALAPPDATA\Programs\HCSUDA\hcsdoctor.exe"
& "$env:LOCALAPPDATA\Programs\HCSUDA\hcsdoctor.exe" --json
```

It prints each Vulkan device with vendor, driver/API version, compute capabilities, subgroup size
and the driver-reported memory budget, plus the CPU backend. If no Vulkan device appears, HCSUDA
still runs in CPU-only mode; install the GPU vendor's current driver to enable acceleration. The
installer never touches the graphics driver or the Vulkan loader.

If a device disappears or a dispatch reports `HCS_E_DEVICE_LOST`, restart the application (and
only then the driver, if the vendor recommends it); logs are under
`%LOCALAPPDATA%\HCSUDA\Logs`. Sanitized diagnostics can be exported from the local console.

## Verification scripts

```powershell
powershell -File scripts\build-test-once.ps1      # one lock-protected build+test cycle
powershell -File scripts\check-secrets.ps1        # credential scan over tracked files
powershell -File scripts\check-openapi.ps1        # OpenAPI 3.1 contract gate
powershell -File scripts\check-artifact.ps1       # installer checksum/secret/import gate
powershell -File scripts\soak.ps1 -Minutes 5       # bounded soak with verified benchmark rows
```

## Browser WebGPU / WebAssembly demo

A separate, static browser demo at <https://hcsuda-webgpu-demo.vercel.app> (source:
`webgpu-demo/`) covers twenty-one of the built-in kernel shapes: vecadd, scale, sum/min/max
reductions, scan, histogram, matmul, transpose, matadd, matsub, matscale, matvec, GEMM, dot
product, clamp, vecsub/vecmul/vecdiv and fill/copy. The four remaining native kernels are not
mirrored: `reduce_final_f32`, `reduce_max_final_f32`, `reduce_min_final_f32` and
`scan_add_offsets_f32`, which are host-side second stages in the demo by design. WebGPU executes each kernel; a WebAssembly module computes the CPU reference.
Inputs are user-configurable (kernel, sizes, alpha, groups, warmup/reps) and can be shared via URL
parameters. Results are downloadable as JSON/CSV; a canvas visualises measured output, a benchmark
table reports wall-clock median/p10/p90, and an interactive "kernel race" is explicitly labelled a
demo. This is **not** the native HCSUDA runtime, uses no Vulkan backend or C ABI, and makes no
performance claim. If WebGPU is unavailable the page reports that explicitly.

## Local REST API and MCP

```powershell
.\hcsbridge-rest.exe --port 8710
# stderr prints a fresh 64-hex bearer token; nothing is persisted or hardcoded.
Invoke-RestMethod http://127.0.0.1:8710/api/v1/health
Invoke-RestMethod http://127.0.0.1:8710/api/v1/devices `
  -Headers @{ Authorization = 'Bearer <token-from-stderr>' }
# The console itself: http://127.0.0.1:8710/ui/

.\hcsbridge-mcp.exe   # stdio JSON-RPC; stdout carries protocol messages only
```

Both services bind locally by default, use bounded inputs and expose no shell, arbitrary file read
or download tool. The console embeds its token for same-origin browser use; see
`docs/KNOWN_LIMITATIONS.md` for the same-user trust boundary.

## Minimal C API example

```c
#include <hcsuda/hcsuda.h>

hcsInit(NULL);

/* Optional: discover the built-in kernels at runtime (additive API, ABI v1). */
uint32_t kernelCount = 0;
hcsEnumerateKernels(NULL, &kernelCount);  /* first call returns the count */

hcsDevice device;
hcsGetDevice(0, &device);                 /* 0 = highest-capability device */

hcsContextDesc cdesc = { sizeof(cdesc), 0, 0 };
hcsContext ctx;
hcsCreateContext(device, &cdesc, &ctx);

hcsBufferDesc bdesc = { sizeof(bdesc), HCS_BUFFER_USAGE_STORAGE, 4096, 0 };
hcsBuffer a, b, c;
hcsBufferCreate(ctx, &bdesc, &a);
hcsBufferCreate(ctx, &bdesc, &b);
hcsBufferCreate(ctx, &bdesc, &c);

struct { uint32_t n; float alpha; uint32_t pad0, pad1; } pc = { 1024, 1.5f, 0, 0 };
hcsDispatchDesc d = { 0 };
d.struct_size = sizeof(d);
d.buffer_count = 3;
d.buffers[0] = a; d.buffers[1] = b; d.buffers[2] = c;
d.group_count_x = (1024 + 63) / 64;
d.group_count_y = 1; d.group_count_z = 1;
d.push_constants_size = sizeof(pc);
/* memcpy(&d.push_constants, &pc, sizeof(pc)); then dispatch */

hcsKernel kernel;
hcsKernelCreate(ctx, "vecadd_f32", &kernel);
hcsDispatch(kernel, &d, NULL);            /* synchronous in V1 */

hcsKernelDestroy(kernel);
hcsBufferDestroy(a); hcsBufferDestroy(b); hcsBufferDestroy(c);
hcsDestroyContext(ctx);
hcsShutdown();
```

Buffer upload/download are host-visible operations in V1. `group_count_x/y/z` must all be
`>= 1`; a zero count is rejected instead of silently doing nothing.

## Benchmarks (reference machine, real measurements)

Hardware: AMD Ryzen 7 7735HS, Radeon 680M (integrated, UMA), Windows 11 26200,
AMD driver 32.0.21043.12001, Vulkan 1.4.315, HCSUDA 0.1.0 RelWithDebInfo.

Method: warm-up 5, 25 repetitions, each sample is **one dispatch including submit + fence
wait** (V1 dispatches are synchronous). Median and p10/p90 reported. Every row is checked
against an independently computed host reference (`verified: true` in JSON). Raw JSON:
`benchmarks/baselines/radeon680m-2026-11-25.json`.

`scan_f32` handles chunks longer than one workgroup by iterating over 256-element blocks, so the
benchmark uses 256 groups for 1 Mi elements and the result stays fully verified.

| Kernel | Size | Vulkan median | Vulkan GB/s | CPU median | CPU GB/s |
|---|---|---|---|---|---|
| vecadd_f32 | 1,048,576 | 0.271 ms | 46.5 | 1.287 ms | 9.8 |
| scale_f32 | 1,048,576 | 0.220 ms | 38.1 | 1.264 ms | 6.6 |
| reduce_sum_f32 | 1,048,576 (256 groups) | 0.150 ms | 28.0 | 1.173 ms | 3.6 |
| matmul_f32 | 256³ | 0.208 ms (161 GFLOP/s) | 3.8 | 1.918 ms (17.5 GFLOP/s) | 0.4 |
| scan_f32 | 1,048,576 (256 chunks) | 0.088 ms | 95.8 | 1.133 ms | 7.4 |
| transpose_f32 | 256² | 0.134 ms | 3.9 | 1.061 ms | 0.5 |
| matvec_f32 | 256² | 0.125 ms (1.05 GFLOP/s) | 2.1 | 1.087 ms (0.12 GFLOP/s) | 0.2 |
| gemm_f32 | 256³ (alpha=2, beta=0) | 0.312 ms (107 GFLOP/s) | 2.5 | 2.704 ms (12.4 GFLOP/s) | 0.3 |
| dot_f32 | 1,048,576 (256 groups) | 0.336 ms (6.2 GFLOP/s) | 24.9 | 1.093 ms (1.9 GFLOP/s) | 7.7 |
| fill_f32 | 1,048,576 | 0.266 ms | 15.8 | 1.024 ms | 4.1 |
| copy_f32 | 1,048,576 | 0.274 ms | 30.7 | 1.064 ms | 7.9 |
| clamp_f32 | 1,048,576 | 0.289 ms | 29.0 | 1.016 ms | 8.3 |
| vecsub_f32 | 1,048,576 | 0.643 ms | 19.6 | 1.099 ms | 11.5 |
| vecmul_f32 | 1,048,576 | 0.391 ms | 32.2 | 1.118 ms | 11.3 |
| vecdiv_f32 | 1,048,576 | 0.445 ms | 28.3 | 1.103 ms | 11.4 |
| matadd_f32 | 256² | 0.090 ms | 8.8 | 1.006 ms | 0.8 |
| matsub_f32 | 256² | 0.136 ms | 5.8 | 1.087 ms | 0.7 |
| matscale_f32 | 256² | 0.138 ms | 3.8 | 1.074 ms | 0.5 |

`matvec_f32` and `gemm_f32` were measured separately with 2 warm-ups and 5 repetitions on the same
reference machine; their full JSON (hardware, driver, command, timing scope and verification) is in
`benchmarks/baselines/radeon680m-2026-11-29-matvec.json` and
`benchmarks/baselines/radeon680m-2026-11-29-gemm.json` and
`benchmarks/baselines/radeon680m-2026-11-29-dot.json`. GEMM uses `beta=0` so repeated dispatches
stay idempotent; non-zero beta is covered by conformance test KC-19. This build exports summary
statistics only, not per-repetition raw samples.

These are single-run medians on one machine, not SOTA claims. On UMA hardware "GB/s" refers
to shared system memory traffic. Buffers are host-visible in V1; a device-local + staging
path is planned.

## Memory model (UMA honesty)

The Radeon 680M shares system memory. HCSUDA queries `VkPhysicalDeviceMemoryProperties` and
`VK_EXT_memory_budget`, reports the real heap/budget/usage values the driver exposes, and
applies a conservative allocation cap (3/4 of the reported budget, capped at 6 GiB for the
default context). It never assumes that all installed RAM is available, and it never reports
a fabricated "VRAM" size.

## CUDA migration status

`hcsport --scan` classifies CUDA constructs as manual port required or unsupported with line
and column information. `hcsport --convert` translates exactly eleven documented elementwise/scalar kernels
shapes and fails closed on everything else (TR-01..04). CUBIN/SASS and PTX text are out of scope
on AMD hardware. See `docs/api/hcsport.md`, `docs/compatibility/cuda-api-matrix.md` and the per-statement
`docs/compatibility/CUDA_SHAPE_COVERAGE.md`. The web-backed boundaries and next binary-migration
slices are in `docs/release/RESEARCH_2026_BINARY_MIGRATION.md`.

```powershell
hcsport --scan tests\fixtures\cuda\vecadd.cu --json
hcsport --convert tests\fixtures\cuda\vecadd.cu --output out.hcsir
```

The second command prints `hcsport: translated the supported elementwise subset; host code still
requires manual review.` and writes a versioned module beginning with `hcsir 1`,
`kernel vec_add_f32`, three `f32` buffers and `local_size 64`. Unsupported constructs produce a
report with `translated: 0` instead of silently generating incorrect code.

## V1 gate status

A criterion-by-criterion, evidence-linked status of the V1 release gates is in
`docs/release/STABLE_GATE_STATUS.md`. It states exactly which items are green, which are
deliberately scoped out and which remain owner-side blockers (signing, clean VM, cross-vendor
hardware). Stable `v1.0.0` is not claimed while those are open.

## Project documents

* `docs/AGENT_STATUS.md` — wave-by-wave status and next actions
* `docs/BUILD_LOG.md` — build commands and outcomes
* `docs/TEST_MATRIX.md` — test IDs, environment, results
* `docs/KNOWN_LIMITATIONS.md` — what does not work yet
* `docs/release/RELEASE_CHECKLIST.md` — gate-by-gate release evidence and honest open items
* `docs/release/README_AUDIT.md` — README requirement-to-evidence mapping
* `docs/api/kernels.md` — built-in kernel contracts
* `docs/architecture/` — ADRs
* `THIRD_PARTY_NOTICES.md`, `SECURITY.md`, `CONTRIBUTING.md`

## License

MIT — see `LICENSE` and `NOTICE`.

**Made with love by HCSMedia & timfromhcs.**
