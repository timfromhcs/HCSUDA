# V27 Benchmark proof — final-tree measurement (2026-12-10T19:50Z)

> HCSUDA-measured on the final V27 tree, not upstream-reported. Command: `hcsbench --json --device N --reps 30 --warmup 5` with the MinGW build at `build/mingw-cpu/hcsbench.exe`. Encoding: UTF-8 without BOM.

## Hardware / protocol

| Item | Value |
|---|---|
| CPU | Intel(R) Xeon(R) CPU E5-1620 0 @ 3.60 GHz (workspace VM) |
| GPU | NVIDIA Quadro P400 (Vulkan), driver 582.78 |
| Protocol | 5 warm-ups, 30 repetitions, 24 kernels per backend, `verified` from the tool |
| Raw Vulkan | `benchmarks/baselines/p400-vulkan-2026-12-10-v27.json` — 24/24 verified, 30 samples |
| Raw CPU | `benchmarks/baselines/xeon-cpu-2026-12-10-v27.json` — 18/24 verified, 30 samples |
| Timing | `wall_clock_submit_and_wait`; no `--gpu-time`, so no GPU-timestamp claim |

## Medians (ms)

| Kernel | Shape | Quadro P400 (Vulkan) | Xeon E5-1620 (CPU) |
|---|---|---|---|
| `vecadd_f32` | `n=1048576` | 1.5941 | 2.4074 |
| `matmul_f32` | `256x256x256` | 1.5858 | 3.4662 |
| `gemm_f32` | `256x256x256` | 2.9745 | 7.4979 |
| `dot_f32` | `n=1048576, g=256` | 1.4685 | 1.6600 |
| `transpose_f32` | `256x256` | 0.2332 | 1.4543 |

## Honest gaps

- Six CPU quantisation/dequantisation kernels are `verified:false`: `gemv_q8_0_f32`, `dequant_q8_0_f32`, `gemv_f16_f32`, `dequant_f16_f32`, `gemv_q8_0_split_f32`, `gemv_f16_split_f32`. They remain in the raw JSON and are not counted as passing quality gates.
- These numbers do **not** replace the historical Radeon 680M table that `scripts/check_bench_table.py` checks; that table remains generated from the v10rc3 baselines and passes with `BENCH_TABLE_PASS rows=8`.
- No speedup claim is made without the raw samples. No model/training/inference result is claimed.

*Made with love by HCSMedia & timfromhcs.*
