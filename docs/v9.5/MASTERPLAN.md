# HCSUDA V9.5 SOTA Masterplan — Unified Compute, Live Shaders, SHWTY Mobile & Autonomous RSI

> **Baseline:** `v9.0.0-rc.1` (`feat/v9-hardening` @ `7c4e014`)<br>
> **Target Release:** `v9.5.0` (branch `feat/v9.5` -> PR / merge to `main` + GitHub Release)<br>
> **Primary Hardware Profile:** Windows 11 x64 — AMD Ryzen 7 7735HS (8C/16T, AVX2/FMA) + AMD Radeon 680M (RDNA 2, UMA, 20 GB RAM, Vulkan 1.4) + Portable Linux CPU + Android SDK 35 (`SHWTY Mobile`)<br>
> **Governing Integrity Rules:** Every claim, benchmark, screenshot, training loss, and release binary must be locally reproduced and backed by immutable artifacts under `artifacts/v9.5/`. Unsigned Windows EXEs and debug-signed APKs are disclosed truthfully alongside SHA-256 checksums (`AGENTS.md` §0.1).

The [current verification checkpoint](../v9/STATUS.md) records which parts of this roadmap have evidence and which are still open.

---

## 1. Architecture & Verified Capability Map for V9.5

| Pillar | SOTA Design & Concrete Implementation | Real Hardware / Toolchain Basis |
|---|---|---|
| **Live Animated Vulkan + CPU Compute Visuals** | Real-time SPIR-V Vulkan compute shaders + CPU AVX2 fallback generating animated neural field / tensor flow / raymarch particle buffers, streamed at interactive frame rates to a zero-flicker Studio GPU canvas with live FPS, bandwidth, dispatch-time, and token-throughput charts. | Existing `shaders/hksl/*.comp`, `src/backends/vulkan/`, `src/backends/cpu/`, `hcsbridge-rest` binary/JSON frame endpoint + Studio Canvas2D/WebGL2 renderer. |
| **Silicon-Valley SOTA Studio UI/UX + Zero-Knowledge Presets (`EN / DE / FR`)** | Crisp dark-glass cockpit (Linear / Cursor / Vercel aesthetic), responsive 320px–1920px, keyboard-accessible, instant **EN / DE / FR** switching, interactive onboarding presets ("Voice Assistant", "Fast SD-Turbo Image", "Agent IDE", "Shader Lab", "Train & RSI"), and 1-click auto-discovery of local models (`D:\HCSModels`, `D:\AI\models`, `%LOCALAPPDATA%\HCSUDA\Models`). | `src/api/rest/` UI + localized TTS (`Kokoro` EN, `Piper de_DE-thorsten-high`, `Piper fr_FR`), `whisper-cli` Vulkan STT, `sd-cli` Vulkan, `llama-server` Vulkan. |
| **Built-In Agent IDE, SSE Streaming, Context & Sequential Thinking + System-One JEV** | Workspace explorer, diff/code viewer, local command/test runner, real `text/event-stream` (`POST /api/v1/agent/stream`) emitting `<thought>` sequential reasoning, context-budget pinning, `<tool_call>` JSON execution (`hcs_*` + IDE file/test tools), and sub-2ms/fast System-1 triage/scoring via local `system-one-jev` integration (`/api/v1/jev/triage`). | `tools/hcscoder`, `src/api/rest/rest_server.cpp`, `src/api/mcp/mcp_server.cpp`, `system-one-jev` local model & MCP protocol. |
| **Visual Pipeline Canvas, SD-Turbo Prompter, VLM Quality Sorter & Distillation** | Interactive node workflow (`Prompt -> SD-Turbo Prompter -> SD-Turbo 1–4 Step Vulkan (CFG 1.0) -> VLM Quality Sorter -> Real-ESRGAN 4x`). **VLM Sorter** (`scripts/hcs_vlm_sorter.py`) filters blurry, corrupted, low-entropy, or off-prompt images using `SmolVLM2-500M` / `Qwen3VL-4B` + deterministic vision metrics before any training step. Dedicated **SD-Turbo Prompter LoRA** optimizes prompts per official ADD Turbo best practices (`steps=1..4`, `cfg=1.0`, descriptive medium/light/lens wording, zero negative-prompt bloat), plus a **PyTorch SD-Turbo Student Distillation** loop producing measured PSNR/SSIM/L1 improvements and sample renders. | `D:\LocalAIBACKEND\bin\sd\sd-cli.exe`, `D:\HCSModels\diffusion\turbo\sd_turbo-f16-q8_0.gguf`, `D:\HCSModels\vision\SmolVLM2-500M-Video-Instruct-Q8_0.gguf`, `D:\HCSModels\upscale\real_esrgan_x4.onnx`, `D:\HCSModels\train\venv`. |
| **Toggleable Train & RSI Tab: Long Pretrained LoRA Run, TIES/SLERP Merge & SHWTY Mobile Identity** | Interactive toggle **`Auto RSI Loop after Task`** (`auto_rsi_after_task`) in IDE & Train tabs: harvests solved/corrected trajectories, scores via System-1 JEV / held-out validator, runs bounded LoRA micro-updates, and promotes merges **only** on verified validation gain. Full **long multi-epoch synthetic SFT LoRA run**: tests 4B budget first; if full AdamW FP16/BF16 exceeds the host 20 GB RAM budget, cleanly falls back to `Qwen/Qwen2.5-1.5B-Instruct` or `Qwen/Qwen2.5-0.5B-Instruct` pretrained HF weights (`--gradient-checkpointing`, rank 16), trains specialized adapters (`shwty-mobile-agent` + `sdturbo-prompter`), compares Linear/SLERP/TIES merges, exports to GGUF (`llama-server` Vulkan ready), and benchmarks against base & `Qwen3-4B-Instruct-2507-Q4_K_M`. | `D:\HCSModels\train\venv` (`torch 2.15`, `transformers 5.23`, `peft 0.21`, `gguf`), `D:\AI\bin\llama-prism-vulkan\llama-server.exe`, `D:\AI\models\Qwen3-4B-Instruct-2507-Q4_K_M.gguf`. |
| **Android APK (`SHWTY Mobile`) on Same LAN** | Headless-built Android SDK 35 APK (`aapt2` + `javac` + `d8` + `zipalign` + `apksigner` — zero Android Studio/Gradle bloat, reproducible in CLI & CI). Connects to host REST `--lan` opt-in mode via UDP LAN discovery or QR/PIN bearer token: live Push-to-Talk Voice (Android audio -> host Whisper Vulkan STT -> SHWTY Agent SSE -> neural Kokoro/Piper reply), remote IDE/tool approval, live host screen/render preview, and phone screenshot/sensor capture back to desktop agent. | Android SDK `android-35` + `build-tools/35.0.1` + JDK 17 (`C:\Users\hcsme\AppData\Local\Android\Sdk`) + `hcsbridge-rest --lan`. |
| **Dual Windows Installers (`CPU` + `Vulkan`), Clean README & GitHub Cloud Release** | `HCSUDA-v9.5.0-Setup-x64-Vulkan.exe`, `HCSUDA-v9.5.0-Setup-x64-CPU.exe`, `SHWTY-Mobile-v9.5.0.apk`, Python wheel `hcsuda-9.5.0-py3-none-any.whl`, CycloneDX SBOM, SHA-256 digests, clean `README.md` (zero legacy V1–V8 counts), full screenshot gallery, merge to `main`, push, and GitHub Release `v9.5.0`. | Existing `HCSUDA-Setup-x64` native Win32 payload pipeline + `gh` CLI (`timfromhcs`) + GitHub Actions CI. |

---

## 2. Sequenced Wave Roadmap (`V9.5-001` .. `V9.5-015`)

### Wave 3 — Live Shaders, Silicon-Valley Studio UI/UX, EN/DE/FR, Agent IDE & Train/RSI Tab
- **`V9.5-001` — Version `9.5.0` Bump, Branch `feat/v9.5` & Modular Offline Studio Architecture**
  - Bump `CMakeLists.txt`, `include/hcsuda/hcsuda_version.h`, `python/pyproject.toml`, `python/hcsuda/__init__.py`, `docs/api/openapi.json`, and `scripts/check-doc-consistency.ps1` to `9.5.0`.
  - Clean modular UI generation script (`scripts/build_studio_assets.py` -> generated header included by `src/api/rest/ui_page.cpp`) so rich HTML/CSS/JS modules stay clean, maintainable, lintable, and embedded into `hcsbridge-rest.exe` with zero external CDN runtime dependency.
- **`V9.5-002` — Live Animated Vulkan & CPU Shader Compute Engine + Telemetry Stream**
  - Add real compute animation workloads in `src/backends/cpu/` + `shaders/hksl/` / `src/backends/vulkan/` (`plasma_field` / `tensor_wave` / `mandelbrot_orbit`), exposed via `POST /api/v1/visuals/frame` and `hcsbench --visuals`.
  - Render 60 fps-capable interactive WebGL2/Canvas2D + live backend compute telemetry in Studio (switching live between **Vulkan 680M** and **CPU AVX2**, displaying real frame latency ms, GB/s estimate, workgroup topology).
- **`V9.5-003` — SOTA Silicon-Valley UI/UX + Instant `EN / DE / FR` i18n + Auto-Model Onboarding**
  - Full Silicon-Valley dark-glass Studio redesign: Top command bar, Zero-Knowledge Preset cards, responsive grid (`320px`–`1920px`), `EN / DE / FR` switcher, French Piper TTS (`fr_FR`) model pull alongside `en_US`/`de_DE` Kokoro & Piper voices, and 1-click local model vault scanner (`D:\HCSModels`, `D:\AI\models`, `%LOCALAPPDATA%\HCSUDA\Models`).
- **`V9.5-004` — Built-In Agent IDE Tab + SSE Streaming (`/api/v1/agent/stream`) + Context + Sequential Thinking + System-One JEV**
  - Interactive IDE tab inside Studio: workspace tree, file viewer/diff preview, bounded test/tool runner, context pill manager (attach files/images/device telemetry), collapsible **Sequential Thinking** reasoning chain, live SSE token & tool-call streaming, and local **System-One JEV** triage/scoring badge (`/api/v1/jev/triage`).
- **`V9.5-005` — Visual Node Pipeline + Train & RSI Tab (Auto-RSI Toggle, VLM Sorter & LoRA Merge Controls)**
  - Interactive Visual Workflow Studio tab (`Prompt -> SD-Turbo Prompter -> SD-Turbo Vulkan -> VLM Sorter -> ESRGAN 4x`).
  - Train & RSI tab with toggleable **`Auto RSI Loop after Task`**, live dataset & training job status, VLM Sorter quality gate controls, LoRA trainer, Linear/TIES/SLERP model merge UI, and OpenAPI sync + Playwright E2E coverage across all new tabs & EN/DE/FR toggles.

### Wave 4 — Pretrained Synthetic Training Run, SHWTY Mobile Identity, VLM Sorter, SD-Turbo Distillation & Benchmarks
- **`V9.5-006` — Long Pretrained Synthetic LoRA Run (SHWTY Mobile Identity, Tool Use, SSE/Context, Sequential Thinking, JEV)**
  - Verify peak RAM of HF LoRA on `Qwen/Qwen2.5-3B-Instruct` vs `1.5B`/`0.5B` (and `llama-finetune.exe` Vulkan on `Qwen3-4B-Instruct-2507-Q4_K_M`); execute a multi-epoch curated synthetic training run with strict `80/10/10` record split covering SHWTY Mobile persona, `<tool_call>` schemas, SSE context continuity, `<thought>` sequential reasoning, System-One JEV routing, and EN/DE/FR instructions.
- **`V9.5-007` — VLM Quality Sorter + SD-Turbo Best-Practices Prompter LoRA + SD-Turbo Student Distillation**
  - Implement `scripts/hcs_vlm_sorter.py` using local `SmolVLM2-500M` / `Qwen3VL-4B` + deterministic blur/contrast/clip checks to sort image candidates into `accepted/` and `rejected/` with structured JSON rationales before training.
  - Train SD-Turbo Best-Practices Prompter LoRA (`steps=1..4`, `cfg_scale=1.0`, descriptive camera/light prompts) + generate synthetic teacher images with `sd_turbo-f16-q8_0.gguf`, filter via **VLM Sorter in the loop**, and run **SD-Turbo Student Distillation** (`scripts/hcs_sdturbo_distill.py`) saving distilled weights, loss curve, PSNR/SSIM metrics, and comparison grids.
- **`V9.5-008` — LoRA Weight Merge (Linear / SLERP / TIES-DARE) + GGUF Export + Runtime Auto-RSI Loop**
  - Implement real adapter merger (`scripts/hcs_lora_merge.py`) supporting Linear, SLERP, and TIES-style sign/magnitude pruning + GGUF conversion (`D:\AI\work\qvac-fabric\convert_lora_to_gguf.py` or `gguf` Python writer).
  - Connect **Auto RSI Loop** in `hcsbridge-rest` / `scripts/hcs_rsi_loop.py`: post-task trace harvest -> System-1 JEV quality check -> VLM/verifier filter -> bounded LoRA update -> validation gate promotion.
- **`V9.5-009` — Held-Out Use-Case Benchmarks (SHWTY Model vs Base vs Qwen3-4B Teacher + Vulkan/CPU + SD-Turbo)**
  - Deterministic held-out benchmark runner (`scripts/run_v95_benchmarks.py`) recording raw JSON in `artifacts/v9.5/benchmarks/`: Base vs SHWTY-LoRA-Merged vs `Qwen3-4B-Instruct-2507-Q4_K_M` (tool-call F1, identity adherence, SD-Turbo prompt score, JEV triage accuracy/ms, EN/DE/FR accuracy), plus Vulkan vs CPU compute shader throughput & SD-Turbo 1–4 step latencies.
- **`V9.5-010` — Multimodal Audio/Vision/IDE Stress & Security Hardening**
  - Verify full pipeline: Kokoro (`EN`) / Piper (`DE`/`FR`) TTS -> Whisper Vulkan STT -> SHWTY Agent SSE -> tool execution -> VLM Sorter -> SD-Turbo -> ESRGAN 4x, plus fail-closed bounds across all new endpoints.

### Wave 5 — Android `SHWTY Mobile` LAN APK, CPU+Vulkan Installers, Screenshots, Fresh README & GitHub Release
- **`V9.5-011` — Opt-In LAN Discovery, Pairing Auth & Mobile Telemetry/Screen Bridge**
  - Add `--lan` opt-in host binding in `hcsbridge-rest` with mandatory one-time pairing code + bearer token, UDP LAN discovery beacon, `/api/v1/mobile/status`, `/api/v1/mobile/screen` (live Studio frame/state), and `/api/v1/mobile/vision` (phone screenshot/camera frame context injection into desktop agent).
- **`V9.5-012` — Native Android APK (`android/shwty-mobile/` -> `SHWTY-Mobile-v9.5.0.apk`)**
  - Build Android SDK 35 APK headlessly (`aapt2` + `javac` + `d8` + `zipalign` + `apksigner`) with: LAN auto-discover + PIN/QR pairing, Push-to-Talk Voice (AudioRecord -> host Whisper STT -> neural audio playback), live SSE Agent Chat, tool-approval controls, and live desktop/mobile visual telemetry view. Output `artifacts/SHWTY-Mobile-v9.5.0.apk` + `.sha256`.
- **`V9.5-013` — Dual Windows Single-File Installers (`CPU` + `Vulkan`), Clean Wheel & Install Tests**
  - Produce & verify both `artifacts/HCSUDA-v9.5.0-Setup-x64-Vulkan.exe` and `artifacts/HCSUDA-v9.5.0-Setup-x64-CPU.exe` (plus `.sha256`), Python wheel `hcsuda-9.5.0-py3-none-any.whl`, and clean install/upgrade/uninstall regression tests.
- **`V9.5-014` — Full Screenshot Gallery Proof (`EN / DE / FR`, IDE, Shaders, Train/RSI, Visuals, Mobile) & Brand-New `README.md`**
  - Capture and visually inspect versioned screenshots across every tab, resolution, and language. Rewrite `README.md` cleanly for **HCSUDA V9.5 & SHWTY Mobile** — zero stale V1–V8 numbers or unverified claims, direct links to benchmarks, screenshots, installers, and APK.
- **`V9.5-015` — Full 6-Preset Sweep, Branch Merge to `main`, Git Push & GitHub Cloud Release (`v9.5.0`)**
  - Verify all 6 build/test presets + REST/MCP/UI/APK/installer/secret/doc gates, merge `feat/v9.5` -> `main`, push to `origin`, publish GitHub Release `v9.5.0` with Vulkan Installer EXE, CPU Installer EXE, Android APK, Python wheel, SBOM, and SHA-256 digests, and verify green CI on `main`.
