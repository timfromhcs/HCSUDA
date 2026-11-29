# Training, finetune and media feasibility — research note

Status: **research only.** No implementation, no claim of capability. Created 2026-11-29 by the
cloud agent as the announced slice in `docs/AGENT_COORDINATION.md`.

Every statement below was checked against the upstream source on 2026-11-29. Where something is
not verified, it says so instead of guessing.

## 1. Training / finetune — what the upstream actually provides

`ggml/include/ggml-opt.h` in `ggml-org/llama.cpp` is a real optimisation module, not a stub. It
provides:

* `ggml_opt_dataset` (datapoints + optional labels, shard-based shuffle and batching)
* loss types `MEAN`, `SUM`, `CROSS_ENTROPY`, `MEAN_SQUARED_ERROR`
* optimisers `ADAMW` and `SGD` with `alpha`/`beta1`/`beta2`/`eps`/`wd`
* build stages `FORWARD`/`GRAD`/`OPT`, gradient accumulation steps (`opt_period`)
* `ggml_opt_epoch` and `ggml_opt_fit` as high-level entry points
* result accessors for loss, prediction and accuracy

So **gradient computation and an optimiser exist upstream**. That does not make HCSUDA a trainer.

### 1.1 What HCSUDA would still need (none of this exists today)

| Requirement | Status in HCSUDA |
|---|---|
| Backward graphs for a transformer architecture | Not present; HCSIR has no autograd and no gradient ops |
| Tokenised dataset pipeline with deterministic shuffling | Not present |
| Checkpoint save/load in a training format | Not present |
| Memory plan for activations + gradients + optimiser state | Not present; would far exceed the 6 GiB default cap |
| Reproducibility (seed control, loss curves, validation split) | Not present |

**Consequence:** training/finetuning a real LLM is **not** a V1 feature and must not be advertised.
The honest statement is: "HCSUDA can run inference through an adapter; training is upstream
functionality that HCSUDA does not expose." A LoRA-style finetune would require the upstream
`llama-finetune`/`ggml-opt` path being wired in *and* measured on the reference hardware — a
separate project, not a slice of this cycle.

The loop agent's `docs/models/LOCAL_WEIGHTS_INVENTORY.md` entry for `SmolLM2-135M`
(`model.safetensors`, Apache-2.0) is correctly labelled **inventory only, not trainable by V1**.
That wording is accurate and should stay.

### 1.2 Feasible near-term alternative (honest, small)

Quantisation, not training. Upstream exposes
`llama_model_quantize` + `llama_model_quantize_params` (`include/llama.h`), including `dry_run`,
`target_bpw` and `target_size`. A bounded `hcsgguf --quantize-plan` that reports the **expected**
output size for a target type would be honest, testable, and needs no weights to be bundled.

This is a proposal, not a commitment; it needs the owner's decision like everything else.

## 2. Image / video generation — licensing risk found

This is the part that matters most for HCSUDA's distribution rules (AGENTS.md §0.1 rule 9 and
§12.3: do not bundle a dependency unless its license and redistribution terms permit it).

| Upstream | License (verified today) | Consequence for HCSUDA |
|---|---|---|
| `ggml-org/llama.cpp` | **MIT** ("Copyright (c) 2023-2026 The ggml authors") | Redistributable with an MIT notice in `THIRD_PARTY_NOTICES.md` |
| `comfyanonymous/ComfyUI` | **GPL-3.0** | A GPL-3.0 work cannot be bundled into HCSUDA's permissive distribution without making the combined work GPL-3.0. **Do not bundle.** At most, document it as a user-installed external tool. |

This is a concrete finding, not a precaution: a naive "we ship ComfyUI for image generation" plan
would force HCSUDA into GPL-3.0 or a license violation.

### 2.1 What that means in practice

* HCSUDA must **not** ship, vendor or link ComfyUI, and must not present it as an integrated feature.
* A user may run ComfyUI separately; HCSUDA may *document* the interop, but the boundary must stay
  process-level and user-initiated (that is also the safer position for the local API rules).
* Any diffusion model executed inside HCSUDA would need its own permissively licensed runtime;
  none is integrated or tested here, so no image/video generation capability is claimed.
* Model weights have their own licenses and must never be bundled (AGENTS.md §8.3).

## 3. VLM (vision-language) — feasible path exists upstream

`docs/multimodal.md` in `llama.cpp` documents `libmtmd`, `--mmproj`, `--no-mmproj-offload`, and lists
vision, audio and mixed models (SmolVLM, Qwen2.5-VL, Gemma 3/4, InternVL, …). A VLM path is
therefore **technically available through the same pinned adapter**, with two extra constraints:

1. `--mmproj` requires a second GGUF file; both files need the same header checks (`GGUF-01/02`).
2. Projector offload is a separate memory consumer and must be accounted for in the same cap.

The adapter design already reserves `mmproj_path` and an `unsupported_reason` for exactly this
(`docs/design/ADAPTER_INTERFACE_PROPOSAL.md`, §3 and §4).

## 4. Research gaps I could not verify here

* No measurement of llama.cpp Vulkan throughput on the Radeon 680M was possible from this
  environment. Any performance statement remains unverified until it is run on the reference
  machine with a recorded methodology.
* The exact memory cost of a given quantisation at a given context length is backend- and
  driver-dependent; it must be measured, not extrapolated.
* ComfyUI's transitive dependency licenses were **not** audited in depth. The GPL-3.0 result alone
  is enough to keep it out of the bundle.

## 5. Recommendations to the owner

1. Keep training/finetune out of all V1 copy. Optionally add the bounded quantisation-plan
   reporting tool later, since it needs no weights.
2. Explicitly list ComfyUI as **not bundleable** in `THIRD_PARTY_NOTICES.md` guidance so no future
   slice re-introduces it by accident.
3. Proceed with the pinned MIT llama.cpp adapter design for text inference first; VLM only after
   the text adapter passes its own conformance gate.
4. Require a real Radeon 680M measurement before any speed claim.

Sources read on 2026-11-29:
`ggml-org/llama.cpp` — `LICENSE`, `include/llama.h`, `ggml/include/ggml-opt.h`, `docs/build.md`,
`docs/multimodal.md`; `comfyanonymous/ComfyUI` — `LICENSE`.
