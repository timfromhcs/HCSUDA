# HCSUDA Masterplan — `v6.0.0` Stable

> **Date:** 2026-12-01  
> **Target:** `v6.0.0` stable release — full local AI Studio (Flux, LLM Train/Finetune/Quantize/LoRA-Merge, Wan 2.2, Local Tool-Calling Agents), unified `hcsuda` CLI + Windows Installer (`HCSUDA-Setup-x64.exe`), upgraded Studio UI/UX, expanded REST/MCP v1, Python wheels, proof screenshots, benchmarks, green Cloud CI, and updated `README.md`.  
> **Reference Hardware:** AMD Ryzen 7 7735HS (8C/16T) + AMD Radeon 680M (RDNA 2, UMA, Vulkan 1.4.315), Windows 11 Pro 10.0.26200.

---

## 1. Open Questions Resolved (Repo + Web Research)

1. **Windows Installer Gap:** `CMakeLists.txt` staged `hcsinfer.exe` and `hcsgguf.exe`, but `installer/install.ps1` omitted them from `$items` and only created a Start Menu shortcut for `hcsdoctor.exe`. In V6, `install.ps1` & `uninstall.ps1` install **all** tools (`hcsuda.exe` unified CLI, `hcsinfer.exe`, `hcsgguf.exe`, `hcsdoctor.exe`, `hcsbench.exe`, `hcscc.exe`, `hcsport.exe`, `hcsbridge-rest.exe`, `hcsbridge-mcp.exe`) plus a **HCSUDA Studio** Start Menu shortcut.
2. **FLUX / Z-Image / SD-Turbo Architecture:** `sd-cli.exe` (`stable-diffusion.cpp 3be2378`) supports `--diffusion-model`, `--llm`, `--vae`, `--lora-model-dir`, `--lora-apply-mode`, `--offload-to-cpu`, `--vae-tiling`, `--diffusion-fa`, `-i/--init-img`, `--strength`, `--upscale-model`, and `-M vid_gen` for Wan 2.1/2.2. Using `.components.json` auto-discovery (`flux-3-image-klein-UD-Q4_K_XL.components.json`) prevents mismatched text-encoder dimensions (like the `Qwen3-1.7B` vs `Qwen3-4B` GGML assert observed during V6 research).
3. **LLM Train / Finetune / Quantize / LoRA-Merge:** `llama-quantize.exe`, `llama-finetune.exe`, and `llama-cli.exe` are present in `D:\HCSScratch\bin-llama-vk`, alongside native `hcsinfer train`, `train-scratch`, `autoresearch`, `quantize`, and `stream-quant`. We add `hcsinfer finetune` and `hcsinfer lora-merge` (native GGUF/LoRA F32 adapter merge + external `llama-finetune` support) and expose all of them via `hcsuda` CLI, REST, and UI.
4. **Wan 2.2 Video Pipeline:** `hcsinfer video` supports Wan 2.1/2.2 (`--diffusion-model`, `--t5xxl`/`--llm`, `--vae`, `--vae-on-cpu`, `--offload-to-cpu`, `--frames`, `--width`, `--height`), with UMA memory-budget validation and bounded frame limits.
5. **Local Self-Trained Agents with Tool Calls:** `hcsinfer agent` + REST `/v1/agents/run` + UI Agent Studio execute a bounded multi-turn tool-calling loop using a local GGUF model (with optional LoRA adapter, e.g. `qwen25-coder-hcsuda-lora` / self-trained LoRA) calling HCSUDA's safe local tools (`hcs_status`, `hcs_devices`, `hcs_memory_budget`, `hcs_list_models`, `hcs_inspect_gguf`, `hcs_translate_cuda`, `hcs_image_autofit`).

---

## 2. V6 Delivery Waves

### Wave 1 — Unified `hcsuda` CLI + Flux, LLM Finetune/Quant/Merge, Wan 2.2
- [ ] Add `hcsuda` unified CLI wrapper (`tools/hcsuda/main.cpp` or `hcsinfer` + `hcsuda.exe` dispatcher) so every workflow (`doctor`, `bench`, `llm`, `image`, `edit`, `upscale`, `video`, `train`, `finetune`, `quantize`, `lora-merge`, `agent`, `port`, `gguf`, `studio`) works under one clean entry point.
- [ ] Enhance `hcsinfer` (`src/inference/runtime/` + `tools/hcsinfer/main.cpp`):
  - **Flux / Image:** Auto-discover `.components.json` (`llm`, `vae`, `params_backend`), support `--model` / `--diffusion-model`, `--lora-dir`, `--lora`, `--init-img`, `--strength`, `--upscale`, `--offload-to-cpu`, `--vae-tiling`, `--diffusion-fa`.
  - **LLM Finetune & LoRA Merge:** Add `finetune` (invokes `llama-finetune` or native LoRA training with dataset file + `--lora-out`) and `lora-merge` (merges compatible LoRA/delta weights into a target GGUF/checkpoint cleanly and atomically, with unit tests).
  - **Wan 2.2 Video:** Enhance `buildVideoCommand` / `validateVideoRequest` with Wan 2.2 `--llm` / `--t5xxl` / `--vae-format wan` / `--vae-on-cpu` / `--offload-to-cpu` and UMA budget guard.

### Wave 2 — Local Tool-Calling Agents (Self-Trained LoRA + Safe Tools)
- [ ] Implement `runAgentLoop()` in `src/inference/runtime/` and `hcsinfer agent --model <gguf> [--lora <path>] --prompt <task> [--max-turns 4]`:
  - Uses structured JSON tool-call protocol (`<tool_call>{"name": "...", "args": {...}}</tool_call>`).
  - Executes only safe, read-only/compute HCSUDA tools (`hcs_status`, `hcs_devices`, `hcs_memory_budget`, `hcs_list_models`, `hcs_inspect_gguf`, `hcs_image_autofit`, `hcs_translate_cuda`).
  - Returns full trace JSON (turns, tool calls, tool results, final answer, backend, elapsed_ms).

### Wave 3 — Upgraded UI/UX, Expanded REST API & MCP, Complete Windows Installer
- [ ] **REST API (`src/api/rest/rest_server.cpp` + `docs/api/openapi.json`):**
  - Add `/v1/models/discover` (scans configured model vault + local GGUF/diffusion/LoRA files safely).
  - Add `/v1/studio/image-autofit`, `/v1/studio/lora-merge`, `/v1/agents/run`, `/v1/infer/probe` (all authenticated via bearer token + Origin check + bounded payload).
- [ ] **UI/UX Overhaul (`src/api/rest/rest_server.cpp` Control Center):**
  - Modern OLED-dark studio with sidebar/tabs: **Dashboard**, **Devices & UMA**, **Model Vault**, **LLM & Finetune/Quant/Merge**, **Flux Image Studio**, **Wan 2.2 Video**, **Tool-Calling Agent**, **CUDA Migration**, **API & MCP**.
  - Live interactive controls wired to real REST endpoints, no dead buttons.
- [ ] **MCP (`src/api/mcp/mcp_server.cpp`):**
  - Expand safe read-only/compute tools (`hcs_list_models`, `hcs_image_autofit`, `hcs_translate_cuda`, `hcs_probe_backends`) with unit + Python conformance tests.
- [ ] **Windows Installer (`CMakeLists.txt`, `installer/install.ps1`, `installer/uninstall.ps1`):**
  - Include `hcsuda.exe`, `hcsinfer.exe`, `hcsgguf.exe`, `hcsdoctor.exe`, `hcsbench.exe`, `hcscc.exe`, `hcsport.exe`, `hcsbridge-rest.exe`, `hcsbridge-mcp.exe`.
  - Add Start Menu shortcuts for **HCSUDA Studio** and **HCSUDA Doctor**.

### Wave 4 — Version `6.0.0`, Real Tests, Benchmarks & Proof Screenshots
- [ ] Bump version to `6.0.0` across CMake, C ABI header, Python package, SBOM, and docs.
- [ ] Run real local Flux/SD-Turbo image generation + ImageStudio edit/upscale, real LLM inference + quantize + train + LoRA merge, real local Agent tool-call run, and `hcsbench --reps 25 --warmup 5`.
- [ ] Capture proof screenshots:
  - `docs/screenshots/ui-dashboard.png` (new V6 Studio UI)
  - `docs/screenshots/flux-generated.png` (locally generated image)
  - `docs/screenshots/studio-upscale-2x.png` (locally edited/upscaled image)
- [ ] Pass all CMake presets (`windows-tests`, `windows-cpu-only`, `windows-validation`, `windows-release`, `windows-analyze`), Python wheel build, installer tests, and contract gates.

### Wave 5 — Push `main`, Green Cloud CI, Release `v6.0.0`, Final `README.md`
- [ ] Push `main`, verify 100% green Cloud CI (`ci.yml` + `wheels.yml`).
- [ ] Tag & publish GitHub Release `v6.0.0` with `HCSUDA-Setup-x64.exe`, `.sha256`, `hcsuda-6.0.0-py3-none-any.whl`, `sbom.json`.
- [ ] Update `README.md` to latest verified `v6.0.0` state with zero errors, re-verify `check-doc-consistency.ps1` + CI, and report to user.

---

*Made with love by HCSMedia & timfromhcs.*
