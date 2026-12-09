# DLM Model Card — research artifacts only (2026-12-09)

**Status:** research checkpoint, **not promoted**, not a stable release. Owner-controlled decision required for any promotion.

## Artifacts and provenance

| Role | Artifact | Revision / quant | Local proof |
|---|---|---|---|
| Frozen AR teacher | `lukey03/Qwen3.5-9B-abliterated-GGUF` → `Qwen3.5-9B-abliterated-Q4_K_M.gguf` | `dac35c6385d79a6a9fe113d7a3b730348791d37f`, Q4_K_M, Apache-2.0 | 5,627,044,704 B, SHA-256 `dba64d0e…c4695`, 427 tensor records, 0 vision tensors, 0 MTP tensors |
| Canonical teacher (deferred) | `lukey03/Qwen3.5-9B-abliterated` Safetensors/BF16 | `6242e3443765b5ebb35b55e7565b4eeb3e278be2` | Revision/tensor metadata verified; file not downloaded (owner chose efficient GGUF) |
| Student pilot | `Qwen/Qwen3.5-0.8B-Base` Safetensors | `dc7cdfe2ee4154fa7e30f5b51ca41bfa40174e68`, Apache-2.0 | 1,746,942,600 B, SHA-256 `c2b1e5a1…bab6c`, 488 tensor records |
| Reference code | `lamm-mit/DiffusionLLM` | `f66371d0587f8764d89b34e13ea3536c06388c19`, Apache-2.0 | cloned/pinned; 81 tests pass; one Windows/WSL path case fails (B-006) |
| AR runtime | `ggml-org/llama.cpp` b13099 | `6668410446f992b372f645730ba25ec98c2439ea`, MIT | CPU + Vulkan built; only CPU lane used for measured work |

The teacher is an **abliterated** model (upstream-reported low refusal rate). Any output can be unsafe; use local-only and do not treat it as a safety-aligned assistant. No data upload is performed.

## Intended use

- Local research on hybrid Qwen3.5 block-diffusion conversion, masked denoising and bounded CPU training.
- Reproducing the measured fixtures and small LoRA/distillation steps in this repository.
- **Not** intended for production chat, safety-critical use, or claims of 9B parameter-preserving DLM conversion.

## What was actually measured

| Measurement | Result | Context |
|---|---|---|
| AR teacher CPU smoke | 13.8 prefill / 5.8 decode tok/s | single short prompt, llama-cli b13099 CPU, 4 threads; not a benchmark |
| Student CPU forward | `Qwen3_5ForConditionalGeneration`, 852,985,920 params, logits `(1,3,248320)`, all finite | bf16, offline, local tokenizer/config |
| LoRA micro-step | 24 finite grad tensors, loss 12.8207 → 11.6116 post-step, checkpoint digest `581e5462…`, reload Δ=0 | 12 target modules, rank 8, synthetic fixed batch |
| Bounded post-training | held-out synthetic NLL 11.2208 → 10.4045, 4 steps, seq 32, checkpoint `57f4431e…` | deterministic increment-by-3 fixture; not real-data quality |
| Teacher top-20 logits | 4 fixed prompts captured with provenance and per-record SHA-256 | CPU llama-server loopback, `-ngl 0`, ctx 256; server stopped after capture |
| Top-k distillation baseline | KL 1.3396 → 1.2777, 4 finite step losses, checkpoint `8e7d4725…` | teacher Q4_K_M top-20 distribution matching, **not** full-vocab OPD |
| DLM math parity | hand fixtures + 5 Rust tests + 4 tiny Vulkan kernels | Python/Rust/C++ CPU-oracle differential; small bounded tensors |
| Repo gates | CTest 15/15, `cargo test -p hcsuda-dlm` 5/5, fmt/clippy clean, `git diff --check` 0 | exact commands in `EVIDENCE_INDEX.md` |

## Explicitly not claimed

- No trained DLM checkpoint is promoted; the conversion wrapper is not a runnable DLM model.
- No vision-DLM, image/video diffusion quality, MTP correctness or BF16-equivalent teacher logits.
- No real-task evaluation, SWE-bench/leaderboard score or human preference result.
- No full-vocab on-policy distillation; only top-20 distribution matching on four prompts.
- **No Vulkan full-model inference or training** (B-007: OOM-protect crash with `-ngl 99`); tiny kernel parity is not evidence of full-model safety.
- No stable release, signed artifact or CI success claim.

## Limitations and risks

- Teacher distribution is Q4_K_M; all teacher targets are labelled with quant and revision.
- Student fixtures are synthetic; improvements prove the training loop, not usefulness.
- Model drive D: is a USB 500 GB volume with ~64 GB free at last probe; mmap does not make it fast.
- Machine has 19.79 GB RAM and ~8.88 GiB Vulkan UMA budget; do not sum them.
- B-006 Windows/WSL path failure in upstream DiffusionLLM tests is documented, not relabelled.

## Reproduction

Commands, exact paths, hashes and exit codes are in `docs/dlm/EVIDENCE_INDEX.md`; live checkpoint in `docs/dlm/STATUS.md`; gates in `docs/dlm/GATES.md`; blockers in `docs/dlm/FAILURES.md`.

*HCSMedia & timfromhcs — research evidence only.*
