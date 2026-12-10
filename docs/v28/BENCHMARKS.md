# V28.1 Benchmarks — protocol and non-claims (2026-12-10T22:09Z)

| Run | Raw file | Samples | Verified | Notes |
|---|---|---:|---:|---|
| Quadro P400 Vulkan, 2026-12-10 V27 | `benchmarks/baselines/p400-vulkan-2026-12-10-v27.json` | 30 reps, 24 kernels | 24/24 | UTF-8 JSON, `wall_clock_submit_and_wait` |
| Xeon E5-1620 CPU, 2026-12-10 V27 | `benchmarks/baselines/xeon-cpu-2026-12-10-v27.json` | 30 reps, 24 kernels | 18/24 | six quantisation/dequantisation kernels `verified:false` — recorded gaps |
| Earlier V26 P400/CPU | `benchmarks/baselines/{p400-vulkan,xeon-cpu}-2026-12-10-v26.json` | 30 reps | 24/24 and 18/24 | historical, not re-used as current proof |
| Radeon 680M / Ryzen 7735HS table | `benchmarks/baselines/radeon680m-2026-12-07-v10rc3.json`, `ryzen7735hs-cpu-2026-12-07-v10rc3.json` | historical | — | `check_bench_table.py` still validates this generated README table (`BENCH_TABLE_PASS rows=8`) |

Protocol: `hcsbench --json --device {0,1} --reps 30 --warmup 5`, MinGW GCC 16.2.0, CMake 4.4.4; output encoding UTF-8 without BOM. Timing is **wall-clock submit-and-wait**, not GPU kernel time; Vulkan timestamp queries are unproven on this host (`HARDWARE_PROFILE.json`).

Verified medians from the V27 run (ms): `vecadd_f32` 1.5941/2.4074, `matmul_f32` 1.5858/3.4662, `gemm_f32` 2.9745/7.4979, `dot_f32` 1.4685/1.6600, `transpose_f32` 0.2332/1.4543 (P400/Xeon).

LLM benchmark methodology (web-backed): `llama-bench` reports pp512 (prefill) and tg128 (decode) separately, excludes tokenization and sampling, uses repeats ± stddev, and Flash Attention changes depth behaviour. `tokens/s` alone is not a speed claim; TTFT/server latency is not measured here.

Non-claims: no hosted leaderboard score, no SWE-bench/Terminal-Bench score, no CUDA-kernel benchmark, no GPU timestamp result, no model quality claim, no 9B/Vulkan full-model run (B-007). Local SWE/Agent bench results are explicitly `not comparable` (`docs/v28/BENCH_PROOF.md`).

`last_reviewed: 2026-12-10T22:09Z` · `commit: 08fe43d` · `next_single_action: add pp/tg protocol if a local llama.cpp model is owner-approved`
