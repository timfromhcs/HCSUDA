# V34 Training Recipe — pre-registered before the run (2026-12-14)

Goal (owner: "selber hier trainieren und benchmarken bis besser"): train on this PC,
measure held-out improvement against a same-harness baseline. Max 3 attempts.

- Base weights (consented, already local): `UT-IFML/dQwen3.5-0.8B-Base`
  `model.safetensors` @ rev `a3005b4…`, SHA `ef14cffbe345b48833abf43a83cc0cda9af4d3e17c4f868da8f67ce5a42450dc`
  (`docs/v32/CONSENT.md`). No new download.
- Method: bounded real-weight slice micro-step as in `scripts/hcs_v32_train.py`
  (32×32 embedding slice, rank-free delta, masked-token denoising, synthetic fixtures —
  explicitly NOT full-model fine-tuning, no quality claim beyond fixtures).
- V32 baseline to beat: selected steps=64, heldout_nll **2.956753**
  (`artifacts/v32/benchmark.json`, seed 9501, iterations 44).
- V34 attempt parameters (fixed before running):
  seed 9501 (same generator sequence family), steps=64, iterations=240,
  SGD lr=0.4 (same as V32; schedule change only if attempt 1 diverges).
  Baseline (delta=0) held-out NLL is measured in the same run for reference.
- Success criterion (pre-registered): heldout_nll strictly < 2.956753 AND
  lang/tool fixture scores remain 1.0. Otherwise result is recorded as "not better"
  with the measured numbers — no fixture changes after seeing results.
- Outputs: adapter + metrics under `artifacts/v34/` (gitignored), this recipe,
  and `docs/v34/TRAINING_RESULT.md` after the run. No weights enter Git.
