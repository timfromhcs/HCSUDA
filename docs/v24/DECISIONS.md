# ADR-V24-000 — Primary model: 9B agentic abliterated replaces 35B (2026-12-09)

- **Status:** accepted (owner instruction 2026-12-09T14:10Z).
- **Context:** `docs/v24/AGENTS_V24_ORIGINAL.md` centres the entire plan on `satellitedown/Qwen4-35B-A3B-Abliterated-GGUF`. Owner instructed: "No no 35B just 9B qwen" and then "3.5 9B agentic finetune abliterated modell suchen", with full V24 scope.
- **Decision:** replace the primary artifact with a verified Qwen3.5-9B agentic-finetune abliterated bundle. All V24 gates, phases and non-negotiable rules remain in force; only model-family-specific tensor claims (PLE, `qwen4exp`, integrated MTP, 7-matrix oblique edit) are void until re-verified for `qwen35`.
- **Selected artifact:** `mradermacher/DeepSeek-V4-Pro-Qwen3.5-9B-UNCENSORED-heretic-GGUF`, revision `a713868aa6cd2df2225dee8f77d1b8b07414d742`, Q4_K_M + `mmproj-f16` (see `MODEL_CONTRACT.md`).
- **Why it fits the request:** tags `tool-use`, `function-calling`, `reasoning`, `sft`, `rl`, `gspo`, `heretic`, `uncensored`, `decensored`, `abliterated`; base model is an SFT/RL student of DeepSeek-V4-Pro on Qwen3.5-9B, decensored with Heretic v2.0.0.dev0 ARA (refusals 3/100 vs 100/100, KL 0.0422 — upstream claims, not HCSUDA measurements).
- **Rejected alternatives:** `AGofficial/Qwen4-9b-Preview` (zero-training surgery, no mmproj/MTP evidence, preview); `huihui-ai/Huihui-Qwen3.5-9B-abliterated` (abliterated but not agentic tool-use finetune); `unsloth/Qwen3.5-9B-GGUF` and `Qwen/Qwen3.5-9B` (no abliterated/agentic finetune). Alternatives remain valid baselines, not the primary.
- **Consequences:** 5.78 GB main file + 0.92 GB projector fit comfortably on D: (79.8 GB free at inspection). No HDD-lazy-PLE requirement assumed; `qwen35` has hybrid Gated DeltaNet + attention, no 20B PLE table. MTP is an upstream tag only — must be proven at runtime before any MTP gate (§9, V24-003).

# ADR-V24-001 — Immutable model artifact DAG
- Parent weights are never overwritten; every edit/merge/quant produces a child artifact ID from canonical manifest + ordered tensor hashes. Operation IDs bind config, tool versions and input IDs. Fail-closed validation before a child can be published as runnable. (Plan §25.1, G16.)

# ADR-V24-002 — AR and DLM are separate runtime paths
- The 9B Qwen3.5 AR model stays on pinned llama.cpp. A converted DLM is a different artifact with its own sampler; it is never routed through causal AR decode. MTP is not a denoising objective. (Plan §24.1, §26.4, G19/G20.)

# ADR-V24-003 — Image/video diffusion is a separate model family
- Qwen3.5-9B remains planner/captioner/critic; the denoiser, VAE and text encoder are separate weights. No `mmproj` substitution for a Qwen-Image-style text encoder; GGUF is not assumed loadable by every Diffusers pipeline. (Plan §27.)

# ADR-V24-004 — Local-first compute and data privacy
- No cloud runner, paid API, upload or remote training by default. Every external workload needs explicit scope (provider, GPU, cost, data, retention) and credential revocation. (Plan §28.8, §29.3, G24.)

# ADR-V24-005 — Inference boundary: external-process adapter first
- Pin llama.cpp by exact commit; launch `llama-server` with a safe argv vector, loopback only, bounded capture and process-tree cleanup. In-process C API only after conformance. No second transformer runtime. (Plan §5.3, §8.3.)
