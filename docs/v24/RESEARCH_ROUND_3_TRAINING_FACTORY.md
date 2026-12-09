# Research Round 3 — Teacher/student training, 9B/35B feasibility, agentic model factory

Retrieved 2026-12-09.

| Source | Retrieved | Relevant finding | HCSUDA decision |
|---|---|---|---|
| Axolotl Qwen4 guide `https://docs.axolotl.ai/docs/models/qwen4.html` | 2026-12-09T14:13Z (re-fetched) | `qwen4_moe` 35B QLoRA ~1x96GB @ ~67 GiB w/offload, vision+text ~34 GiB; async GRPO needs 2-3 GPUs and ~80 GiB host RAM for vLLM+PLE; MTP not loaded by transformers; full bf16 ~106 GiB. | Confirms 35B is not reference-PC work. For the amended 9B `qwen35` path, exact framework support must be probed separately — do not transfer these numbers. |
| Axolotl method/memory guide + support matrix `https://docs.axolotl.ai/docs/choosing_method.html`, `https://docs.axolotl.ai/docs/support-matrix.html` (from plan) | 2026-12-09 (plan) | GGUF/K-quants treated as deployment/export-only; adapter-only fine-tuning recommended under memory limits. | GGUF stays runtime/export; training uses high-precision source when supported. |
| Unsloth releases `https://github.com/unslothai/unsloth/releases` (from plan) | 2026-12-09 (plan) | GGUF LoRA workflows exist for selected models. | Framework-specific capability: must smoke-test exact Windows/Radeon + `qwen35` + quant before enabling. |
| Diffusers training overview + LoRA `https://huggingface.co/docs/diffusers/main/training/overview`, `https://huggingface.co/docs/diffusers/main/training/lora` (from plan) | 2026-12-09 (plan) | Separate image LoRA training pipeline with versioned scripts. | Image LoRA is its own ladder (I0-I4), not LLM SFT. |
| Selected GGUF card `https://huggingface.co/mradermacher/DeepSeek-V4-Pro-Qwen3.5-9B-UNCENSORED-heretic-GGUF/raw/main/README.md` | 2026-12-09T14:10Z (re-fetched) | `qwen3_5` tags, tool-use/function-calling, SFT/RL/GSPO, static quants, mmproj-Q8_0 and mmproj-f16 in same repo. | Primary teacher; tag-derived MTP claim still needs runtime verification. |
| Unsloth Qwen3.5-9B GGUF card `https://huggingface.co/unsloth/Qwen3.5-9B-GGUF` (search result) | 2026-12-09T14:10Z | `qwen35`, 32 layers hybrid Gated DeltaNet + gated attention, MTP trained with multi-steps, 262,144 native context, vision encoder. | Architecture to inspect in V24-011 DLM parity tests; do not assume Qwen4 MoE/PLE mapping applies. |

**V24 decision:** local PC = inference, dataset curation, small pilots, tests, possibly small-student LoRA when a real backend probe passes. Large 9B/35B continued training and diffusion distillation require explicitly approved external compute. Dataset intake is opt-in, redacted, deduplicated and group-split; teacher outputs are validated by independent oracles before becoming training targets. Preference/RL only after reward and execution environment are verified (G23/G24).
