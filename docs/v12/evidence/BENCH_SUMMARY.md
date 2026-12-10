# v12 benchmark summary (measured 2026-12-10)

- CPU: `Intel(R) Xeon(R) CPU E5-1620 0 @ 3.60GHz`, backend `CPU`, `timing_mode: wall_clock_submit_and_wait`, 30 reps + 5 warmups, `verified:true` for all 8 required kernels.
- Vulkan: `Quadro P400`, backend `Vulkan`, `timing_mode: gpu_timestamp` (`--gpu-time` works — L-11 fixed), 30 reps + 5 warmups, `verified:true` for all 8 required kernels. **Tesla P4 (TCC) is not a Vulkan device** — its real proof is `docs/v11.3/evidence/cuda-probe.json` (torch cu126 FP32).
- Raw: `docs/v12/evidence/bench-cpu-device0.json`, `docs/v12/evidence/bench-vulkan-device0.json`.
- Median ms (CPU / Vulkan P400 GPU timestamp): vecadd 1.3675 / 0.452768, scale 1.0364 / 0.314176, reduce_sum 1.0528 / 0.153920, matmul 5.4589 / 0.443520, dot 1.1633 / 0.006368, gemm 6.1731 / 1.236384, scan 1.0490 / 0.825696, transpose 0.8953 / 0.064640.
- No speed claim beyond these numbers; no bf16/FP8 hardware claim on Pascal.
