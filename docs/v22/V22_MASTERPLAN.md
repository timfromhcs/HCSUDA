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

---

# Endless-work loop state (2026-12-08, consolidated)

## Completed this session (chronological)
1. Repo analysis V8→V20, CI fmt fix, MCP stack repair (33/33 → 32/32 consolidated), rc.2 + rc.3 releases published with digest-verified assets.
2. V21 masterplan from 3 research rounds; V21-001..010 fully executed.
3. V21.1 performance wave: split GEMV family (Q8_0/F16/Q4_0), dequant family (Q8_0/F16/Q4_0), program-path tests, Studio kernel table, pythonic surface, doctor probes.
4. V22 masterplan + seed scan + readiness audit.

## Current kernel registry (34)
dequant: q8_0, f16, q4_0 · gemv split: q8_0, f16, q4_0 · gemv simple: q8_0, f16
plus 26 pre-existing kernels. All verified vs CPU oracles.

## Measured (680M, verified, submit+wait)
gemv_q8_0_split 0.120–0.146 ms · gemv_f16_split 0.170–0.179 ms · dequant_q8_0 0.180 ms · dequant_f16 0.218 ms

## CI streak
34 consecutive green commits (7fb38f4 → a3f491a), all presets, hosted + local.

## Open (owner-blocked, unchanged)
A1 signing, A2 clean VM, A3 Intel/NVIDIA, physical Android.

## Loop continues
Next candidate slices: Q6_K/Q4_K layouts (need CPU oracle kernels first), RSI-loop GEMV integration, chipsStar provisioning (owner), rc.4/stable decision (owner).

## 2026-12-08 addition: Q6_K/Q4_K prerequisites scoping

- Q6_K/Q4_K CPU oracles do not exist in `src/memory/hdd_ram_buffer.cpp` yet (only Q8_0/Q4_0/F16).
- Q6_K layout is complex (210-byte superblocks: ql[128] interleaved low-2-bits, qh[32] high bits,
  6-bit sc[16] scales+mins). Implementation MUST follow `ggml.c` `dequantize_row_q6_K_ref`
  exactly — the reference will be fetched from `ggml-org/llama.cpp` at implementation time and
  the ggml MIT license noted in THIRD_PARTY_NOTICES.
- Slice order: (1) fetch ggml.c reference + add CPU `quantizeF32ToQ6_K`/`dequantizeQ6_KToF32`,
  (2) differential tests vs reference values, (3) Vulkan shader, (4) split GEMV variant.
- No Q6_K claims until step 2 passes.
