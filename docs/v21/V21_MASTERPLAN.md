# HCSUDA V21 Masterplan — SOTA expansion after the everything-provable RC

> **Status:** Active (created 2026-12-07, Europe/Berlin, on `main` after `v10.2.0-rc.2` at `10134a5`).
> **Evidence base:** 3 documented web-research rounds on 2026-12-07 (sources + retrieval dates inline).
> **Contract:** extends `AGENTS.md` (V9 operating contract); all V20 evidence rules apply unchanged.

## 0. Research rounds (what the plan is built on)

### Round 1 — CUDA-compatibility landscape (retrieved 2026-12-07)

- ZLUDA 5/6 (Rust, Apache-2.0/MIT, runtime PTX→ROCm translation): runs unmodified CUDA 13.1
  binaries on AMD ROCm hardware, 80–90% native perf on many workloads; llama.cpp and Blender run.
  Legal note: NVIDIA EULA forbids CUDA-SDK-derived translation layers; ZLUDA survived by rebuilding
  from pre-AMD code. **Implication for HCSUDA:** binary-level CUDA execution stays out of scope
  (contract rule: no false CUDA compatibility); we keep source-level migration + our own HCSIR
  pipeline and watch ZLUDA as an *external* integration target, not a vendored dependency.
- SCALE (nvcc replacement, free non-commercial beta), BarraCUDA (Apache-2.0, zero-dependency
  source compiler), chipStar (SPIR-V target, stable) remain the correct reference class for our
  `hcsport` source-migration work.
- Decision: **no binary CUDA execution claim, ever**; deepen tested CUDA-source subset instead.

### Round 2 — Local inference stacks on Vulkan (retrieved 2026-12-07)

- llama.cpp Vulkan backend is the portable default for GGUF on AMD/Windows; on RDNA3, a
  from-scratch single-model Vulkan engine beat llama.cpp decode 1.44× with token-exact parity
  (Qwen3.6-35B-A3B, hand-written Q8_0/Q6_K/IQ4_XS GEMV/GEMM at 90–97% of VRAM bandwidth).
- Known Vulkan gap: large hidden sizes (≥4096) can collapse decode bandwidth on some driver/model
  shapes (gfx1201 report, 4.7–6.7× slower than HIP) — per-shape, per-driver; never a blanket claim.
- **Implication:** the highest-value HCSUDA move is *HCSIR-native GGUF dequant + GEMV/GEMM kernels*
  for the exact formats llama.cpp uses, capability-gated per device, benchmarked against
  llama.cpp Vulkan on the same GGUF/card (never vs. CUDA).

### Round 3 — Legal frame for closed-source formats/loaders (retrieved 2026-12-07)

- US: DMCA §1201(f) interoperability carve-out is narrow and purpose-bound; Sega v. Accolade /
  ConnectU fair use for functional elements; contracts can still forbid RE in the US.
- EU: Software Directive Art. 6 makes decompilation-for-interoperability a non-waivable right.
- Clean-room protocol (three walls): analysis agent writes functional spec only → auditor verifies
  no verbatim code/decompilation output → implementation team builds from spec alone.
- **Implication:** HCSUDA may parse/document *openly published* formats (GGUF, SafeTensors, ONNX,
  PTX text subset) freely. For genuinely closed/undocumented container formats or DRM'd loaders:
  clean-room functional-spec process only, no verbatim code, no DRM circumvention, owner approval
  before any new closed-format work item.

## 1. Work items (priority order, one at a time)

| ID | Item | Why now | Legal/claims gate |
|---|---|---|---|
| V21-001 | **GGUF reader in HCSIR land**: read GGUF headers + Q8_0/Q6_K/IQ4_XS/F16 tensor layouts into HCS buffers; round-trip + corruption tests; hash-verified model catalog integration | Round 2: formats are fully documented; unlocks native kernels | Open format; publish exact layout docs; no `Q8_0`-naming unless real GGUF Q8_0 (V8 lesson) |
| V21-002 | **Native dequant kernels** (Q8_0→F32, Q6_K→F32, IQ4_XS→F32) in HCSIR + CPU oracle + Vulkan lowering; differential tests vs. llama.cpp reference values captured as fixtures | Round 2: hand-written dequant is where the 1.44× came from | Compare numerics only; cite llama.cpp as reference oracle with version pin |
| V21-003 | **GEMV/GEMM for dequantized weights** on Vulkan (tile sizes tuned for RDNA3 wave64 + UMA), benchmark protocol per `docs/v9/BENCHMARK_PROTOCOL.md`, same-GGUF/same-card vs. llama.cpp Vulkan only | Round 2 headline result is GEMV bandwidth | No CUDA comparisons; per-shape caveats mandatory |
| V21-004 | **hidden-size regression probe**: replicate the ≥4096 hidden-size Vulkan decode collapse as a *diagnostic* in `hcsdoctor` (per-device capability note, not a failure) | Round 2 honest caveat | Diagnostic only; no perf promises |
| V21-005 | **ZLUDA interop lane (experimental, Tier A)**: optional, explicitly opt-in adapter that runs an external ZLUDA install for CUDA-binary *side-by-side* workloads; HCSUDA never ships or patches drivers; results labelled `externally_blocked` unless ZLUDA present | Round 1: best-of-breed external | No bundling without owner approval; NVIDIA EULA risk documented; ADR first |
| V21-006 | **chipStar/SCALE output as additional `hcsport` fixtures**: compile the same CUDA fixtures through chipStar (SPIR-V) and compare against HCSIR lowering as an independent oracle | Round 1: stable, Apache-2.0 | Vendor-neutral; pin versions; record licenses in SBOM |
| V21-007 | **SafeTensors + ONNX external-data loaders** for the model vault (open formats, hash-verified, quota-bound) | Vault completeness; Android line benefits | Fully open specs |
| V21-008 | **Closed-format intake protocol**: if a closed container/loader is ever requested, execute the Round-3 clean-room process (spec → audit → implement), else refuse-and-record | Round 3 legal frame | Owner sign-off mandatory per format |
| V21-009 | **Mobile V21**: bring GGUF catalog + dequant path to SHWTY Mobile local engine behind a storage quota; keep ONNX SmolLM2 default | Extends proven rc.2 mobile line | Same memory-cap rules |
| V21-010 | **Stable-tag readiness audit**: re-run every G0–G13 gate; close what closes; keep A1–A3 visible | After V21-001..004 land | Owner decides stable; never self-declare |

## 2. Execution rules

1. One work item at a time; each lands with tests + evidence + checkpoint in `docs/v9/STATUS.md`.
2. Every perf claim: same runner, same driver, same GGUF, raw samples, `timing_mode` labelled.
3. Every new external dependency: pinned version + license + SBOM entry + notices update.
4. Research decisions get an ADR in `docs/v9/DECISIONS.md` citing the round/source above.
5. Failure records: `docs/v9/FAILURES.md` with the standard classification.

## 3. Download / reverse-engineer / integrate map (as requested by the owner)

- **Download (allowed, license-checked):** GGUF test models from pinned HF repos with license +
  digest recording (Apache-2.0/MIT/OpenRAIL where applicable); chipStar release binaries for
  fixture generation; llama.cpp Vulkan build as benchmark oracle only.
- **Reverse engineering (allowed):** openly published format specs (GGUF/SafeTensors/ONNX/PTX text).
- **Reverse engineering (clean-room only, owner approval first):** any undocumented closed container.
- **Never:** DRM/access-control circumvention; CUDA-binary execution claims; driver patching;
  bundling ZLUDA or proprietary kernels without license + owner sign-off.

## 4. Endless-work protocol (post-plan execution)

- Work items V21-001 → V21-010 in order, bounded sessions with durable checkpoints after each.
- Chat ping timer: every ~25 minutes a one-line status ping in the conversation (current item,
  last gate result, next step) — keeps the session observable without spamming.
- Stop conditions per contract §18: external blockers recorded, never faked; three-approach rule.
