# HCSUDA V22 Masterplan — diffusion-in-GGUF + Pythonic kernel surface (seed)

> **Status:** Draft (2026-12-08). Grows out of the 2026-12-08 seed scan in
> `docs/v21/EVIDENCE_INDEX.md` (GitHub-API-sourced, reproducible).
> **Contract:** same rules as V21 — evidence before claims, fail closed, one slice at a time.

## Seed signals (reproducible via `gh api search/repositories`)

- `razoring/diffusion.gguf` — diffusion weights stored in GGUF containers. Direct continuation
  of the V21 GGUF reader/tensor-table investment. License to be checked before any code is read.
- Vulkan 1.3/1.4 pure-compute stacks (software rasterizer ICDs) — capability-gate reference.
- Pythonic GPU-kernel packages — surface idea for `/api/v1/kernels` consumers.

## Work items (draft, order TBD after license check)

| ID | Item | Gate |
|---|---|---|
| V22-001 | Diffusion-in-GGUF feasibility spike: inspect a public, license-clean diffusion-GGUF sample; map tensor naming/layout vs. our `inspectGgufTensors` | License check first; no weight download without owner-visible URL+size+hash |
| V22-002 | `diffusion_reader` module on top of `inspectGgufTensors` (read-only, bounded) | Unit tests with synthetic fixtures, no network |
| V22-003 | Pythonic kernel surface: `python/hcsuda/kernels.py` over `/api/v1/kernels` + wheel test | Pure-Python; wheel smoke |
| V22-004 | Vulkan 1.4 pure-compute capability probes in `hcsdoctor` | Diagnostic only |
| V22-005 | V22 readiness audit + release candidate | Full sweep |

## Non-goals carried forward

- No CUDA-binary execution claims (unchanged).
- No model downloads bundled; downloads stay explicit user actions with URL/size/hash visible.
- chipStar oracle stays pinned-and-deferred until an approved LLVM 18–20 toolchain exists.