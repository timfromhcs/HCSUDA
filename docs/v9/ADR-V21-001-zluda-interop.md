# ADR-V21-001: ZLUDA as an optional, external, opt-in interop lane (experimental)

**Status:** Accepted (2026-12-07, Europe/Berlin) — no code shipped in this ADR; work item V21-005 follows it.
**Deciders:** autonomous engineering agent under the AGENTS.md V9 contract; owner retains release authority.
**Research base:** websearch round 1 (2026-12-07): ZLUDA 5/6 — Rust runtime translation of CUDA
binaries to ROCm; 80–90% native perf on many workloads; llama.cpp CUDA path and Blender run;
NVIDIA EULA forbids CUDA-SDK-derived translation layers; ZLUDA is Apache-2.0/MIT for its own code.

## Context

HCSUDA's contract bans false CUDA compatibility claims (no CUBIN/SASS execution on non-NVIDIA
Vulkan devices, no `nvcuda.dll` shims). ZLUDA solves binary CUDA on AMD **outside** HCSUDA: it is a
separate runtime installed next to a target application, not a library we can sanely embed.

## Decision

1. HCSUDA **never bundles, downloads, patches, or links** ZLUDA.
2. A Tier-A **experimental** adapter lane may *detect* an existing user-installed ZLUDA
   (`zluda.toml`/dll presence in the user's PATH next to a target app), report its version, and run
   CUDA-dependent tools **side-by-side** with the user's explicit opt-in flag
   (`--allow-external-cuda-shim`). Default: off, never advertised as a stable feature.
3. Every result through this lane is labelled `external_cuda_shim: true` in REST/CLI output and the
   claims ledger records it as **unverified** vendor behavior — never as an HCSUDA capability.
4. No HCSUDA installer or update touches `nvcuda.dll`, ROCm DLLs or ZLUDA files (contract §0.1.4).

## Alternatives considered

- **Embed ZLUDA as a dependency** — rejected: redistribution risk (NVIDIA EULA interpretation),
  driver-adjacent runtime we cannot test on the reference machine, violates local-first minimalism.
- **Vendor SCALE (nvcc replacement)** — rejected: commercial beta, license not redistributable.
- **Keep pure source-migration (hcsport)** — remains the stable lane; this ADR adds no claim to it.

## Consequences

- Users with real CUDA binaries can run them on AMD hardware via their own ZLUDA install while
  HCSUDA stays clean; HCSUDA reports honest provenance (`external_cuda_shim: true`).
- No performance claim may reference ZLUDA numbers as HCSUDA numbers.
- V21-005 work item scope: detection + report only (read-only), no execution orchestration yet.