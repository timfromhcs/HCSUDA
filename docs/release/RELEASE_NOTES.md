# HCSUDA 1.0.0-rc.8 — release notes

This is a **release candidate** of the 1.0.0 line, not a stable `v1.0.0` claim. Code signing, a
clean-VM install test and cross-vendor GPU verification remain open external gates (A1–A3 in
`docs/PLAN_NEXT_STABLE.md`). Earlier `v0.1.0-rc.1`–`rc.5` and `v1.0.0-rc.1`–`rc.7` tags remain
available.

**Local artifact:** `HCSUDA-Setup-x64.exe`, unsigned, SHA-256
`0EFE97E8160D400287D49CFE791B40C069E210EA555FA3BC3ABF1A2FB5D9BDE8`.
**Cloud artifact:** <https://hcsuda-webgpu-demo.vercel.app> (standalone WebGPU/WASM demo, twelve
kernel references — not the native runtime).

## What is included

* **Runtime:** C ABI v1, reported product version `1.0.0`; device discovery and capability
  reporting; host-visible buffers with a conservative memory cap; synchronous and asynchronous
  dispatch; HEvent flow markers; bounded HCSGraph replay.
* **Backends:** Vulkan (dynamic `vulkan-1.dll` load, no bundled loader or driver) and CPU
  (scalar + runtime AVX2/FMA), with explicit backend reporting and CPU-only mode.
* **Kernels:** vecadd, scale, two-stage reduce, global scan pipeline, transpose, FP32 matmul,
  256-bin histogram, matadd, matsub, matscale, matvec and GEMM (`C = alpha*A*B + beta*C`) — each
  compared against a CPU reference. GEMM is also available in the browser demo (WGSL + WASM reference).
* **Compiler path:** HCSIR v1 verifier/interpreter with a verified `div` opcode and GLSL `/`
  lowering, HCSCC GLSL generation, build-time `glslc` validation, experimental SPIR-V program API.
* **Migration:** `hcsport --scan` plus a conformance-tested translation subset of eleven CUDA
  source shapes — vecadd, vecsub, vecmul, vecdiv, vecscale, fma, axpby and four scalar-broadcast
  forms — with 1-D and row-major 2-D indexing. Bounded read-only inspection of CUBIN, fatbin and
  textual PTX, including bounded embedded-payload counts; **no CUBIN/SASS execution**.
* **Models:** local catalog with SHA-256, path allowlist and format inspection — storage only;
  every model is reported `runnable: false`.
* **Local services:** REST on `127.0.0.1` with random bearer token, bounded bodies, Origin checks
  and rate limit; MCP stdio with read-only tools; self-contained browser UI with live data.
* **Packaging:** unsigned single-file native EXE, per-user silent install/uninstall, SHA-256.

## Evidence

* 107/107 native tests, 100/100 CPU-only tests, 100/100 Vulkan validation-layer tests; hosted CI
  all eight jobs green (run IDs in `docs/TEST_MATRIX.md`).
* Secret scan over 154 tracked files, OpenAPI 3.1 contract gate (9 paths), artifact import scan,
  and an twelve-kernel WASM reference gate all pass.
* `hcsbench` includes verified `matvec_f32` and `gemm_f32` rows at 256 elements/dimension with
  2 warm-ups and 5 repetitions. GEMM uses `beta=0` for idempotent repetition (non-zero beta is
  covered by KC-19). Full methodology in `benchmarks/baselines/radeon680m-2026-11-29-matvec.json`
  and `radeon680m-2026-11-29-gemm.json`. No speedup or SOTA claim is made.
* Install, uninstall, same-version and cross-version upgrades tested on the reference machine
  (INS-01..04); the system Vulkan loader and AMD driver were unchanged.
* 60-minute soak with bounded allocations (SOAK-02); no performance superiority claim is made.

## Explicitly not part of this RC

GGUF inference adapter, PTX importer, Qt/WebView2 shell, Streamable HTTP MCP, timeline semaphores,
multi-GPU, CUDA library ABI compatibility, CUBIN/SASS execution and code signing. Division by zero
in translated CUDA source is not portable and remains the caller's responsibility. See
`docs/release/v1-scope.md`.

## Remaining verification before a stable `v1.0.0` tag

Code signing with a publisher certificate, clean-VM install/upgrade and cross-vendor GPU hardware.
These are tracked in `docs/release/EXTERNAL_BLOCKERS.md` and `docs/PLAN_NEXT_STABLE.md`.
