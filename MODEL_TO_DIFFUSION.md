# HCSUDA — Model-to-Diffusion Engineering Plan

> **Document type:** Dedicated implementation addendum to `AGENTS.md` V25  
> **Scope:** Convert a pretrained autoregressive Qwen-family language model into a trained, usable discrete Diffusion Language Model (DLM), distill it, evaluate it, and integrate it into HCSUDA.  
> **Status:** Research-backed execution specification; **not yet executed**.  
> **Research snapshot:** 2026-12-09. Re-check upstream revisions before implementation.  
> **Execution constraint:** Local-only on Windows 11 / Ryzen 7 7735HS / Radeon 680M / Vulkan + CPU. No cloud training, hosted notebooks, remote inference, or uploading model/data artifacts.

---

## 0. Mission and final deliverable

Build a real **discrete masked Diffusion Language Model** from the locally stored Qwen3.5 model family. The final result must be a separately versioned model artifact with a real forward corruption process, a trained denoising objective, iterative denoising sampler, checkpoint/restart support, task evaluation, and a local HCSUDA inference adapter.

The target is not a renamed AR checkpoint and not merely a causal-mask toggle. **Changing the attention mask is initialization only.** A converted model is not a useful DLM until it has been trained with a diffusion objective and passed held-out denoising and generation tests. The `lamm-mit/DiffusionLLM` project states this limitation explicitly and provides a useful implementation reference, but it does not currently list Qwen3.5 among its supported model layouts.

### Deliverables

1. An immutable local source-model record for the Qwen3.5-9B-abliterated teacher.
2. A local architecture-compatible Qwen3.5-0.8B student pilot and an HCSUDA DLM conversion implementation.
3. A trained DLM checkpoint, with reproducible manifest and optimizer/scheduler state.
4. A local teacher→student distillation pipeline using only locally executed models.
5. A tested text-only DLM inference engine and sampler.
6. A second-stage multimodal/vision-conditioned DLM experiment, only after text DLM correctness passes.
7. Optional LoRA/adapter and merge/export paths that never modify the original teacher.
8. CPU-oracle tests, Vulkan-kernel tests where supported, benchmarks, screenshots, and a claims ledger.

### Explicitly not promised

- A 9B full-parameter training run on the reference PC.
- 100 tokens/s. This is a stretch performance target to measure, not a guaranteed outcome.
- Automatic conversion of all Qwen3.5 hybrid layers into a mathematically equivalent bidirectional transformer.
- A production-ready vision-DLM simply because the AR model supports images.
- GGUF inference support before the DLM architecture, metadata, tokenizer, and sampler are actually implemented and tested.

---

## 1. Source model decision and artifact roles

### 1.1 Frozen local teacher

**Primary teacher:** `lukey03/Qwen3.5-9B-abliterated` (Safetensors/BF16 source) or its verified local GGUF derivative for inference.

**Inference-oriented vision artifact:**

- Repository: `lukey03/Qwen3.5-9B-abliterated-GGUF`
- Candidate file: `Qwen3.5-9B-abliterated-vision-Q4_K_M.gguf`
- Model card also lists a text-only Q4_K_M artifact and an F16 text-only GGUF.
- The vision GGUF is described as abliterated text weights merged with the original Qwen3.5 vision path. Verify the actual tensor table, metadata, file length, and SHA-256 from the exact selected revision before download or use.

The 9B source is the **frozen teacher**, not a training target that is silently rewritten. Keep its original bytes, tokenizer, processor, model configuration, license, revision, and checksum in an immutable manifest. A teacher model may be quantized for local inference, but teacher quantization must be recorded because it changes the target distribution.

### 1.2 Preferred local student pilot

**Student initialization:** `Qwen/Qwen3.5-0.8B-Base` (Safetensors/BF16 or FP32 as available).

Why this student:

- It belongs to the same Qwen3.5 family and uses the same general hybrid architecture family.
- The official model card describes it as intended for prototyping and task-specific fine-tuning.
- It uses a Qwen3.5 text vocabulary/architecture family, making tokenizer-aligned teacher/student supervision more practical than pairing unrelated tokenizers.
- Its small scale is the practical place to prove the Qwen3.5-specific attention conversion and local training pipeline.

Do not assume 0.8B means free: the model has a very large token embedding table, hybrid Gated DeltaNet/attention layers, and multimodal components. Measure actual parameter count, trainable parameter count, peak RAM, activation memory, and runtime on the reference machine.

### 1.3 Experimental direct 9B conversion

A separate research branch may attempt a 9B DLM initialization from the abliterated 9B weights. It remains **experimental** until the 0.8B Qwen3.5 pilot has passed all conversion and training gates. The 9B branch must use adapter-only or other explicitly memory-bounded experiments on the local PC; if it cannot complete a safe forward/backward step under the measured memory cap, mark it `LOCAL_HARDWARE_LIMIT`, do not attempt to force allocations, and continue with the 0.8B student.

### 1.4 Source formats

- GGUF Q4_K_M: local inference/teacher path and deployment candidate; not the canonical training source.
- Safetensors BF16/FP32: canonical training/weight-edit source.
- LoRA: isolated trainable delta; never overwrite source weights.
- Merged Safetensors: optional evaluation artifact produced from a clean copy of the exact base.
- DLM GGUF: only after a documented HCSUDA/llama.cpp DLM metadata and runtime contract exists. Otherwise retain Safetensors for the experimental DLM engine.

Never train directly on a partially downloaded file or an unverified `.gguf` / `.safetensors` artifact.

---

## 2. Critical architecture compatibility gate: Qwen3.5 is hybrid

The Qwen3.5-9B model card describes a 32-layer text backbone with a repeated layout of three Gated DeltaNet (linear-attention) blocks followed by one full Gated Attention block. The family uses a three-component multimodal RoPE and Qwen3-VL-derived vision tower. This matters because many AR→DLM recipes assume a decoder-only transformer whose causal self-attention can be replaced with bidirectional or block-bidirectional attention.

The current `lamm-mit/DiffusionLLM` reference explicitly lists Qwen2, Qwen2.5, Qwen3, and Llama layouts; it does **not** list Qwen3.5. It is not a drop-in converter for Qwen3.5.

### 2.1 Architecture inventory must run before any edit

Read and preserve:

- `config.json`, text config, vision config, `layer_types`, RoPE settings, normalization, embedding tying, vocabulary size, special tokens, MTP metadata, and processor config.
- Every Safetensors shard index and tensor name/shape/dtype.
- GGUF tensor names, types, offsets, metadata, vision tensor presence, and MTP tensor presence.
- The exact transformer-library model class and source revision used to load the model.

Generate `architecture_report.json` with one record per layer and one record per tensor family. The report must prove which layers are Gated DeltaNet and which are full attention; do not infer from a model name.

### 2.2 Three conversion designs to compare

**Design A — Qwen3.5 hybrid block-diffusion (preferred research candidate):**

- Preserve pretrained Gated DeltaNet modules and their recurrent/causal semantics.
- Convert full-attention layers to block-causal attention: blocks remain causally ordered, while tokens inside the active block may attend bidirectionally according to the chosen block mask.
- Evaluate whether the existing Gated DeltaNet path can compute its causal recurrence/prefix-state scan efficiently for every position in a denoising block. This is still causal at those layers; the full-attention layers provide intra-block bidirectional context.
- Use blockwise masked denoising rather than claiming fully bidirectional all-layer attention.
- Compare multiple block sizes and attention-mask variants against the original AR teacher.

This design is the most conservative path because it avoids pretending a recurrent linear-attention layer is a standard full-attention layer. It is a **hybrid block-diffusion model**, not automatically equivalent to a conventional fully bidirectional DLM.

**Design B — replace Gated DeltaNet with a new bidirectional block-linear operator:**

- Specify an operator that has a mathematically clear bidirectional/block-conditioned state update.
- Implement the CPU reference first and prove shape, precision, masking, padding, and permutation invariants.
- Initialize any compatible projections only where tensor semantics and shapes are genuinely equivalent. Do not copy weights into unrelated projections by name alone.
- Distill from the frozen AR teacher and compare quality/latency against Design A.
- This is a substantial new architecture and must have its own ADR, tests, and model identity.

**Design C — dense-attention student distilled from the hybrid Qwen teacher:**

- Use a supported standard transformer DLM student, for example a small Qwen3-family model with matching tokenizer only if token IDs and special-token behavior are verified.
- Keep Qwen3.5-9B as teacher. Transfer behavior by local response/logit distillation rather than claiming parameter conversion.
- Use this design as the algorithm reference if Design A cannot produce a stable block-diffusion student.

Do not select a design based on speed alone. Selection requires held-out task quality, denoising accuracy, inference wall time, memory, and reproducibility.

### 2.3 No silent “convert by mask removal”

An attention-mask change does not convert an AR model into a trained DLM. Every converted initialization must be marked `initialized_untrained`; it may not be placed in the default model catalog as a runnable/promoted DLM until objective training and generation tests pass.

---

## 3. Research basis and implementation references

### 3.1 Efficient-DLM

The ICML 2026 / PMLR 306 paper studies AR-to-DLM conversion. Its core findings relevant to HCSUDA are:

- preserving pretrained AR weight distributions is important;
- continuous pretraining with block-wise attention can preserve those distributions better than simply switching to fully bidirectional attention;
- block-wise causality supports KV-cache-oriented efficiency;
- position-dependent masking, with higher masking probability for later positions, can reduce the difference between training masks and left-to-right-like test trajectories.

HCSUDA must reproduce the relevant ablations instead of assuming reported speed/accuracy numbers transfer to Qwen3.5, Windows, CPU, Vulkan, or the Radeon 680M.

### 3.2 OPDLM and JustOPD

OPDLM frames AR→DLM conversion as post-training: the student generates its own denoising trajectories, while a frozen AR teacher supplies supervision on those student-generated states. It targets the mismatch between random training masks and inference-time denoising trajectories.

JustOPD explores aligning AR teacher supervision with autoregressive rollouts while retaining flexible diffusion generation at inference time. These are research methods, not a guarantee of an efficient CPU-only implementation. Their published code/runtime dependencies must be inspected; CUDA/FlashAttention-specific commands are not valid assumptions for the HCSUDA reference PC.

### 3.3 DiffusionLLM reference implementation

`lamm-mit/DiffusionLLM` is an Apache-2.0 reference codebase for small AR-to-masked-DLM conversion. It documents:

- conversion of supported AR checkpoints by adding a mask token and adapting attention;
- multiple masked-diffusion objectives, including block/hybrid variants;
- LoRA and full-parameter training modes;
- iterative parallel or blockwise denoising;
- chat-template-aware inference;
- held-out generation evaluation and fixed-corruption NLL/accuracy/confidence/calibration metrics.

Its own limitations state that supported architectures are Qwen2/Qwen2.5, Qwen3, and Llama; short runs do not reproduce published quality; reference inference repeats full-sequence passes; and some distributed checkpoint/restart paths remain unvalidated. Therefore:

1. Pin a commit and license.
2. Run its tiny CPU test suite as a baseline/reference.
3. Use it as a tested algorithm reference for supported architectures.
4. Do not copy an unmodified converter onto Qwen3.5.
5. Port only after the Qwen3.5 architecture inventory and design ADR exist.

---

## 4. Model conversion specification

### 4.1 Immutable source snapshot

Create a manifest before conversion:

```json
{
  "artifact_type": "ar_teacher",
  "model_id": "lukey03/Qwen3.5-9B-abliterated",
  "source_revision": "PINNED_COMMIT_REQUIRED",
  "format": "safetensors_or_gguf",
  "source_sha256": "REQUIRED",
  "tokenizer_sha256": "REQUIRED",
  "config_sha256": "REQUIRED",
  "architecture": "qwen3_5_hybrid",
  "license": "Apache-2.0",
  "status": "verified_source_pending_local_download"
}
```

The example is a schema sketch. The final manifest must contain real retrieved values; never keep placeholder hashes in a promoted artifact.

### 4.2 Build a baseline AR evaluation first

Before conversion, record an immutable evaluation baseline on the local machine:

- exact prompt and completion bytes;
- tokenizer and chat-template revision;
- deterministic decoding settings and random seed;
- code-generation fixtures with local test oracles;
- structured JSON/tool-call fixtures;
- instruction-following and multi-turn fixtures;
- text-only and, separately, image-conditioned prompts if the vision artifact is used;
- latency, peak resident memory, CPU utilization, Vulkan device/layers, context, KV/cache configuration.

The AR baseline is used for teacher-quality comparisons and must not be overwritten by DLM results.

### 4.3 DLM model wrapper

Implement a dedicated model class and config, not an ambiguous `is_diffusion=true` toggle on the AR class.

Minimum model metadata:

- `model_type`: `hcs_qwen35_block_dlm` (internal experimental identity until interoperable format support exists);
- `base_model_id`, source revision, source hashes and conversion commit;
- `tokenizer_id`, tokenizer hash and chat-template hash;
- `mask_token_id` and whether embeddings were resized;
- attention design (`hybrid_block_causal`, `bidirectional_block`, or named alternative);
- block sizes and mask schedule;
- diffusion objective and prediction parameterization;
- time/noise conditioning configuration;
- Gated DeltaNet handling/version;
- MTP handling (kept teacher-only, auxiliary loss, or explicitly disabled);
- vision conditioning state (`text_only`, `frozen_encoder`, or `jointly_trained`);
- sampler type and default denoising steps;
- training-data fingerprints and checkpoint provenance.

The loader must reject missing or contradictory metadata instead of guessing.

### 4.4 Vocabulary and mask token

- Verify whether an unused/reserved token ID exists before resizing the vocabulary.
- If a new mask token is added, resize embeddings and output projection consistently; record initialization method and changed tensor hashes.
- Do not use a normal text token as a mask token without a tested tokenizer contract.
- Preserve all Qwen chat/control tokens and multimodal tokens exactly.
- Unit-test pad, EOS, BOS, image/video placeholders, tool-call delimiters, and mask token behavior.

### 4.5 Attention conversion

For each candidate design:

- construct an explicit attention matrix fixture for small sequences;
- compare mask matrices with a hand-written oracle;
- test causal block ordering, within-block visibility, padding, variable sequence length and partial final blocks;
- test no information leakage from future blocks;
- test repeatability and gradients;
- compare AR logits before and after the conversion at positions where the semantics should remain equivalent;
- log per-layer output drift and weight-distribution drift.

All unsupported layer types must fail closed.

---

## 5. Diffusion objective and training pipeline

### 5.1 Forward corruption process

Use a discrete absorbing-mask process as the first target:

1. Sample a clean token sequence `x0` from the local training dataset.
2. Sample a diffusion time/noise level `t` from the declared schedule.
3. Sample a set of positions to corrupt according to the mask schedule.
4. Replace selected target tokens with the dedicated `[MASK]` token to obtain `xt`.
5. Keep system/prompt regions, protected chat markers, fixed code context, and non-target vision tokens uncorrupted according to the declared task mask.
6. Train the model to predict the original token IDs at corrupted positions.

The loss must be mathematically specified, normalized over valid masked positions, and tested against a tiny hand-computed example. Do not use ordinary next-token cross entropy and label it a diffusion objective.

### 5.2 Objective ablation matrix

Implement sequentially, not all at once:

- baseline masked diffusion objective;
- time-stratified sampling;
- position-dependent masking inspired by Efficient-DLM;
- block-causal / block-shift objective;
- progressive mask schedule that resembles actual inference trajectories;
- optional self-conditioning;
- optional classifier-free guidance (disabled by default until it helps);
- optional hybrid AR auxiliary next-token loss;
- optional masked-tail / code-infill consistency objective.

Each objective receives an immutable config, separate checkpoint identity, and held-out metric record. Keep the simplest baseline as a control.

### 5.3 LoRA-first training

The first training pass on the reference machine must be adapter-only:

- initialize from the Qwen3.5-0.8B-Base local Safetensors checkpoint;
- freeze the base weights;
- train a small LoRA adapter on selected attention/FFN/GDN projections plus any required diffusion-time-conditioning modules;
- use gradient checkpointing and micro-batch 1;
- use short context first (128 or 256 tokens), then increase only after memory measurements;
- use low rank initially (for example rank 4 or 8), and change one variable at a time;
- prefer FP32 CPU correctness first; use BF16 only after the CPU kernels and numerical behavior are validated;
- checkpoint adapter, optimizer, scheduler, sampler RNG, global step and data cursor atomically.

Do not assume bitsandbytes/QLoRA or CUDA-oriented kernels work on Windows/Radeon. Use a CPU-supported training path unless a real local Vulkan-autograd implementation has been built and verified.

### 5.4 Training stages

**Stage D0 — executable baseline:**
- run `lamm-mit/DiffusionLLM` CPU tests using a tiny supported model;
- prove local environment and data pipeline;
- record that this is a reference test, not a Qwen3.5 conversion.

**Stage D1 — Qwen3.5-0.8B architecture pilot:**
- load the official local `Qwen3.5-0.8B-Base` source;
- run architecture inventory and AR baseline;
- implement chosen hybrid block-diffusion wrapper;
- compare model output and gradient behavior on tiny hand-checkable inputs;
- do a one-step CPU forward/backward/update smoke test;
- restart from checkpoint and prove identical next-step result under deterministic conditions.

**Stage D2 — short continuous diffusion post-training:**
- use a local, license-tracked training corpus;
- train LoRA adapter with 128/256-token context, batch 1, gradient accumulation and bounded steps;
- monitor train and validation loss separately;
- compare base initialization, post-training checkpoint and AR control;
- do not increase run length until loss and generation improve on held-out examples.

**Stage D3 — teacher distillation from Qwen3.5-9B-Abliterated:**
- run the teacher locally via the pinned Qwen3.5-compatible runtime;
- generate student-policy trajectories and teacher targets into a local cache;
- if reliable local teacher logits/top-k log-probabilities are accessible, store only the required bounded distribution targets; otherwise use sequence-level/self-generated response distillation and label it accurately, not full OPDLM;
- align token IDs and chat templates exactly; reject tokenizer mismatch;
- apply KL / cross-entropy / selected divergence only where the actual target distribution is available;
- retain teacher version, quantization, prompt, student trajectory, target source and generation parameters.

**Stage D4 — task specialization:**
- agentic coding SFT on repository issues and verified patches;
- tool-call formatting and tool selection;
- code fill-in-the-middle and corrupted-file restoration;
- structured JSON and schema-constrained response denoising;
- multimodal question answering only after image conditioning is implemented separately.

**Stage D5 — optional direct 9B conversion:**
- attempt only after the 0.8B hybrid architecture passes;
- start with dry-run memory estimates and one-layer/one-block backward probes;
- use LoRA/adapter-only gradients; do not full-finetune 9B on this PC;
- keep CPU offload and mapped storage bounded;
- stop when the measured safe memory/latency envelope is exceeded;
- mark as `local_hardware_blocked` rather than degrading system responsiveness or risking OS out-of-memory.

---

## 6. Local dataset engineering

All dataset processing remains on local disks. Internet access is permitted only for an explicitly initiated source download; training, teacher inference, cache creation, evaluation, and artifact publication remain local.

### 6.1 Dataset sources

Use in this order:

1. synthetic, deterministic HCSUDA fixtures authored for code editing, test writing, tool use, and documentation;
2. owner-approved local repository histories and bug-fix examples after secret/PII scanning;
3. explicitly downloaded permissively licensed instruction/code/chat corpora with recorded license and source URL;
4. teacher-generated examples from the local Qwen3.5-9B teacher, clearly labelled synthetic/teacher-generated.

Do not include personal chats, raw logs, secrets, access tokens, private source files, or model prompts from unrelated directories without explicit opt-in and redaction.

### 6.2 Split integrity

- Deduplicate by normalized content hash and conversation/session identity.
- Split by task family, source repository, issue, or session—not random rows alone.
- Keep train/validation/test disjoint and fingerprint each split.
- Include held-out HCSUDA tasks not used for training.
- Detect near duplicates and teacher leakage.
- Record dataset licenses and attribution; no dataset is assumed Apache/MIT just because it is public.

### 6.3 Training sample schema

Every record has stable ID, provenance, source/license, split, conversation/task structure, prompt region, target region, protected tokens, corruption policy, and optional oracle command. For coding examples, store original file, corrupted context, expected patch/output, and deterministic test command separately.

---

## 7. Inference and denoising sampler

### 7.1 Required sampler

Implement a deterministic first sampler:

1. Prepare prompt and fixed/preserved token regions.
2. Initialize the generation region as `[MASK]` tokens or an explicitly configured partial-noise state.
3. Divide generation into causal blocks where using block diffusion.
4. At each denoising step, run the model on the current noisy sequence.
5. Select which masked positions to commit using a documented confidence/remasking policy.
6. Re-mask low-confidence positions only when the chosen objective/sampler explicitly supports it.
7. Stop at the declared noise schedule or stop condition.
8. Decode with exact tokenizer and chat template.

The first implementation should favor correctness over speed. The optimized sampler must produce the same semantics as the reference sampler under controlled settings.

### 7.2 Generation modes

- `parallel`: all eligible positions in the active block are predicted in a denoising step.
- `blockwise`: blocks are generated in order; tokens inside a block use the configured block-diffusion policy.
- `infill`: immutable left/right context with a masked middle span.
- `json/tool`: fixed schema markers and strict post-generation parser; invalid tool arguments are rejected.

No unsupported “unbounded variable-length” claim. Begin with fixed-length or bounded-length generation plus EOS-aware trimming; implement length prediction as a separate task.

### 7.3 Agent integration

The DLM may become an HCSUDA coding sub-agent, but it must not directly execute unrestricted shell commands. Tool actions go through HCSUDA’s existing bounded local tool runner, explicit allowlists, path containment, approval boundaries, and tests. A DLM output is untrusted until parsed and validated.

---

## 8. Vision: separate second milestone

Qwen3.5 is natively multimodal, but **a text DLM conversion does not automatically make a vision-conditioned DLM**.

### V1 — text-only DLM

- Convert/train text tokens first.
- Preserve source image/vision components in the immutable source model but do not claim they are supported by the DLM runtime.
- Keep the AR teacher available for vision requests until the DLM vision path is proven.

### V2 — frozen vision encoder conditioning

- Load the matching Qwen3.5 vision tower and processor locally.
- Keep the vision encoder frozen initially.
- Treat vision embeddings as conditioning/context tokens and never apply the text `[MASK]` corruption to image patches or protected multimodal sentinels.
- Preserve multimodal RoPE positions and image grid metadata.
- Train only the DLM text-side adapter and minimal alignment components.
- Evaluate image-conditioned text generation against the original AR teacher and hand-labelled fixtures.

### V3 — joint vision/text diffusion (research only)

- Introduce image-token diffusion only if the output modality is explicitly represented and a suitable discrete/continuous image latent process is selected.
- Do not mix text-mask diffusion with pixel-space image diffusion without a defined joint objective.
- Compare against a separately run image-diffusion model; do not call the language DLM an image generator.

Vision DLM promotion requires a separate dataset license report, processor contract, multimodal positional tests, image-conditioned evaluation, and sampler validation.

---

## 9. HCSUDA integration architecture

### 9.1 Components

- `hcs-dlm-convert`: architecture inspection and conversion initialization.
- `hcs-dlm-train`: local training launcher and checkpoint manager.
- `hcs-dlm-distill`: teacher/student trajectory collector and distillation trainer.
- `hcs-dlm-eval`: fixed-corruption NLL, token accuracy, calibration, generation and task-oracle evaluation.
- `hcs-dlm-run`: local DLM sampler/inference CLI.
- `hcsinfer`: existing model catalog and agent-facing integration; do not duplicate unrelated model registry logic.
- REST/MCP/Studio: expose safe local job status, model metadata, cancellation, logs, metrics and artifact paths. No arbitrary shell tool.

### 9.2 Runtime separation

Keep three explicit runtime profiles:

1. **AR Teacher Runtime:** llama.cpp Vulkan/CPU for the original Qwen3.5 teacher.
2. **DLM Training Runtime:** PyTorch CPU first, LoRA-only; experimental HCSUDA/CubeCL/Burn acceleration only after verified operator/autograd support.
3. **DLM Inference Runtime:** a correctness-first reference implementation, then a native C++/Rust runtime using HCSUDA CPU/Vulkan kernels.

PyTorch's general CPU path is the training baseline. Do not claim that PyTorch Vulkan is a general autograd backend. HCSUDA's current Vulkan compute API and shader kernels are not automatically a complete transformer autograd stack.

### 9.3 HCSUDA kernels to prioritize

Build each from a deterministic CPU oracle, then Vulkan implementation, then benchmark:

- mask/corruption generation and position schedule;
- block attention mask creation and block-wise attention where supported;
- Gated DeltaNet causal/prefix scan only after exact reference semantics are specified;
- Q/K/V and projection matmuls/GEMV for supported GGUF/Safetensors tensor types;
- RMSNorm and activation kernels;
- logits sampling/top-k/temperature;
- confidence scoring, mask selection, remasking and token scatter;
- quantized weight dequant/GEMV kernels, using the existing Q4_0/Q8_0/Q6_K infrastructure only where layouts match exactly.

Do not write a speculative “one shader per model” compiler. Lower a verified graph/operator IR to a small set of fused compute kernels. Runtime specialization must be explicit, bounded, and capability-gated.

### 9.4 Rust port

- Keep model semantics in an implementation-neutral spec.
- Implement safe Rust wrappers for dataset manifests, checkpoint IO, run manifests, sampler scheduling, tokenizer boundary checks, process control, and metrics.
- Use the existing HCSUDA stable C ABI for Vulkan dispatch; do not reimplement the Vulkan runtime in Rust.
- CubeCL/Burn is a research candidate for cross-backend kernels/training operators, not a dependency assumed to work on the Radeon 680M until a Windows/Vulkan/CPU build is proven.
- No CUDA requirement and no CUDA binary execution claim. A CUDA translation lane may remain source-to-source and experimental as in the main HCSUDA contract.

---

## 10. Memory and performance plan for the reference PC

### 10.1 Safe operating limits

- Query available physical RAM and current Vulkan heap/budget before every run.
- Respect the existing HCSUDA model-fit planning and UMA safety reserve.
- Do not equate HDD capacity with RAM or VRAM.
- Keep model source, checkpoints and datasets on HDD if desired, but use bounded prefetch and OS page cache; random HDD seeks can dominate latency.
- Use a small RAM cache for hot model pages and a bounded chunk/ring buffer for streaming datasets/checkpoints.
- Never force `mlock`/page-lock of the entire model; do not disable pagefile or alter BIOS/driver settings.
- Reserve enough RAM for Windows, browser, Vulkan driver, and HCSUDA processes.

### 10.2 Initial training profile

Starting profile (subject to measured memory tests):

- student: Qwen3.5-0.8B-Base;
- base weights frozen;
- LoRA rank 4 or 8;
- micro-batch 1;
- sequence length 128, then 256;
- gradient accumulation 4–16;
- CPU FP32 baseline;
- gradient checkpointing when supported;
- one active training job;
- periodic atomic adapter/checkpoint saves;
- early stop on held-out regression or memory cap.

Do not set a fixed high thread count without benchmark. Test a small sweep of 4/8/12/16 threads and account for Windows responsiveness.

### 10.3 Decode throughput

Measure separately:

- AR prefill tokens/s;
- AR decode tokens/s;
- DLM full denoising latency;
- DLM generated tokens/s = output token count divided by end-to-end wall time;
- tokens committed per denoising step;
- denoising steps per output;
- time in model forward, sampler, HDD page faults, and Vulkan submit/wait;
- peak RAM, UMA budget, working set and HDD bytes read.

Do not compare DLM output tok/s with AR decode tok/s unless prompt length, output length, quality, stopping, and timing boundaries are equivalent. 100 tok/s is only accepted if independently reproduced with quality gates still passing.

---

## 11. Evaluation and hard promotion gates

### 11.1 Numerical gates

- mask schedule hand-calculation fixtures;
- mask/unmask inverse and position preservation tests;
- attention visibility matrix tests;
- deterministic seeded training micro-step;
- finite loss and gradients;
- CPU reference vs optimized kernel error bounds;
- checkpoint save/reload produces identical outputs in deterministic mode;
- tokenizer/chat-template round-trip with all special tokens;
- no future-block leakage;
- no protected prompt/context corruption.

### 11.2 Quality gates

Compare AR teacher, untrained converted initialization, trained DLM, and distilled DLM:

- fixed-corruption NLL;
- masked-token accuracy by noise level and position;
- confidence calibration / ECE;
- held-out text generation quality;
- reasoning/math subset (not as a single quality score);
- coding patch acceptance with deterministic test commands;
- tool-call JSON schema validity and correct arguments;
- context retention and multi-turn tests;
- refusal/safety-behavior drift documented independently of task usefulness.

A DLM may only become the default agent if its coding/tool-use task results are competitive with the smaller local AR baseline and it does not regress reliability beyond the owner-approved threshold.

### 11.3 Suggested first promotion thresholds

These are engineering gates, not published SOTA claims; calibrate them after baseline runs:

- zero NaN/Inf losses in the complete pilot run;
- 100% deterministic checkpoint/restart tests;
- zero attention leakage and tokenizer corruption tests;
- trained DLM must materially improve fixed-corruption NLL and masked-token accuracy over the untrained converted initialization;
- held-out generation must be non-degenerate and pass all structured-output parser tests;
- coding DLM must pass a minimum local fixture set without reducing pass rate relative to the small AR student;
- no memory cap breach or unbounded process/cache growth;
- output speed reported with raw samples, not used as a promotion reason by itself.

---

## 12. Checkpoint, resume and provenance contract

Each training run writes to a new run directory. Never overwrite `best`, `latest`, or source model files in place.

Required files:

- `run_manifest.json`;
- `model_config.json` and source architecture report;
- `tokenizer/` or verified tokenizer reference;
- `adapter_model.safetensors` or full state only when explicitly selected;
- optimizer/scheduler state;
- RNG state for Python, NumPy, CPU PyTorch and any backend;
- training/validation metric JSONL;
- dataset/split hashes;
- exact command/config and software versions;
- peak memory/time report;
- evaluation summary and raw per-task results;
- `SHA256SUMS` for every promoted artifact.

Write checkpoint to a temporary directory, fsync where available, verify files and manifest, then atomically rename. Corrupt/incomplete checkpoints must fail closed. Resume requires exact model/tokenizer/config compatibility.

---

## 13. Failure taxonomy and recovery

Use stable IDs and write every failure to `docs/dlm/FAILURES.md`:

- `ARCH_UNSUPPORTED`: architecture/layout/operator unsupported.
- `MASK_LEAK`: future token/block leakage.
- `TOKENIZER_MISMATCH`: tokenizer or special-token IDs diverge.
- `OBJECTIVE_INVALID`: loss/mask schedule mathematically or numerically wrong.
- `TRAINING_DIVERGED`: non-finite loss/gradient or loss explosion.
- `CHECKPOINT_CORRUPT`: save/resume/hash mismatch.
- `TEACHER_LOGITS_UNAVAILABLE`: local backend cannot provide required teacher distribution; downgrade to clearly labelled sequence-level distillation.
- `RAM_BUDGET`: safe memory plan cannot fit.
- `HDD_IO_BOUND`: model/data page faults or disk seeks dominate.
- `VULKAN_KERNEL_MISMATCH`: CPU oracle and Vulkan output differ.
- `QUALITY_REGRESSION`: trained DLM underperforms the promotion control.
- `VISION_UNSUPPORTED`: vision processor/tensor/position contract not satisfied.

After three materially different evidence-backed remedies, classify genuinely unavailable hardware/upstream support as blocked and continue with the fallback design. Never bypass a gate to get a green status.

---

## 14. Execution work packages

One package active at a time. Every package ends with build/test evidence, checkpoint and status update.

| ID | Package | Acceptance |
|---|---|---|
| DLM-000 | Freeze source/teacher manifests and license records | exact source revisions, hashes, tokenizer, configs and model provenance recorded |
| DLM-001 | Local hardware and runtime capability probe | RAM/UMA/HDD/Vulkan/CPU measurements; no unsafe allocation |
| DLM-002 | Pin DiffusionLLM reference and license | offline CPU tests green; limitations recorded; no Qwen3.5 claim |
| DLM-003 | Qwen3.5 architecture/tensor inventory | complete layer map, GDN/full attention, MTP/vision/tokenizer report |
| DLM-004 | Baseline AR teacher evaluation | local reproducible baseline and raw task outputs |
| DLM-005 | Qwen3.5-0.8B student CPU load/forward | CPU output matches library reference; memory measured |
| DLM-006 | Tiny DLM mathematical reference | hand-checked mask/noise/loss fixtures and deterministic sampler |
| DLM-007 | Design A/B/C comparison and ADR | chosen architecture has rationale, risks, explicit fallback |
| DLM-008 | Conversion wrapper and metadata | converted initialization loads; marked untrained; source remains untouched |
| DLM-009 | Attention/masking correctness | no future leakage; GDN semantics documented; gradient checks pass |
| DLM-010 | CPU LoRA training micro-step | finite loss/gradients; adapter-only; atomic save/reload |
| DLM-011 | Short continuous diffusion post-training | held-out corruption and generation improve vs untrained initialization |
| DLM-012 | Local 9B teacher data/trajectory cache | local-only samples; exact tokenizer; PII/license checks; resumable cache |
| DLM-013 | Distillation baseline | correct labels for logits vs sequence-only; reproducible teacher/student comparison |
| DLM-014 | Coding/tool-use specialization | held-out repository fixtures; schema gates; no tool execution bypass |
| DLM-015 | DLM sampler optimization | blockwise/parallel modes correct; latency profiled; no quality regression |
| DLM-016 | HCSUDA CPU runtime adapter | local CLI/REST path, cancellation, memory budget and error reporting |
| DLM-017 | Vulkan operator acceleration | CPU oracle parity and Vulkan validation for each operator |
| DLM-018 | Optional Rust sampler/runtime port | Rust/C++ parity, `clippy -D warnings`, ownership and FFI safety |
| DLM-019 | Vision-conditioned text DLM | frozen vision encoder, protected image tokens, multimodal tests pass |
| DLM-020 | Optional direct 9B conversion research | memory-safe adapter-only experiment or explicit `LOCAL_HARDWARE_LIMIT` |
| DLM-021 | Final evaluation and model card | full metrics, failure cases, license/provenance, limitations |
| DLM-022 | Local packaging and Studio integration | usable local workflow with screenshots, API/E2E evidence |
| DLM-023 | Release candidate | all local gates green; hashes/SBOM/notices; no unverified stable claim |

---

## 15. Commands and environment policy

Do not copy arbitrary current upstream shell commands without adapting them to Windows PowerShell, local paths, and the installed CPU/Vulkan stack. First create a dedicated environment (for example `.venv-dlm`) under a configured development path and pin Python, PyTorch CPU, Transformers, Safetensors, Accelerate, PEFT, datasets, and the DLM code revision. Keep a lockfile.

- Use PyTorch CPU for the first differentiable reference and LoRA training.
- Use llama.cpp Vulkan/CPU for local Qwen3.5 teacher inference only after the pinned build supports the exact architecture and multimodal input.
- Do not install CUDA, CUDA Toolkit, cuDNN or FlashAttention as hidden prerequisites.
- Do not assume ROCm works on Radeon 680M / Windows.
- Do not assume a PyTorch Vulkan backend supports full model autograd.
- Any later CubeCL/Burn integration is optional and requires a separate capability/compatibility matrix.
- All downloads require explicit owner action, source URL, exact file, size, license, revision and hash.

---

## 16. Local-only privacy, security and safety

- The teacher, student, training data, intermediate logits, checkpoints and evaluations remain on local disks.
- No Hub upload, HF Job, Slurm, cloud GPU, external inference service or telemetry.
- The downloader can fetch model/data files only after explicit user confirmation; run-time DLM code does not perform hidden network calls.
- Agent-generated patches and tool calls remain behind HCSUDA's allowlisted tool runner, file path containment, approval gates, and sandbox tests.
- Model outputs are untrusted; parse JSON, validate arguments and reject unknown tools/paths.
- Do not automatically execute generated PowerShell, CMake, Rust, Python or shader code outside the existing controlled test harness.

---

## 17. Completion definition

The project may call the result a **Qwen3.5-family-derived Diffusion Language Model** only when:

1. the source/student relationship is accurately described;
2. conversion is architecture-aware and not merely a mask toggle;
3. a real masked-diffusion objective was trained;
4. sampler and checkpoint/restart are reproducible;
5. held-out denoising and task metrics improve over the untrained conversion;
6. local inference works without network access;
7. model card documents the teacher/student path, architecture decisions, quantization, training data, license and limitations.

Use the narrower label **hybrid block-diffusion student distilled from Qwen3.5-9B-Abliterated** when the student uses Qwen3.5-0.8B-Base and learns from the 9B teacher. Do not claim the 9B model's parameters were directly converted if the actual artifact is a smaller distilled student.

No “SOTA”, “production-ready”, “100 tok/s”, “vision-diffusion”, or “Qwen3.5-9B DLM” claim without direct artifact-backed evidence for that exact claim.

---

## 18. Research references (checked 2026-12-09)

1. **Efficient-DLM: From Autoregressive to Diffusion Language Models, and Beyond in Speed**, ICML 2026 / PMLR 306. Block-wise attention, preservation of pretrained AR weight distributions, and position-dependent masking.  
   https://proceedings.mlr.press/v306/fu26q.html
2. **Data-Efficient Autoregressive-to-Diffusion Language Models via On-Policy Distillation (OPDLM)**, arXiv:2606.06712. Student-generated denoising trajectories supervised by frozen AR teacher; addresses training/inference distribution shift.  
   https://arxiv.org/abs/2606.06712
3. **JustOPD: On-Policy Distillation from Autoregressive to Diffusion Language Models**, arXiv:2610.17397. AR rollouts for teacher/student alignment while preserving DLM inference ordering.  
   https://arxiv.org/abs/2610.17397
4. **lamm-mit/DiffusionLLM**, Apache-2.0 reference implementation. Supports Qwen2/Qwen2.5/Qwen3/Llama; current README does not claim Qwen3.5 support. Includes LoRA, objectives, sampler and evaluation references.  
   https://github.com/lamm-mit/DiffusionLLM
5. **Qwen3.5 model documentation**, Hugging Face Transformers. Describes 3:1 Gated DeltaNet/full-attention hybrid architecture, multimodal RoPE and vision tower.  
   https://huggingface.co/docs/transformers/model_doc/qwen3_5
6. **Qwen3.5-9B model card**, official Qwen. Architecture/parameter details and training-stage description.  
   https://huggingface.co/Qwen/Qwen3.5-9B
7. **Qwen3.5-0.8B-Base model card**, official Qwen. Small same-family student/base candidate for fine-tuning and research.  
   https://huggingface.co/Qwen/Qwen3.5-0.8B-Base
8. **Qwen3.5-9B-Abliterated**, Safetensors source/model card.  
   https://huggingface.co/lukey03/Qwen3.5-9B-abliterated
9. **Qwen3.5-9B-Abliterated-GGUF**, model card with text-only and vision GGUF artifacts.  
   https://huggingface.co/lukey03/Qwen3.5-9B-abliterated-GGUF

### Research interpretation rules

- Published benchmark speedups are not HCSUDA benchmark results.
- A code repository being public does not mean every feature is supported on Windows/AMD/Vulkan.
- A reference converter supporting Qwen3 does not prove it supports Qwen3.5 hybrid layers.
- OPDLM/JustOPD CUDA-oriented reference environments must not be represented as local Radeon support.
- Qwen3.5-0.8B is the local architecture pilot; Qwen3.5-9B is the local frozen teacher; a distilled student is not a 9B parameter-preserving conversion.

*Made with love by HCSMedia & timfromhcs.*
