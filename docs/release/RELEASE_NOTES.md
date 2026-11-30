# HCSUDA 4.0.0-rc.2 — release notes

This is a **release candidate** of the `4.0.0` line, not a stable `v4.0.0` claim. Code signing,
a clean-VM install test and cross-vendor GPU verification remain open external gates (A1–A3 in
`docs/MASTERPLAN_V4_STABLE.md`). Earlier `v0.1.0-rc.*`, `v1.0.0-rc.*`, `v2.0.0`, `v3.0.0-rc.*`
and `v4.0.0-rc.1` tags remain available as history.

**Local artifact:** `HCSUDA-Setup-x64.exe`, unsigned, SHA-256
`21000B45AF3BA0FBA601AD8369B5D09D5058802D8A627DEE76A2175E24476592`, 1,718,784 bytes.
**Cloud artifact:** <https://hcsuda-webgpu-demo.vercel.app> (standalone WebGPU/WASM demo with
twenty-one kernel references — **not** the native runtime).

## What is included

* **Runtime:** C ABI v1, reported product version `4.0.0`; device discovery and capability
  reporting; host-visible buffers with a conservative memory cap; synchronous and asynchronous
  dispatch; HEvent flow markers; bounded linear HCSGraph replay.
* **Backends:** Vulkan (dynamic `vulkan-1.dll` load, no bundled loader or driver) and CPU
  (scalar + runtime AVX2/FMA), with explicit backend reporting and CPU-only mode.
* **Kernels:** 25 verified built-in kernels (`hcsbench --list-kernels total=25`): vecadd, scale,
  sum/min/max reductions, clamp, chunked scan, transpose, FP32 matmul/GEMM, histogram, matadd,
  matsub, matscale, vecsub/vecmul/vecdiv, fill/copy/clear, matvec and partial dot product.
* **Compiler/migration:** HCSIR v1 verifier/interpreter/GLSL lowering and GPU SPIR-V execution via
  the experimental program API; `hcsport` with thirteen conformance-tested CUDA source shapes and
  1-D/row-major 2-D indexing; bounded read-only CUBIN/fatbin/PTX inspection; experimental scalar
  PTX subset. **No CUBIN/SASS execution.**
* **Memory:** `HddRamStreamBuffer` with overflow-safe F16/Q8_0/Q4_0 streaming and an
  `VK_EXT_memory_budget`-driven conservative cap.
* **Models/catalog:** local catalog with SHA-256, path allowlist, GGUF header/tensor inspection,
  J-Space SAE tooling — storage/inspection stays `runnable:false` in the stable catalog.
* **Experimental CLI (`hcsinfer`):** GGUF LLM inference through external `llama-cli` Vulkan,
  native LoRA/train-from-scratch/autoresearch, `quantize`/`stream-quant`, and `image-studio`
  Auto-Fit + 2× Lightroom proof. `agent-bench` is a **3-prompt local smoke check, not SWE-bench**.
* **Services/UI:** REST on `127.0.0.1` with random bearer token, bounded bodies, Origin checks and
  rate limit; MCP stdio with read-only tools pinned to protocol `2025-11-25`; local browser UI.
* **Packaging:** unsigned single-file native EXE, per-user silent install/uninstall, SHA-256;
  cross-platform `hcsuda-4.0.0a1-py3-none-any.whl`.

## Evidence (measured on the rc.2 code commit `3d9516f`, 2026-11-30)

* `windows-tests`: **211/211** HCS tests, `ctest` 2/2. `windows-cpu-only`: **207/207**, 2/2.
* `windows-validation`: **211/211** with `VK_LAYER_KHRONOS_validation` enabled, zero errors.
  `windows-analyze` and `windows-release` build clean; release `ctest` 2/2.
* Hosted CI runs `46526542600` (CI, 9/9 jobs) and `46526542620` (Python Wheels, 3/3 jobs)
  `success` on `0137462` (the commit containing this truth-alignment slice).
* Secret scan over 243 tracked files, OpenAPI gate (12 paths / 8 required endpoints), document
  consistency (`tests=211/211`), artifact import scan, 25/25 shader build-list coverage and a
  21-kernel WASM reference gate all pass.
* Install/uninstall and in-place/cross-version upgrades tested on the reference machine
  (INS-01..04); the system Vulkan loader and AMD driver were unchanged.
* Bounded 60-minute soak (SOAK-02) and randomized fuzz (STR-03) pass. No performance-superiority
  claim is made; benchmarks carry hardware, warm-up, repetitions and verified status in
  `benchmarks/baselines/`.

## Explicitly not part of this RC

Stable GGUF inference adapter (the CLI is experimental), generic PTX/CUBIN/SASS execution,
Qt/WebView2 native shell (ADR-0003 selects the local browser console), Streamable HTTP MCP,
timeline semaphores, multi-GPU, CUDA library ABI compatibility, code signing and clean-VM QA.
`hcsinfer agent-bench` is not an SWE-bench score. See `docs/release/v1-scope.md` and
`docs/KNOWN_LIMITATIONS.md`.

## Remaining verification before a stable `v4.0.0` tag

Code signing with a publisher certificate (A1), clean-VM install/upgrade (A2) and cross-vendor
GPU hardware (A3). These are tracked in `docs/release/EXTERNAL_BLOCKERS.md` and
`docs/MASTERPLAN_V4_STABLE.md`. No stable tag is created while any of them is open.
