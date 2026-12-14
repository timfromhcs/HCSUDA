# V39 Benchmarks — measured 2026-12-14 (this machine)

## Slice training (CPU, V32/V34/V36/V37/V39 harness family)
| Run | Iterations | Held-out NLL | Note |
|---|---:|---:|---|
| delta=0 baseline | 0 | 3.462565 | same-harness reference |
| V34 best | 240 | 1.523570 | original 6 fixtures |
| V36 attempt 2 | 480 | **1.128787** | V34 fixtures + teacher KL 0.25 — published best |
| V37 gen-2 | 480 | 1.373048 | init from V36 best, teacher fixtures — worse, not published |
| V39 gen-3 | 960 | 1.452603 | combined fixtures from base — beats V34, not V36 best → not uploaded |

Rate: 960 iterations ≈ 1.39 s wall (slice only; no throughput claim for full model).

## LoRA full backbone (CPU fp32, seq16, pattern batch)
| Measurement | Value |
|---|---|
| Load time | 7.9 s |
| Step time | ~2.1 s/step (30 steps = 63.8 s) |
| Train loss | 7.843 → 4.664 (monotonic) |
| Held-out pattern loss | 11.036 → **8.751** |
| Adapter | r8 q/v, 319k trainable (V37 posttrain count), 1,281,104 B, SHA `6dd858fc…` |

## MoE scratch (from V37, for reference)
300 steps: dense 0.0006 loss / 16.7 s; MoE 0.0006 / 36.4 s at 2.39× params (task saturated).

## Sampling (from V38)
Full-model greedy unmasking: exact 0.0 at steps 4/8/16/32 (backbone collapses to token 198
on arbitrary-ID fixtures) — see `docs/v38/SAMPLING_RESULT.md`.
