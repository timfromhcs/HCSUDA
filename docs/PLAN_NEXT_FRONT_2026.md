# Next front: GGUF, PTX, matrix, LLM training/tuning, image/video, LLM/VLM (2026-11-29)

User request: "gguf ptx matrix multiplz cuda finetune und train von echten llms und alles und
image gen und video gen und llm use und vlm als nächstes". This plan separates what HCSUDA can
actually deliver from what needs external models/hardware or is out of scope. No claim may be made
without a test and real evidence.

## Feasible in the next slices (agent-controlled, testable)

| Slice | Deliverable | Gate |
|---|---|---|
| P1 (closed) | Textual PTX importer, **small explicit opcode whitelist**, HCSIR lowering, malformed-input fuzzing; Experimental only | PTX-01..03 tests, unknown version/opcode rejects |
| P2 | Matrix multiply coverage already present (`matmul_f32`, `gemm_f32`); add any further verified tile only if a CPU reference exists | KC conformance, benchmark row |
| P3 (closed) | GGUF adapter **interface** with explicit `not configured` state, model metadata/capability checks; no bundled weights | MV tests, no runnable claim without real model |
| P4 (stored, adapter not configured) | Local LLM/VLM use through a user-provided, approved adapter; actual backend/offload reported | Real inference on user-provided model; otherwise scoped out |
| P5 | Media assets (original HCSUDA image/short video) via agent tools, not a runtime feature | User-visible asset, no runtime claim |

## Not feasible / explicitly out of scope (with reason)

* **CUDA finetuning/training of real LLMs**: needs gradient/optimizer kernels, training data, weights
  and large compute. HCSUDA V1 has no autograd, no optimizer, no training dataset path. This is a
  roadmap item, not a V1 feature; never claim it.
* **Generic CUBIN/SASS → AMD execution**: NVIDIA machine code is architecture-specific; impossible
  on Radeon. Inspector reports metadata only (`executable:false`).
* **Generic PTX/fatbin execution**: only a tested textual subset can be lowered; binaries cannot.
* **Bundled model weights / downloads without user action**: local-first policy forbids it.

## Order of work

1. P1 closed first (self-contained, testable, no external assets).
2. P3 closed. P4: user-requested Apache-2.0 weights are on D: (see docs/models/LOCAL_WEIGHTS_INVENTORY.md) but no inference adapter is integrated; remain
   documented as not configured.
3. P5 on explicit request; generated media is a branding/demo asset, not proof of runtime capability.
4. Every slice ends with build → test → fix → commit → push → hosted CI; never mark a gate green
   without evidence.

## Honest product phrase

HCSUDA is a Vulkan-based cross-vendor compute runtime with a CUDA-source migration subset, a
bounded binary inspector, and an experimental textual PTX importer. It is not CUDA, does not run
NVIDIA binaries on AMD, and does not train or fine-tune LLMs in V1.
