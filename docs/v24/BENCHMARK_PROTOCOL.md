# V24 BENCHMARK PROTOCOL (condensed from plan §15, §33)

## Mandatory metadata per inference benchmark

- model repo / immutable revision / file, model SHA-256, projector SHA-256;
- quant + actual tensor-type inventory from `hcsgguf --tensors` (never inferred from filename);
- llama.cpp commit, build flags, executable hash; HCSUDA commit, compiler, OS build, Vulkan driver/API, device;
- physical RAM, available RAM, UMA budget, volume type/bus;
- context, prompt/generated tokens, batch/ubatch, threads, CPU/GPU placement;
- mmap/lazy flags **and runtime confirmation**; MTP mode/depth/acceptance;
- vision mode, projector offload, image dimensions/token budget;
- cold/warm definition and whether process restarted;
- prefill tok/s, decode tok/s, first-token latency, total latency, p50/p95/p99;
- disk bytes read, page faults/cache misses, working-set peak, Vulkan allocation peak;
- raw samples + JSON output + exact command.

## Cold/warm

- Cold: fresh process; document OS cache state; never clear global caches on the owner's machine.
- Warm: same process after defined warm-up; warm PLE only if the artifact actually has a lazy table.
- 5 warm-ups + >=30 measured repetitions for microbenchmarks; >=10 fixed-prompt runs for long generations; preserve raw data.
- Compare MTP/quant profiles with identical prompts, seed, token limit, context, quant, backend, sampling.

## Honesty rules

- Correctness and stability are hard gates; never average incomparable cold/warm workloads.
- 100 tok/s is a stretch target only — publish the measured attainable range instead.
- DLM: report denoising forward calls, tokens committed per step, full-sampler wall time.
- Image diffusion: NFE/steps, resolution, VAE decode, LoRA count, cold/warm residency, total wall time.
- Distillation speedups count only at matched quality/diversity, resolution and seed distribution.
- No local fixture set is labelled SWE-bench or a published leaderboard score.
