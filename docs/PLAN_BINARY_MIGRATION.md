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

## Phase 1 — safe binary inspector
- [x] Bounded parser for CUDA fatbin/CUBIN container headers: size limits, no unbounded reads,
      no execution, no driver interaction.
- [x] Classify sections: ELF/CUBIN, textual PTX, unknown/compressed; report exact reason when
      migration is unsupported.
- [x] CLI surface: `hcsport --inspect <file> [--json]` with structured output.
- [x] Unit tests: empty/truncated/oversized/magic-mismatch inputs fail closed; small synthetic
      containers classified correctly.
- [x] Docs: compatibility matrix explicitly separates "inspect/report" from "supported/executable".

## Phase 2 — matrix operation expansion (tested subset, not "all")
- [x] Inventory current matrix kernels: `matmul_f32`, `transpose_f32` (native + browser demo).
- [x] Add one additional verified matrix primitive with CPU reference + Vulkan/WebGPU tests.
- [x] Document the exact supported subset; list remaining matrix ops as unsupported/roadmap.

## Phase 3 — gates and release
- [x] Unit/API tests, static analysis, secret/OpenAPI/artifact gates, hosted CI 8/8.
- [x] README/compatibility matrix/release notes updated; new tag if artifacts change.

## Exit
All boxes checked with real evidence. CUBIN execution stays **Unsupported** with an actionable
message; matrix claims cover only kernels with conformance tests.


