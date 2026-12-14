# V36 Training Result — measured 2026-12-14

Recipe: `docs/v36/TRAINING_RECIPE.md`. Trainer: `scripts/hcs_v36_train.py`.

## Attempt 1 (v36 fixtures, 480 it., teacher 0.25) — NOT better than V34
- held-out NLL 3.462565 (delta=0) → **2.782107**; V34 stand 1.523570 **not met**.
- Sampling exact-match: 0.0 before and after at steps 8/16/32/64.
- Diagnosis: the generated shift-fixtures are contradictory (same input, shifted targets) —
  irreducible loss; and the slice model is per-position independent, so greedy confidence
  sampling from all-MASK is degenerate (all masked positions share one distribution).

## Attempt 2 (v34 fixtures, 480 it., teacher 0.25) — better than V34 on NLL
- held-out NLL 3.462565 → **1.128787** (V34: 1.523570; criterion `<=` met).
- Sampling exact-match: still 0.0 at all step counts (structural, see above — reported, not hidden).
- Adapter: `artifacts/v36/train-v34-s9501-i480-tw0.25/adapter.pt`,
  SHA-256 `c2707cc1ba3aeec3b9d930efe69871c4b69e1c011f40678bbb9fc41b946a8581` (5993 B).
- Uploaded to https://huggingface.co/timfromhcs/hcsuda-dqwen3.5-0.8B-dlm (path `v36/adapter.pt`,
  commit `086e59fd6283d487d0941fe4e9c2f19602fe3266`; metrics commit `46572e94…`), read-back verified.

## LoRA full-model attempt (scripts/hcs_v36_lora.py, 3 attempts)
1. `AutoModelForCausalLM` rejects custom `DiffuQwen35Config` — structured failure.
2. `AutoModel` (auto_map) loads; output has no `.loss` — structured failure.
3. Manual shifted-CE loss from logits: **works**. CPU fp32, seq16, LoRA r=8 on q/v_proj of
   24 layers (suffixes present), losses 9.043662 → 9.027737 → 9.011646 (random-token batch —
   loop proof, no quality claim). Adapter saved: `artifacts/v36/lora/adapter_model.safetensors`
   (1,281,104 B, SHA `13ee6715364f1805b57119fa544fd67ddce833f7bcc67358c03b82f32868207c`).
   Config+result uploaded to HF (`v36/lora/`, commits `13e39ada…`, `ae0e5d52…`);
   the 1.28 MB binary itself exceeds comfortable MCP content handling — owner CLI upload
   remains the fallback (`hf upload timfromhcs/hcsuda-dqwen3.5-0.8B-dlm <file> v36/lora/...`).
   QLoRA (bnb 4-bit) not attempted: Pascal-cc6.1 support in bitsandbytes is doubtful;
   recorded as not-run rather than failed-silently.

## What this does not claim
No from-scratch 1B training, no 9B teacher run (B-007), no general language quality.
Sampling exact-match of the slice model is 0.0 — the slice lacks cross-position mixing,
so confidence-ordered unmasking cannot reconstruct copy patterns. Full-model diffusion
sampling remains future work on the real backbone (LoRA loop now proven loadable/trainable).
