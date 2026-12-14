# V37 Training Result — measured 2026-12-14

## Generation 2 (Born-Again, teacher fixtures) — NOT better, no upload
Command: `hcs_v37_train.py --teacher-fixtures docs/v37/teacher_fixtures.json --fixture-set v34
--init-adapter artifacts/v36/train-v34-s9501-i480-tw0.25/adapter.pt --iterations 480 --teacher-weight 0.25`
- Gen-1 model evaluated in-run (baseline): held-out NLL **1.128787** (matches V36 exactly — consistency check passed).
- After gen-2 training on agent-generated teacher fixtures: **1.373048** — worse.
  Criterion (pre-registered: < 1.128787) **not met** → gen-2 adapter is NOT uploaded;
  the gen-1 adapter (HF `v36/adapter.pt`, commit `086e59fd…`) remains the published best.
- Sampling exact-match: 0.0 before/after (structural slice limitation, as in V36).
- Checkpoint (local only): `artifacts/v37/v37-s9501-i480-tw0.25/adapter.pt` SHA `47a198c1…`.

## Posttrain (normal model → diffusion-masked objective) — works
`scripts/hcs_dlm_posttrain.py posttrain` after V37-002 path/loader repair:
- Held-out NLL **8.867130 → 7.910303** (4 steps, seq32, 319,488 trainable LoRA params),
  reload delta **0** (`heldout_nll_reloaded` identical), all gradients finite, exit 0.
- Checkpoint digest `3f515e574c39cec3ad900e8e6c819254ae6b2181c0694ed8eae31c96e32216b3`
  under `models/dlm_runs/posttrain` (gitignored). This is masked-token post-training
  of AR weights — the honest "conversion to diffusion" step available locally;
  full diffusion sampling in the backbone remains future work (see V36 result).

## MoE from scratch (toy pipeline) — runs, task saturates
`scripts/hcs_v37_moe_scratch.py --steps 300`: dense last_loss 0.0006 (16.7 s),
MoE last_loss 0.0006 (36.4 s, 2.39× params) — `moe_better: false` at saturation.
Pipeline (routing, aux loss, training loop) proven; the pattern task is too easy
to separate architectures. Numbers in `artifacts/v37/moe_scratch.json`.

## Bench/RSI fresh runs
- CTest selective (swe_local, agent_bench, agent_bench_v2): **Passed**.
- `hcs_unit` under CTest segfaulted once, then passed standalone and via CTest re-run
  (281 passed) — recorded as a non-reproduced flake, watched in the final full run.
- `hcs_v31_rsi.py`: `RSI_HARNESS_PASS`, `promotion:false`.
- `hcs_rsi2.py --self-test`: ok, `gate_ok:true`, teacher_shift true. (Without `--self-test`
  it exits 2 by design: "this module never mutates checkpoints".)
