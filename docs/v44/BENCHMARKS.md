# V44 Local Benchmark Battery — 2026-12-14

One command: `python -B scripts/hcs_v44_bench_all.py`. Every number below is
read back from the tool's own output in this run; kernel micro-benchmarks
live in `docs/v30s/BENCHMARKS.md` (hcsbench, 30 reps, raw JSON).

| Bench | Command | Exit | Sec | Headline |
|---|---|---:|---:|---|
| swe-local-realbugs | `C:\Users\t666m\AppData\Local\Programs\Python\Python311\python.exe -B scripts/hcs_v43_swe_realbugs.py` | 0 | 4.02 | gold 3/3 resolved, noop 0/3 (see docs/v37) |
| v32-dlm-bench | `C:\Users\t666m\AppData\Local\Programs\Python\Python311\python.exe -B scripts/hcs_v32_bench.py` | 0 | 0.17 | V32_BENCHMARK_PASS selected=64 |
| rsi-harness | `C:\Users\t666m\AppData\Local\Programs\Python\Python311\python.exe -B scripts/hcs_v31_rsi.py` | 0 | 0.15 | RSI_HARNESS_PASS promotion=false |
| wasm-kernels | `node webgpu-demo/test-wasm.mjs` | 0 | 0.18 | WASM_TEST_PASS kernels=21 |

Training artifacts benchmarked alongside (same-day runs):
- Slice best: held-out NLL 1.128787 (V36, HF `v36/adapter.pt`).
- LoRA long: held-out 11.036 → 6.158, plateau @175 (HF `v43/lora_long/`).
- From-scratch suite: dense 5.744→2.914, MoE 5.702→2.780 (300 steps, teacher corpus).

*Made with love by HCSMedia & timfromhcs.*
