# V30S Benchmarks — fresh 2026-12-14

Protocol: hcsbench --reps 30 --warmup 5, wall_clock_submit_and_wait, verified=true rows. Raw JSON in this directory (vulkan-p400-20261214.json, device1-20261214.json). nvidia-smi snapshot at bench time: Tesla P4 30C/9MiB idle, Quadro P400 38C.

| Backend | Kernel | Shape | Median ms | GB/s | GFLOP/s |
|---|---|---|---:|---:|---:|
| Vulkan Quadro P400 | vecadd_f32 | n=1048576 | 0.6630 | 18.979 | 3.163 |
| Vulkan Quadro P400 | scale_f32 | n=1048576 | 0.6553 | 12.801 | 1.600 |
| Vulkan Quadro P400 | reduce_sum_f32 | n=1048576, g=256 | 0.5120 | 8.192 | 2.048 |
| Vulkan Quadro P400 | matmul_f32 | 256x256x256 | 0.6909 | 1.138 | 48.566 |
| Vulkan Quadro P400 | matvec_f32 | 256x256 | 0.2255 | 1.172 | 0.581 |
| Vulkan Quadro P400 | gemv_q8_0_f32 | 256x1024 | 0.3012 | 0.942 | 1.741 |
| Vulkan Quadro P400 | dequant_q8_0_f32 | n=1048576 | 0.6073 | 8.741 | 0.000 |
| Vulkan Quadro P400 | gemv_f16_f32 | 256x1024 | 0.6965 | 0.760 | 0.753 |
| Vulkan Quadro P400 | dequant_f16_f32 | n=1048576 | 0.7510 | 8.377 | 0.000 |
| Vulkan Quadro P400 | gemv_q8_0_split_f32 | 256x1024 ks=32 | 0.3372 | 0.935 | 1.555 |
| Vulkan Quadro P400 | gemv_f16_split_f32 | 256x1024 ks=32 | 0.3885 | 1.444 | 1.350 |
| Vulkan Quadro P400 | dot_f32 | n=1048576, g=256 | 0.6575 | 12.758 | 3.190 |
| Vulkan Quadro P400 | gemm_f32 | 256x256x256 | 1.4696 | 0.535 | 22.832 |
| Vulkan Quadro P400 | fill_f32 | n=1048576 | 0.6000 | 6.991 | 0.000 |
| Vulkan Quadro P400 | copy_f32 | n=1048576 | 0.5945 | 14.110 | 0.000 |
| Vulkan Quadro P400 | vecsub_f32 | n=1048576 | 0.7481 | 16.820 | 0.000 |
| Vulkan Quadro P400 | vecmul_f32 | n=1048576 | 0.7713 | 16.314 | 0.000 |
| Vulkan Quadro P400 | vecdiv_f32 | n=1048576 | 0.8682 | 14.493 | 0.000 |
| Vulkan Quadro P400 | clamp_f32 | n=1048576 | 0.6342 | 13.227 | 0.000 |
| Vulkan Quadro P400 | matadd_f32 | 256x256 | 0.3390 | 2.320 | 0.000 |
| Vulkan Quadro P400 | matsub_f32 | 256x256 | 0.2243 | 3.506 | 0.000 |
| Vulkan Quadro P400 | matscale_f32 | 256x256 | 0.2596 | 2.020 | 0.000 |
| Vulkan Quadro P400 | scan_f32 | n=1048576, g=256 | 1.0639 | 7.885 | 0.986 |
| Vulkan Quadro P400 | transpose_f32 | 256x256 | 0.3618 | 1.449 | 0.000 |
| CPU Xeon E5-1620 | vecadd_f32 | n=1048576 | 1.4444 | 8.712 | 1.452 |
| CPU Xeon E5-1620 | scale_f32 | n=1048576 | 1.1697 | 7.172 | 0.896 |
| CPU Xeon E5-1620 | reduce_sum_f32 | n=1048576, g=256 | 1.2495 | 3.357 | 0.839 |
| CPU Xeon E5-1620 | matmul_f32 | 256x256x256 | 4.6836 | 0.168 | 7.164 |
| CPU Xeon E5-1620 | matvec_f32 | 256x256 | 1.1276 | 0.234 | 0.116 |
| CPU Xeon E5-1620 | gemv_q8_0_f32 | 256x1024 | 0.0000 | 0.000 | 0.000 |
| CPU Xeon E5-1620 | dequant_q8_0_f32 | n=1048576 | 0.0000 | 0.000 | 0.000 |
| CPU Xeon E5-1620 | gemv_f16_f32 | 256x1024 | 0.0000 | 0.000 | 0.000 |
| CPU Xeon E5-1620 | dequant_f16_f32 | n=1048576 | 0.0000 | 0.000 | 0.000 |
| CPU Xeon E5-1620 | gemv_q8_0_split_f32 | 256x1024 ks=32 | 0.0000 | 0.000 | 0.000 |
| CPU Xeon E5-1620 | gemv_f16_split_f32 | 256x1024 ks=32 | 0.0000 | 0.000 | 0.000 |
| CPU Xeon E5-1620 | dot_f32 | n=1048576, g=256 | 1.2319 | 6.809 | 1.702 |
| CPU Xeon E5-1620 | gemm_f32 | 256x256x256 | 4.6644 | 0.169 | 7.194 |
| CPU Xeon E5-1620 | fill_f32 | n=1048576 | 1.0834 | 3.871 | 0.000 |
| CPU Xeon E5-1620 | copy_f32 | n=1048576 | 1.1177 | 7.505 | 0.000 |
| CPU Xeon E5-1620 | vecsub_f32 | n=1048576 | 1.2717 | 9.895 | 0.000 |
| CPU Xeon E5-1620 | vecmul_f32 | n=1048576 | 1.3530 | 9.300 | 0.000 |
| CPU Xeon E5-1620 | vecdiv_f32 | n=1048576 | 1.9252 | 6.536 | 0.000 |
| CPU Xeon E5-1620 | clamp_f32 | n=1048576 | 1.3426 | 6.248 | 0.000 |
| CPU Xeon E5-1620 | matadd_f32 | 256x256 | 1.0830 | 0.726 | 0.000 |
| CPU Xeon E5-1620 | matsub_f32 | 256x256 | 1.0616 | 0.741 | 0.000 |
| CPU Xeon E5-1620 | matscale_f32 | 256x256 | 1.0598 | 0.495 | 0.000 |
| CPU Xeon E5-1620 | scan_f32 | n=1048576, g=256 | 1.1839 | 7.086 | 0.886 |
| CPU Xeon E5-1620 | transpose_f32 | 256x256 | 1.0688 | 0.491 | 0.000 |

Timing includes submit+wait overhead (no timestamp queries — known limitation in docs/KNOWN_LIMITATIONS.md). Historical v27 numbers remain in docs/v27/BENCHMARK_PROOF.md and are not averaged with these.

*Made with love by HCSMedia & timfromhcs.*
