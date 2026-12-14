---
name: hcsuda-trainer-teacher
description: Train and benchmark local HCSUDA models with the agent as teacher — generate labeled fixtures, run bounded slice/LoRA/post-training scripts, measure held-out loss against a pre-registered baseline, and publish only measured improvements to Hugging Face. Use for diffusion post-training, distillation, LoRA/QLoRA attempts, and model-card updates.
---

# HCSUDA Trainer-Teacher

Use this skill when a task asks to train, fine-tune, distill, or benchmark a local model
with the agent acting as teacher/generator and the local weights as student.

## Discovery (metadata only)

- Entrypoints: `scripts/hcs_v37_train.py` (slice delta + sampling eval), `scripts/hcs_v36_lora.py`
  (full-backbone LoRA, `DiffuQwen35` via AutoModel), `scripts/hcs_dlm_posttrain.py posttrain`
  (masked post-training), `scripts/hcs_v37_moe_scratch.py` (toy MoE pipeline).
- Consent: weights need a row in `docs/v32/CONSENT.md` (repo, file, size, licence, revision, digest).
  Never download without it; never commit weights (`artifacts/`, `models/` are gitignored).
- Published best slice adapter: HF `timfromhcs/hcsuda-dqwen3.5-0.8B-dlm` path `v36/`
  (held-out NLL 1.128787). Beat it in the same harness or do not publish.

## Body

1. **Pre-register first.** Write the recipe (data, seed, iterations, lr, success criterion)
   in `docs/v<era>/TRAINING_RECIPE.md` BEFORE running. Criterion must name the baseline number.
2. **Teacher data.** Generate fixtures as JSON (src/tgt token sequences in the slice vocab,
   or real-token sequences for LoRA). Label provenance honestly: agent-generated = synthetic.
   Contradictory fixtures (same input → different targets) poison the metric; check first.
3. **Student run.** Slice: `hcs_v37_train.py --teacher-fixtures <file> --iterations N`.
   Lower LR (0.1) when continuing from a good adapter; 0.4 from base. Budget: slice runs are
   seconds; LoRA seq16 ≈ 2 s/step on this CPU — keep steps bounded and memory-checked
   (skip start when free RAM < ~6 GiB).
4. **Measure, same harness.** Report delta=0 baseline, trained held-out NLL, and sampling
   exact-match separately. Sampling of the slice model is structurally 0.0 (per-position
   independence) — say so instead of hiding it.
5. **Publish only improvements.** Upload adapter + metrics via the HF MCP
   (`hf_fs_write put --base64` for ≤ ~2 MB files), then read back with `stat` and compare
   size/SHA-256. A worse run stays local with its numbers in the ledger.
6. **LoRA path.** Load custom archs via `AutoModel` + `trust_remote_code=True`; if the
   model returns no `.loss`, compute shifted cross-entropy from logits manually.
   QLoRA (bnb 4-bit) only if the hardware actually supports it — otherwise record not-run.

## Resources on demand

- `docs/v36/TRAINING_RESULT.md`, `docs/v37/TRAINING_RESULT.md`, `docs/v34/TRAINING_RESULT.md` — measured history.
- `docs/v32/CONSENT.md` — what may be downloaded/trained/published.
- `docs/KNOWN_LIMITATIONS.md` — honest bounds (toy fixtures, no quality claims).
