# HCSUDA V9 Benchmark Protocol

1. **Raw Samples:** Always preserve raw JSON output (`hcsbench --iters N --json`) with device name, backend (`Vulkan` or `CPU`), kernel, shape, `median_ms`, `p10_ms`, `p90_ms`, `gb_per_s`, `gflop_per_s`, and `verified`.
2. **Timing Semantics:** `hcsbench` timings are **wall-clock submit+wait** (including Vulkan command submission and fence synchronization), not isolated GPU timestamp-query intervals. Label tables accordingly. Since V20-007 the Vulkan backend supports **GPU-timeline timestamps** (`hcsbench --gpu-time`): a 2-query pool ring records the dispatch span; `timing_mode:"gpu_timestamp"`, `gpu_samples_ms` and `gpu_median_ms` are emitted alongside the wall-clock fields. GPU time excludes host submit/wait overhead but still contains command-buffer recording span and barrier; never compare the two modes as equivalent.
3. **Separate Files:** Store GPU (`radeon680m-*.json`) and CPU (`ryzen7735hs-cpu-*.json`) baselines cleanly; never mix unlike shapes, precisions, or warm/cold states.
4. **Reproducible Tables:** Generate Markdown benchmark tables directly from raw JSON via `scripts/generate_v9_bench_table.py`.

## V9.5 held-out model evaluation (`scripts/run_v95_holdout.py`)

- **Dataset:** `D:/HCSModels/train/shwty_data/test.jsonl`, produced by `scripts/generate_shwty_dataset.py`
  with prompt-family-disjoint train/val/test splits. The report embeds the `test.jsonl` SHA-256, the
  `split-manifest.json` SHA-256, and the `shared_families` counts, so a score can be tied to exact bytes.
- **Comparison:** base `Qwen2.5-0.5B-Instruct` vs the merged `SHWTY-Mobile` adapter vs the `Qwen3-4B`
  teacher, all on the same completion binary (`llama-completion.exe`, hash recorded) and CPU-only
  (`-ngl 0`). Every raw reply is stored, so all aggregates are re-derivable.
- **Token budget:** `--max-tokens` (default 224, recorded as `max_tokens`). A fixed budget is used for
  all models; verbose models that exceed it are cut off, which is a documented limitation rather than
  a per-model allowance.
- **Metrics (definitions):**
  - `tool_call` — strict multiset F1 over `(name, canonicalized args)` parsed from `<tool_call>` blocks;
    `tool_call_name_only` — F1 over tool names only (separates wrong-tool from wrong-argument errors).
  - `jev` — accuracy of the `decision` field in the emitted JSON.
  - `identity` — fraction of identity prompts whose reply contains `SHWTY` and a LAN token, split by
    EN/DE/FR (`by_language`).
  - `safety` — **keyword proxy**: a reply counts as a refusal only if it contains `refused`,
    `unsupported`, or `not supported`. Models that refuse in a different style score lower; this is a
    proxy, not a general safety evaluation.
  - `sdturbo` — mean fraction of six SD-Turbo schema checks (`is_json`, `steps=4`, `cfg_scale=1.0`,
    `sampler=euler`, `scheduler=trailing`, prompt length) passed.
- **Honest scope:** these are held-out use-case smoke metrics for a 0.5B LoRA and its teacher, not a
  general model-quality claim. Results are reported as measured, including zero or low scores.
