# HCSUDA — V25 Operating Contract (Qwen3.5 Model-to-Diffusion / DLM)

> **Owner / attribution:** HCSMedia & `timfromhcs`.
> **Active branch:** `build/mingw-portability`, currently equal to `origin/main`. Published release commit `73774cb` (tag `v16.0.2`); the later docs-only commit `08fe43d` is on `main`. Historical branches: `feat/v24-model-factory-dlm-diffusion`, `feat/v25-cuda-self-healing-loop`, and the stale local `main` ref at clone time are not diff targets — always use `origin/main`.
> **Operating mode:** one engineering controller, one active work item, sequential execution, bounded iterations, durable checkpoints.
> **Authoritative active plan:** `AGENTS_HCSUDA_V28.md` (V28.1 research-backed amendment, Part B §17–25). DLM addendum `MODEL_TO_DIFFUSION.md` stays authoritative for model work; historical plans are not re-activated. Published release truth: `docs/STATUS_CURRENT.md`; current ledger: `docs/v29/*`.
> **Historical plans:** V24 `docs/v24/AGENTS_V24_ORIGINAL.md`, V23 `docs/historical/AGENTS_V23.md`, V9 `docs/historical/AGENTS_V9.md`.
> **Current state / next action:** `docs/STATUS_CURRENT.md` (published v16.0.2) and `docs/v29/STATUS.md` (final gate ledger). Never rely on chat history.
> **Owner scope extension (2026-12-09T17:14Z):** `docs/MASTERPLAN_SELF_HEALING_LOOP.md` adds CPU-first diffusion/inference, Studio + SHWTY Mobile GUI upgrades (install button, keyless HF downloader with optional local token) and CLI quality work to the active DLM queue, executed one bounded package at a time with the same gates and halts.
> **Status:** research-backed execution specification; no DLM conversion, training run or promotion is claimed.
> **Owner extension (2026-12-09):** build Vulkan DLM inference and Vulkan DLM training lanes in addition to the CPU reference (ADR-DLM-006). Every Vulkan operator requires CPU-oracle differential parity; PyTorch CPU stays the numerical reference and PyTorch Vulkan is not claimed as a general autograd backend.
> **Active halt (2026-12-09T15:59Z, B-007):** a Vulkan 9B teacher run with full offload crashed the PC via OOM protection. No Vulkan run that loads the 5.63 GB teacher or a full model may be started on this PC without a bounded memory plan and explicit owner approval. Tiny bounded kernel tests (hcsdlm) remain allowed.

## 0. Non-negotiable rules (inherited; never waive)

1. Inspect first — git state, branch, SHA, presets, tests, local diffs, docs.
2. Preserve user work — no reset/clean/force-push/overwrite/delete of uncommitted work or local models. The pre-existing modification to `tests/unit/test_ir_vulkan.cpp` is owner work and out of scope.
3. Branch only; reviewable PR; no force push to `main`.
4. One active work item; independent read-only probes only when safe.
5. Evidence before claims — no invented counts, hashes, speed, training success or CI status.
6. Fail closed — unsupported architecture, tokenizer mismatch, mask leakage, malformed checkpoint, memory budget exceeded → structured error.
7. No machine-risking experiments — no BIOS/driver/pagefile/system DLL/global env changes; never force OOM.
8. No fake CUDA — user-mode Vulkan/CPU compute and CUDA-source migration only.
9. No second full transformer runtime — llama.cpp stays the AR teacher engine; HCSUDA owns orchestration, vault, memory planning, APIs, UI, tools, metrics.
10. No full-model F32 expansion; no UMA double-counting; mmap bytes are not resident RAM.
11. Model/data downloads require visible consent with repo, file, size, license, revision and digest. Weights, adapters, checkpoints, datasets and `.part` files never enter Git or installers.
12. No unbounded loops — bounded repairs, three distinct evidence-backed attempts, then a recorded blocker.
13. Local-first — loopback and local-only for all DLM training/inference; no cloud training, hosted notebooks, remote inference or data upload without explicit scoped owner approval.
14. No dead UI — every stable control has a tested effect.
15. External dependencies pinned by exact commit/tag with license, notice, SBOM and retrieval date.
16. Owner controls release exceptions — agents never self-declare stable.

## 1. Current artifact contract (verified 2026-12-09)

- **Frozen teacher (Safetensors/BF16 canonical):** `lukey03/Qwen3.5-9B-abliterated` @ `6242e3443765b5ebb35b55e7565b4eeb3e278be2`, `qwen3_5_text` / `Qwen3_5ForCausalLM`, Apache-2.0.
- **Teacher inference artifacts:** `lukey03/Qwen3.5-9B-abliterated-GGUF` @ `dac35c6385d79a6a9fe113d7a3b730348791d37f`; text Q4_K_M 5,627,044,704 B (LFS `dba64d0e…c4695`), vision Q4_K_M 6,594,462,816 B (LFS `eebf93fe…4394`), F16 17,920,697,184 B. Verify tensor table, metadata and SHA-256 before use.
- **Student pilot:** `Qwen/Qwen3.5-0.8B-Base` @ `dc7cdfe2ee4154fa7e30f5b51ca41bfa40174e68`, `qwen3_5` / `Qwen3_5ForConditionalGeneration`, Safetensors 1,746,942,600 B (LFS `c2b1e5a1…bab6c`), Apache-2.0.
- **Reference implementation:** `lamm-mit/DiffusionLLM` @ `f66371d0587f8764d89b34e13ea3536c06388c19` (Apache-2.0); supports Qwen2/Qwen2.5/Qwen3/Llama, **not** Qwen3.5. Disable any Hub upload feature.
- **AR runtime pin:** `ggml-org/llama.cpp` b13099 @ `6668410446f992b372f645730ba25ec98c2439ea` (MIT), CPU + Vulkan lanes built locally.
- Full evidence: `docs/dlm/MODEL_CONTRACT.md`, `docs/dlm/EVIDENCE_INDEX.md`.

## 2. Execution order — DLM-000 → DLM-023

`DLM-000` manifests → `001` hardware probe → `002` DiffusionLLM pin/tests → `003` Qwen3.5 tensor inventory → `004` AR baseline → `005` 0.8B CPU load → `006` tiny DLM math reference → `007` design A/B/C ADR → `008` conversion wrapper (`initialized_untrained`) → `009` attention/mask correctness → `010` CPU LoRA micro-step → `011` short diffusion post-training → `012` local teacher trajectory cache → `013` distillation baseline → `014` coding/tool specialization → `015` sampler optimization → `016` HCSUDA CPU runtime adapter → `017` Vulkan operators → `018` optional Rust port → `019` vision-conditioned DLM → `020` optional 9B research → `021` final evaluation/model card → `022` Studio/packaging → `023` RC.

One package active at a time. Each ends with build/test evidence, checkpoint and status. `SKIP` is never `PASS`. Vision DLM is a separate milestone after text DLM correctness; a distilled 0.8B student is not a parameter-preserving 9B conversion.

## 3. Required durable files

`docs/dlm/STATUS.md`, `FAILURES.md`, `DECISIONS.md`, `MODEL_CONTRACT.md`, `EVIDENCE_INDEX.md`, `GATES.md`. Checkpoint fields are defined in `docs/dlm/STATUS.md`; no vague "tests green" statements.

## 4. Verification habits

Use repository presets (`windows-tests`, `windows-cpu-only`, `windows-validation`, `linux-cpu`), Rust `cargo test/fmt/clippy`, scripts under `scripts/` (secret/openapi/doc/shader/version), and `git diff --check`. Record exact commands, counts, environment and exit codes in `docs/dlm/STATUS.md` and `docs/dlm/EVIDENCE_INDEX.md`.

*Made with love by HCSMedia & timfromhcs.*
