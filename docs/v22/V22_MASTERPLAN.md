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
## 2026-12-08 license + format check (V22-001, part 1)

- `razoring/diffusion.gguf`: **MIT** license confirmed (`/license` → spdx_id MIT), 1 star.
- README verdict: "**Unmodified GGUF Weights**: Loads standard GGUF models directly" — it is a
  CUDA-13-only inference engine consuming llama.cpp-style GGUF; **no new container format exists
  to reverse**. Marlin repacking happens in-VRAM at load time on NVIDIA only.
- Consequence: V22-001 as "new format spike" is **disproven by evidence**. The V21 reader
  (`inspectGgufTensors`) already covers any such model's tensor table.
- V22-001 redefined: end-to-end proof that a real public GGUF (any license-clean small model)
  passes our reader + fit classification — using the existing HF catalog surface with the owner
  visible URL/size/hash rule. V22-002 (diffusion_reader) is dropped unless a genuinely new
  container appears.
