# Binary/CUDA migration work plan (honest scope)

Created 2026-11-29 after the user asked to work on CUBIN and other binaries, "full CUDA
translation", matrix operations and CUBIN use.

## Non-negotiable boundary (AGENTS.md 0.1 / 6.1)

* CUBIN/SASS is NVIDIA GPU machine code. It **cannot execute on AMD Radeon hardware** and HCSUDA
  will not claim otherwise.
* No NVIDIA binaries, headers or proprietary code are bundled or decompiled.
* "Full CUDA compatibility" is not a valid V1 claim. The accurate phrase remains: HCSUDA offers a
  Vulkan-based cross-vendor runtime with a CUDA-source migration subset.
* Therefore the deliverable is a **safe inspector + migration report**, not a CUBIN executor.

## Phase 1 — safe binary inspector (closed)
- [x] Bounded parser for CUDA fatbin/CUBIN container headers: size limits, no unbounded reads,
      no execution, no driver interaction.
- [x] Classify sections: ELF/CUBIN, textual PTX, unknown; report exact reason when unsupported.
- [x] CLI surface: `hcsport --inspect <file>` with structured JSON output.
- [x] Unit tests: empty/truncated/oversized/unknown inputs fail closed; synthetic containers
      classified correctly (BIN-01/02).
- [x] Docs: compatibility matrix separates inspect/report from supported/executable.

## Phase 2 — matrix operation expansion (closed, tested subset)
- [x] Inventory existing matrix kernels: `matmul_f32`, `transpose_f32`.
- [x] Add verified `matadd_f32` with CPU + Vulkan conformance tests (KC-15/16).
- [x] Mirror `matadd_f32` in the browser demo with WASM reference and WebGPU WGSL.
- [x] Document the exact subset; remaining matrix ops stay unsupported/roadmap.

## Phase 3 — gates and release (in progress)
- [ ] Full local gates after this change: native tests, CPU-only, validation, analyze.
- [ ] Security/contract gates: check-secrets, check-openapi, check-artifact, WASM gate.
- [ ] Hosted CI 8/8 green on the merged `main` commit.
- [ ] Rebuild installer + Vercel demo if artifacts changed; update README and tag if needed.

## Exit
All boxes checked with real evidence. CUBIN execution stays **Unsupported** with an actionable
message; matrix claims cover only kernels with conformance tests.
