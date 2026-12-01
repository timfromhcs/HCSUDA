# HCSUDA — V8 Stable Masterplan (`v8.0.0`)

> **Project:** `timfromhcs/HCSUDA` (`v8.0.0`)  
> **Brand:** *Made with love by HCSMedia & timfromhcs*  
> **Reference Hardware:** AMD Ryzen 7 7735HS (8C/16T, AVX2/FMA) + AMD Radeon 680M (RDNA 2, UMA, Vulkan 1.4.315), Windows 11 Pro 10.0.26200.

---

## 1. V8 Goals & Hard Gates

1. **Karpathy-Style Training From Scratch (Random Init + Custom JSON/JSONL Data):**
   - **Dense LLM (`dense`)** and **Mixture-of-Experts LLM (`moe`)** trained from random initialization on custom or synthetically generated JSON/JSONL datasets (both native Vulkan/CPU `hcsuda train-scratch --arch dense|moe` and PyTorch Transformer/MoE `scripts/hcs_train_suite.py`).
   - **Image Generator From Scratch (`image-gen`):** Trains a custom generator from random noise using real **Flux-generated images** (`docs/screenshots/flux-generated.png`, `flux-edited.png`) as teacher/target data, saving a real generated proof image.
2. **Synthetic Fine-Tuning + Benchmark-Gated Quantized Inclusion:**
   - Synthesize structured agentic tool-calling & coding JSONL data (`scripts/generate_agent_dataset.py`).
   - Train and evaluate **Before vs. After** on tool-calling accuracy and loss.
   - Export quantized (`Q4_0`/`Q8_0`) weights **only if** the trained model measurably outperforms the baseline (`after > before`), keeping repo weights compact and verified.
3. **Image & Video Generation Fixes (`sd-cli`):**
   - Fix `buildImageArguments` so single-file checkpoints (`sd_turbo-f16-q8_0.gguf`, `sd15-q8_0.gguf`) use `-m` when no separate `--llm`/`--vae` is provided, while Flux/Z-Image continue using `--diffusion-model` + `.components.json`.
   - Verify local `hcsuda image` generation & 1:1 editing with zero errors.
4. **Complete Pure-English `README.md` Overhaul:**
   - Written 100% in clear, consistent English (no mixed German/English) with Mermaid architecture & pipeline diagrams, clear tables, measured `v8.0.0` benchmarks, and real proof images.
5. **V8.0.0 Release & Green Cloud CI:**
   - Universal Windows x64 installer (`HCSUDA-Setup-x64.exe` with Vulkan + CPU AVX2 backends + `hcscoder` + hardware auto-detect) + Python wheel (`hcsuda-8.0.0-py3-none-any.whl`).
   - All 5 CMake presets, Python/API/MCP/Installer tests, and Cloud CI (`9/9` CI + `3/3` Wheels) green before tagging `v8.0.0`.

---

*Made with love by HCSMedia & timfromhcs.*
