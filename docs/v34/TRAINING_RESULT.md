# V34 Training Result — measured 2026-12-14 (attempt 1 of max 3)

Recipe: `docs/v34/TRAINING_RECIPE.md` (pre-registered). Command:
`.venv-cuda-pascal\Scripts\python.exe -B scripts\hcs_v34_train.py --steps 64 --seed 9501 --iterations 240 --lr 0.4` → Exit 0.

| Metric | Value |
|---|---|
| Baseline held-out NLL (delta=0, same harness, same run) | **3.462565** |
| After training held-out NLL | **1.523570** |
| V32 baseline held-out NLL (selected 64, `artifacts/v32/benchmark.json`) | 2.956753 |
| Train loss first → last | 3.466792 → 2.135520 |
| EN / DE adherence, tool_call_exact (toy fixtures) | 1.0 / 1.0 / 1.0 |
| Real-slice digest (unchanged input proof) | `a0b04502108c5a1043af8b9186279378699f9a2d1ac0142807a8f82859a8a372` |
| New adapter | `artifacts/v34/train-s9501-i240-lr0.4/adapter.pt` (gitignored) |
| Adapter SHA-256 | `2769d55f4d2026f0ab47f0eafcea5d5f7ae19ebca9c9edfcb608dbe3404b98a5` |
| Train wall time (slice only) | 530 ms |

Verdict: **better** under the pre-registered criterion (trained 1.523570 < V32 2.956753,
and < same-run delta=0 baseline 3.462565). Caveats, unchanged from V32: synthetic
fixtures, 32×32 real-weight slice only, `full_model_training: false` — this is a bounded
micro-step measurement (held-out NLL −56% vs delta=0 in the same harness), **not** a
general Qwen quality claim. The V32 comparison crosses eval-seed conventions
(V34 evaluates with seed+777); the same-run delta=0 comparison is the clean one.
No further attempts needed; attempt budget used: 1/3.
