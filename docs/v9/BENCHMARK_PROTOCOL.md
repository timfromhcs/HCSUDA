# HCSUDA V9 Benchmark Protocol

1. **Raw Samples:** Always preserve raw JSON output (`hcsbench --iters N --json`) with device name, backend (`Vulkan` or `CPU`), kernel, shape, `median_ms`, `p10_ms`, `p90_ms`, `gb_per_s`, `gflop_per_s`, and `verified`.
2. **Timing Semantics:** Current `hcsbench` timings are **wall-clock submit+wait** (including Vulkan command submission and fence synchronization), not isolated GPU timestamp-query intervals. Label tables accordingly.
3. **Separate Files:** Store GPU (`radeon680m-*.json`) and CPU (`ryzen7735hs-cpu-*.json`) baselines cleanly; never mix unlike shapes, precisions, or warm/cold states.
4. **Reproducible Tables:** Generate Markdown benchmark tables directly from raw JSON via `scripts/generate_v9_bench_table.py`.
