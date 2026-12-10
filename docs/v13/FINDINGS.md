# v13 FINDINGS — research and decisions

See `MASTERPLAN_V13.md` §1 for full citations.

- R1: Qwen-Image-2.1 LoRA needs ~20 GiB (caption encoding peak 17.6 GiB) → NOT on P4 8 GiB without owner-provided bigger GPU. Distilled models are not training bases. LoRA must be fused before ONNX export for mobile; no runtime hot-swap on ORT Mobile/CoreML/MediaPipe.
- R1: ComfyUI-GGUF-Next 0.2 — `mmap_policy`, `dequant_dtype`, `lora_mode`, `GGUF Inspect`, bit-exact to 0.1.3; quantised LoRA loses detail without `precise_dequant`. Converter manifest must carry these fields.
- R2: Mobile agentic pattern (Aether/Locus/ForgeMind/DroidAgent/HMXHARNESS): Kotlin Compose, chat+code tabs, tool cards with approval, goal/resume, Termux/Shizuku shell, watchable browser, MCP stdio+HTTP, skills, encrypted keystore, Allow/Ask/Deny per tool. No bundled telemetry.
- R2: pocket-agent — on-device GGUF catalogue with fit rating, resumable downloads, HF search → consent-gated download.
- R3: Studio desktop — opencode IconName typed icon set, Kilo Tauri/WebView2 + NSIS/MSI + deep-link + tray + signed auto-update; design references: one accent, dense native feel, 4px grid, currentColor icons, tabular nums, reduced motion.
- Decision: no abliterated models, no model download/training without visible owner consent, SignPath prepared but production signing owner-gated.
