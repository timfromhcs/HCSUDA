# HCSUDA 1.0.0-rc.2 — release notes

This is a **release candidate** of the 1.0.0 line, not a stable `v1.0.0` claim. Code signing, a
clean-VM install test and cross-vendor GPU verification remain open external gates (A1–A3 in
`docs/PLAN_NEXT_STABLE.md`). Earlier `v0.1.0-rc.1` through `v0.1.0-rc.5` and `v1.0.0-rc.1` tags remain available.

**Local artifact:** `HCSUDA-Setup-x64.exe`, unsigned, SHA-256
`2BF33465101EFD899E776726F0F237D187772B7BB2B18ECD9CED22B3A6566089`.
**Cloud artifact:** <https://hcsuda-webgpu-demo.vercel.app> (standalone WebGPU/WASM demo, ten
kernel references — not the native runtime).

## What is included

* **Runtime:** C ABI v1, reported product version `1.0.0`; device discovery and capability
  reporting; host-visible buffers with a conservative memory cap; synchronous and asynchronous
  dispatch; HEvent flow markers; bounded HCSGraph replay.
* **Backends:** Vulkan (dynamic `vulkan-1.dll` load, no bundled loader or driver) and CPU
  (scalar + runtime AVX2/FMA), with explicit backend reporting and CPU-only mode.
* **Kernels:** vecadd, scale, two-stage reduce, global scan pipeline, transpose, FP32 matmul,
  256-bin histogram, matadd, matsub and matscale — each compared against a CPU reference.
* **Compiler path:** HCSIR v1 verifier/interpreter, HCSCC GLSL lowering, build-time `glslc`
  validation, GPU execution of generated SPIR-V via an experimental program API.
* **Migration:** `hcsport --scan` plus a conformance-tested translation subset of six CUDA source
  shapes (vecadd, vecsub, vecmul, vecscale, fma, axpby). Bounded read-only inspection of CUBIN,
  fatbin and textual PTX, including bounded embedded-payload counts, with a machine-readable
  report; **no CUBIN/SASS execution**.
* **Models:** local catalog with SHA-256, path allowlist and format inspection — storage only;
  every model is reported `runnable: false`.
* **Local services:** REST on `127.0.0.1` with random bearer token, bounded bodies, Origin checks
  and rate limit; MCP stdio with read-only tools; self-contained browser UI with live data.
* **Packaging:** unsigned single-file native EXE, per-user silent install/uninstall, SHA-256.

## Evidence

* 102/102 native tests, 100/100 CPU-only tests, 100/100 Vulkan validation-layer tests; hosted CI
  all eight jobs green (run IDs in `docs/TEST_MATRIX.md`).
* Secret scan over 150 tracked files, OpenAPI 3.1 contract gate (9 paths), artifact import scan,
  and a ten-kernel WASM reference gate all pass.
* Install, uninstall, same-version and cross-version upgrades tested on the reference machine
  (INS-01..04); the system Vulkan loader and AMD driver were unchanged.
* 60-minute soak with bounded allocations (SOAK-02); no performance superiority claim is made.

## Explicitly not part of this RC

GGUF inference adapter, PTX importer, Qt/WebView2 shell, Streamable HTTP MCP, timeline semaphores,
multi-GPU, CUDA library ABI compatibility, CUBIN/SASS execution and code signing. See
`docs/release/v1-scope.md`.

## Remaining verification before a stable `v1.0.0` tag

Code signing with a publisher certificate, clean-VM install/upgrade and cross-vendor GPU hardware.
These are tracked in `docs/release/EXTERNAL_BLOCKERS.md` and `docs/PLAN_NEXT_STABLE.md`.
