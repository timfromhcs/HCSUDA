# HCSUDA 4.0.0-rc.2 — release notes

This is a **release candidate** of the 3.0.0 line, not a stable `v3.0.0` claim. Code signing, a
clean-VM install test and cross-vendor GPU verification remain open external gates (A1–A3 in
`docs/PLAN_NEXT_STABLE.md`). All earlier `v0.1.0-rc.*`, `v1.0.0-rc.*`, and `v2.0.0` tags remain
available.

**Local artifact:** `HCSUDA-Setup-x64.exe`, unsigned, SHA-256
`21000B45AF3BA0FBA601AD8369B5D09D5058802D8A627DEE76A2175E24476592`.
**Cloud artifact:** <https://hcsuda-webgpu-demo.vercel.app> (standalone WebGPU/WASM demo, twenty-one
kernel references — not the native runtime).

## What is included

* **Runtime:** C ABI v1 (additive `hcsEnumerateKernels`), reported product version `1.0.0`; device discovery and capability
  reporting; host-visible buffers with a conservative memory cap; synchronous and asynchronous
  dispatch; HEvent flow markers; bounded HCSGraph replay.
* **Backends:** Vulkan (dynamic `vulkan-1.dll` load, no bundled loader or driver) and CPU
  (scalar + runtime AVX2/FMA), with explicit backend reporting and CPU-only mode.
* **Kernels:** vecadd, scale, sum/min/max reductions, clamp, chunked scan, transpose, FP32 matmul,
  256-bin histogram, matadd, matsub, matscale, vecsub/vecmul/vecdiv, fill/copy/clear, matvec, GEMM
  and partial dot
  product — each compared
  against a CPU reference. The browser demo carries twenty-one of these kernels.
* **Compiler path:** HCSIR v1 verifier/interpreter (including `div`), HCSCC GLSL lowering, and GPU
  execution of generated SPIR-V via an experimental program API.
* **Migration:** `hcsport --scan` plus thirteen conformance-tested CUDA source shapes with 1-D and
  row-major 2-D indexing; bounded read-only CUBIN/fatbin/PTX inspection (ELF class, e_machine, sm target). **No CUBIN/SASS execution**.
* **Models:** local catalog with SHA-256, path allowlist and format inspection — storage only;
  every model is reported `runnable: false`.
* **Local services:** REST on `127.0.0.1` with random bearer token, bounded bodies, Origin checks, static compatibility endpoint
  and rate limit; MCP stdio with seven read-only tools, including a static CUDA compatibility report and safe model
  metadata lookup; self-contained
  browser UI with live data.
* **Packaging:** unsigned single-file native EXE, per-user silent install/uninstall, SHA-256.

## Evidence (current `main`; this rc.31 EXE was rebuilt from it)

* 198/198 native tests on the Vulkan profile, 194/194 CPU-only tests, 198/198 Vulkan validation-layer
  tests; hosted CI 9/9 green (latest run IDs in `docs/TEST_MATRIX.md` and
  `docs/release/STABLE_GATE_STATUS.md`).
* Secret scan over all tracked files (198), OpenAPI 3.1 contract gate (12 paths), document-consistency
  gate (`tests=198/198`), artifact import scan, shader build-list coverage (25/25) and a
  twenty-one-kernel WASM reference gate all pass. A verified `dot_f32` benchmark row
  (1 Mi elements, 256 groups, Vulkan median 0.482 ms / CPU 0.981 ms, both `verified:true`) is
  recorded in `benchmarks/baselines/radeon680m-2026-11-29-dot.json`.
* `hcsbench` provides `--list-kernels` (25 built-in kernels from the runtime) and verified
  `matvec_f32`, `gemm_f32`, `dot_f32`, `fill_f32`, `copy_f32`, `clamp_f32`, `vecsub/vecmul/vecdiv`
  and `matadd/matsub/matscale` rows (36 verified rows in total) with
  2 warm-ups and 5 repetitions. GEMM uses `beta=0` for idempotent repetition (non-zero beta is
  covered by KC-19). Full methodology in `benchmarks/baselines/radeon680m-2026-11-29-matvec.json`
  and `radeon680m-2026-11-29-gemm.json`. No speedup or SOTA claim is made.
* Install, uninstall, same-version and cross-version upgrades tested on the reference machine
  (INS-01..04); the system Vulkan loader and AMD driver were unchanged.
* 60-minute soak with bounded allocations (SOAK-02); no performance superiority claim is made.

## Explicitly not part of this RC

GGUF inference adapter, broader PTX coverage (the scalar subset is Experimental), Qt/WebView2 shell, Streamable HTTP MCP, timeline semaphores,
multi-GPU, CUDA library ABI compatibility, CUBIN/SASS execution and code signing. Division by zero
in translated CUDA source is not portable and remains the caller's responsibility. See
`docs/release/v1-scope.md`.

## Remaining verification before a stable `v1.0.0` tag

Code signing with a publisher certificate, clean-VM install/upgrade and cross-vendor GPU hardware.
These are tracked in `docs/release/EXTERNAL_BLOCKERS.md` and `docs/PLAN_NEXT_STABLE.md`.
