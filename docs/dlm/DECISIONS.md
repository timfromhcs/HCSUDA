# DLM DECISIONS (ADRs)

## ADR-DLM-000 — Active plan supersession (2026-12-09)
- **Status:** accepted (owner instruction "Liess und baue plan um MODEL_TO_DIFFUSION.md").
- The dedicated DLM addendum `MODEL_TO_DIFFUSION.md` is the authoritative active plan. The broad V24 plan (`docs/v24/AGENTS_V24_ORIGINAL.md`) remains preserved as historical research and its completed baseline work is reused, but its 35B/Model-Factory work queue is not the active queue.
- Work packages are `DLM-000` … `DLM-023` from the addendum, executed one at a time.
- Consequences: the earlier 9B `mradermacher` artifact selection and its partially downloaded `.part` are superseded (see FAILURES B-002). Teacher is now `lukey03/Qwen3.5-9B-abliterated`; student pilot is `Qwen/Qwen3.5-0.8B-Base`.

## ADR-DLM-001 — Frozen teacher, small student
- The 9B abliterated Safetensors checkpoint is an immutable teacher, never a silent training target. GGUF is for local inference only and its quantization is recorded because it changes the target distribution.
- The 0.8B same-family base model is the local architecture/training pilot. A distilled 0.8B student is **not** a parameter-preserving 9B DLM; labels must reflect this (addendum §17).

## ADR-DLM-002 — Hybrid architecture, no mask-toggle conversion
- Qwen3.5 is a 3:1 hybrid of Gated DeltaNet and full Gated Attention layers. `lamm-mit/DiffusionLLM` does not list Qwen3.5 support. A converted initialization is `initialized_untrained` until a real masked-diffusion objective is trained and generation tests pass.
- Design A (hybrid block-diffusion, preserve GDN recurrence, block-causal full attention) is the preferred research candidate. Design B (new bidirectional block-linear operator) and Design C (dense-attention distilled student) remain alternatives; selection requires held-out quality, memory and wall-time evidence, not speed alone. Formal ADR follows DLM-003/007.

## ADR-DLM-003 — Three runtime profiles stay separate
- AR teacher: pinned llama.cpp b13099 CPU/Vulkan. DLM training: PyTorch CPU, LoRA-first, no assumed CUDA/ROCm/PyTorch-Vulkan autograd. DLM inference: correctness-first reference sampler, then native HCSUDA CPU/Vulkan kernels with CPU oracles. No second AR transformer runtime.

## ADR-DLM-004 — Local-only data and compute
- No cloud training, Hub upload, hosted notebooks, remote inference or data upload without explicit scoped owner approval. The DiffusionLLM reference's optional upload features are disabled. Teacher trajectories, student checkpoints and datasets remain on local disks.

## ADR-DLM-005 — Dependency pins
- llama.cpp b13099 @ `6668410446f992b372f645730ba25ec98c2439ea` (MIT); DiffusionLLM @ `f66371d0587f8764d89b34e13ea3536c06388c19` (Apache-2.0); model revisions and LFS digests in `MODEL_CONTRACT.md`. All pins have retrieval dates in `EVIDENCE_INDEX.md`.
