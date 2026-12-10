# V26 Benchmark proof — fresh measured data (2026-12-10T18:08Z)

> All rows are HCSUDA-measured on this machine, not upstream-reported. Command: `hcsbench --json --device N --reps 30 --warmup 5` (MinGW GCC 16.2.0 build). Timing mode is `wall_clock_submit_and_wait` unless stated.

## Hardware and protocol

| Item | Value |
|---|---|
| CPU | Intel(R) Xeon(R) CPU E5-1620 0 @ 3.60 GHz (this workspace VM) |
| GPU | NVIDIA Quadro P400, Vulkan, driver 582.78 |
| Build | `D:\HCSUDA\build\mingw-cpu\hcsbench.exe`, product 14.0.0 |
| Protocol | 5 warm-ups, 30 repetitions, 24 kernels per backend, `verified` flag from output comparison |
| Raw Vulkan | `benchmarks/baselines/p400-vulkan-2026-12-10-v26.json` (24/24 verified) |
| Raw CPU | `benchmarks/baselines/xeon-cpu-2026-12-10-v26.json` (18/24 verified) |
| Encoding | UTF-8 without BOM; JSON parsed and row counts checked after write |

## Measured medians (ms)

| Kernel | Shape | Quadro P400 (Vulkan) | Xeon E5-1620 (CPU) |
|---|---|---|---|
| `vecadd_f32` | `n=1048576` | 1.2633 | 3.3346 |
| `matmul_f32` | `256x256x256` | 0.9753 | 3.2609 |
| `gemm_f32` | `256x256x256` | 2.9470 | 8.2876 |
| `dot_f32` | `n=1048576, g=256` | 0.9646 | 1.7345 |
| `transpose_f32` | `256x256` | 0.2313 | 1.3182 |

## Honest gaps

- The CPU verification failed for six quantisation/dequantisation kernels: `gemv_q8_0_f32`, `dequant_q8_0_f32`, `gemv_f16_f32`, `dequant_f16_f32`, `gemv_q8_0_split_f32`, `gemv_f16_split_f32`. They are included in the raw JSON with `verified:false`; they are **not** counted as passing quality gates.
- This fresh data does not replace the historical Radeon 680M table that `scripts/check_bench_table.py` checks. That table remains generated from `benchmarks/baselines/radeon680m-2026-12-07-v10rc3.json` and `ryzen7735hs-cpu-2026-12-07-v10rc3.json`; it passes with `BENCH_TABLE_PASS rows=8`.
- No GPU timestamp mode was used here (`--gpu-time` not passed); all values are wall-clock submit-and-wait.
- No speedup claim is made without the raw samples; no model, training or inference result is claimed.

*Made with love by HCSMedia & timfromhcs.*
