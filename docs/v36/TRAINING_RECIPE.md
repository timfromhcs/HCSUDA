# V36 Training Recipe — pre-registered 2026-12-14 (before the run)

Base: consented dQwen3.5-0.8B weights (`docs/v32/CONSENT.md`), same 32×32 real slice harness as V34.
V36 additions vs V34 (fixed before running):
- Larger generated fixture set: 24 train items (copy patterns, reversed, interleave, EN-shift,
  DE-shift, tool-pattern; tokens in the 1..25 + MASK range of the slice vocab — same honest toy scope).
- Teacher term: after each epoch-half, one distillation step toward the **base model's**
  (delta=0) unmasking-confidence distribution on the same batch (KL on softmax over vocab,
  weight 0.25). Teacher = the consented base weights themselves (no 9B run, B-007 untouched).
- Sampling evaluation (new primary metric): start from all-MASK, iteratively fill the
  highest-confidence position (model logits), for steps ∈ {8,16,32,64};
  exact-match rate on the 2 held-out items + 6 train items, measured **before** (delta=0)
  and **after** training in the same process.
- Hyperparameters: seed 9501, iterations 480, SGD lr 0.4 (V34 used 240).
Success criteria (pre-registered): sampling exact-match @64 after > before (delta=0)
AND held-out NLL ≤ 1.523570 (V34 result). Otherwise record measured outcome as-is.
Outputs: `artifacts/v36/` + this recipe + `TRAINING_RESULT.md`. No weights into Git.
