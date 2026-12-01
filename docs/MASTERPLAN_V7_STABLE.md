# HCSUDA — V7 Stable Masterplan & Engineering Contract

> **Project:** `timfromhcs/HCSUDA` (`v7.0.0`)  
> **Brand line:** *Made with love by HCSMedia & timfromhcs*  
> **Reference Hardware:** AMD Ryzen 7 7735HS (8C/16T, AVX2/FMA) + AMD Radeon 680M (RDNA 2, UMA, Vulkan 1.4.315), Windows 11 Pro 10.0.26200, 32 GB RAM.  
> **Rule:** Every capability must be implemented, built, tested, benchmarked, screenshotted, and truthfully classified before release. External owner gates (A1 OV/EV code signing, A2 disposable Clean-VM, A3 physical Intel/NVIDIA GPUs) are never fabricated.

---

## 0. Research Findings & Open Questions Resolved (3 Web Rounds + Repo Audit)

1. **VLM (`llama-mtmd-cli`):** `D:\HCSScratch\bin-llama-vk\llama-mtmd-cli.exe` is present locally and uses `-m <model.gguf> --mmproj <mmproj.gguf> --image <path> -p <prompt> -ngl 99 -c 4096`. Local `models\SmolVLM-256M-Instruct-Q8_0.gguf` + `mmproj-SmolVLM-256M-Instruct-Q8_0.gguf` are ready for immediate Vulkan/CPU VLM verification.
2. **Train / QLoRA / LoRA Merge / Quantize:**
   - Upstream `llama-finetune.exe` (b12128) asserts on small-context GGUF graphs (`GGML_ASSERT(cgraph->n_nodes < cgraph->size)`). Therefore, HCSUDA V7 provides:
     - Native Vulkan/CPU **QLoRA & LoRA trainer** (`hcsuda train` / `hcsuda qlora-train`) with 4-bit block quantization (`Q4_0`) + F32 LoRA adapters.
     - Python `torch` + `transformers` + `peft` QLoRA/LoRA fine-tuning pipeline (`scripts/train_agent_qlora.py`) for >=4B synthetic agentic tool-calling datasets, plus atomic `hcsuda lora-merge` (F32 GGUF delta merge) and `hcsuda quantize` (`llama-quantize.exe`).
3. **Local STT & TTS (Live Voice/Mic Chat):**
   - `piper` + `onnxruntime` are installed in Python alongside `D:\HCSModels\tts\de_DE-thorsten-medium.onnx` (and `kokoro` ONNX).
   - Browser `AudioContext` captures 16 kHz mono PCM WAV and posts to `/api/v1/voice/stt` & `/api/v1/voice/tts` for live voice chat with the Agent.
4. **Flux 1:1 Input Size Preservation & Image Edit Tools:**
   - When `--init-img` is supplied without explicit `--width`/`--height`, `hcsuda image` reads the BMP/PNG header dimensions and preserves the exact `1:1` input resolution (or 16px-aligned match when `--auto-fit` is requested).
   - `ImageStudio` (`src/inference/image_studio/`) gains `crop`, `resize`, `rotate`, `flip`, `grayscale`, `sharpen`, and `upscale2xAndGrade`, exposed via CLI, REST (`/api/v1/studio/image-edit`), and Agent tools (`hcs_image_generate`, `hcs_image_edit`).
5. **`hcscoder` CLI (Claude Code-style Local Agentic CLI):**
   - `tools/hcscoder/main.cpp` (`hcscoder.exe`) launches/connects to the local REST/MCP backend, runs an interactive terminal REPL or `-p "<prompt>"` one-shot mode, supports slash commands (`/help`, `/status`, `/model`, `/vlm`, `/image`, `/voice`, `/exit`), and executes multi-turn tool calls locally.
6. **Installer Hardware Auto-Detect:**
   - `installer/install.ps1` probes CPU AVX2 (`IsProcessorFeaturePresent(13)`), GPU via `Win32_VideoController`, Vulkan loader/ICD presence, and `hcsdoctor --json`, writes `%LOCALAPPDATA%\HCSUDA\hardware-profile.json`, installs all 10 binaries (including `hcscoder.exe`), and creates Start Menu shortcuts for **HCSUDA Studio**, **HCSUDA Coder**, and **HCSUDA Doctor**.

---

## 1. Truthful Support Taxonomy

| Capability | Target Status in `v7.0.0` | Verification Gate |
|---|---|---|
| Core C ABI v1, 25 Kernels, Vulkan + CPU AVX2 | **Native / Stable** | `windows-tests` + `windows-cpu-only` + `windows-validation` |
| `ImageStudio` 1:1 Edit & Transform Engine | **Native / Stable** | `test_image_studio.cpp` + real proof PNG/BMP |
| `HddRamStreamBuffer` & Model Vault | **Native / Stable** | `test_model_vault.cpp` + `verify_model_manifest.py` |
| REST API, MCP (12 tools), V7 Studio UI | **Native / Stable** | `test_rest_framing.py`, `test_stdio.py`, `test_sdk.py`, `capture_ui.ps1` |
| `hcscoder` CLI & Hardware Auto-Detect Installer | **Native / Stable** | `hcscoder -p` smoke + `test_installer.ps1` + `test_cross_version_upgrade.ps1` |
| VLM (`llama-mtmd-cli`), TTS (`piper`), STT, Flux/Wan, QLoRA 4B | **Experimental (Verified on Profile)** | Real local runs on Radeon 680M / Ryzen 7 7735HS recorded |
| NVIDIA CUBIN / SASS Execution | **Unsupported** | Explicitly rejected; no driver replacement |

---

## 2. Self-Healing Build → Test → Fix → Benchmark → Proof → Write Loops

Every wave MUST pass this loop before advancing:
1. **Implement** the smallest vertical slice.
2. **Build** (`cmake --build --preset windows-tests --parallel`). Fix any `/W4` warnings or link errors immediately.
3. **Test** (`ctest --preset windows-tests`, Python API/MCP/SDK/Inference tests, contract gates). If a test fails, fix root cause and add regression coverage.
4. **Benchmark & Proof** (real hardware measurement with warm-up/reps; real generated/edited image, VLM, TTS, and UI screenshot).
5. **Write** durable state (`TEST_MATRIX.md`, `AGENT_STATUS.md`, `RELEASE_NOTES.md`, `README.md`).

---

## 3. V7 Delivery Waves & Hard Release Gates

- **Wave 1:** `qlora-train` + `vlm` + `ImageStudio` 1:1 input size & edit ops (`crop`, `resize`, `rotate`, `flip`, `grayscale`, `sharpen`) + Agent tools (`hcs_vlm_describe`, `hcs_image_generate`, `hcs_image_edit`).
- **Wave 2:** `hcscoder.exe` interactive + `-p` Claude Code-style CLI with auto-backend/MCP startup.
- **Wave 3:** V7 Studio UI/UX + REST endpoints (`/api/v1/voice/tts`, `/api/v1/studio/image-edit`, `/api/v1/vlm/describe`, `/api/v1/agent/run`, `/api/v1/hardware/profile`) + 12 MCP tools.
- **Wave 4:** Synthetic agentic tool-calling dataset (`scripts/generate_agent_dataset.py`) + >=4B QLoRA/LoRA training & evaluation run (`scripts/train_agent_qlora.py`).
- **Wave 5:** Windows Installer hardware auto-detect (`installer/install.ps1`) + `hcscoder.exe` + Start Menu shortcuts + cross-version upgrade test (`v6.0.0 -> v7.0.0`).
- **Wave 6:** Version `7.0.0` bump, full 5-preset CMake matrix, benchmarks, proof screenshots, `README.md` overhaul, push `main`, green Cloud CI & Wheels, publish `v7.0.0` GitHub Release.

---

*Made with love by HCSMedia & timfromhcs.*
