# HCSUDA 8.0.0 — release notes

HCSUDA `v8.0.0` (HCS Unified Compute Runtime) adds **Karpathy-style from-scratch training** for both **Dense** and **Mixture-of-Experts (MoE)** LLMs (`hcsuda train-scratch --arch dense|moe` and `scripts/hcs_train_suite.py`), a **from-random-noise Image Generator** trained on locally generated Flux teacher images, a strict **Before-vs-After Benchmark Gate** (`scripts/eval_v8_models.py`) promoting verified compact `Q8_0` checkpoints into `models/trained/`, **unified `sd-cli` routing** (`-m` for single-file checkpoints like `sd_turbo-f16-q8_0.gguf` vs. `--diffusion-model` for split DiT/Flux), and a **100% pure-English `README.md`** with Mermaid diagrams and `v8.0.0` Radeon 680M benchmarks.

**Honest external boundaries:** The Windows installer is **unsigned** (no OV/EV Authenticode
certificate configured; verified via SHA-256). Hardware QA is verified on **AMD Ryzen 7 7735HS +
AMD Radeon 680M (Vulkan 1.4.315)** and CPU-only profiles; physical Intel/NVIDIA GPUs and a
disposable Clean-VM have not been tested locally (`docs/release/EXTERNAL_BLOCKERS.md`).

**Local installer artifact:** `artifacts/HCSUDA-Setup-x64.exe` (checksum in `artifacts/HCSUDA-Setup-x64.exe.sha256`), unsigned, SHA-256
`cc4a320775a20cd2f30cb1effa7f95daad9a1a3f95c95e7619475d3b1d7b4a87`, 2,677,760 bytes.
**Python wheel artifact:** `hcsuda-8.0.0-py3-none-any.whl`, 3,218 bytes.
**Cloud artifact:** <https://hcsuda-webgpu-demo.vercel.app> (standalone WebGPU/WASM demo — **not** the native runtime).

## What is new in `v8.0.0`

* **From-Scratch Dense & MoE Training + Flux-Distilled Image Generator:**
  * `hcsuda train-scratch --arch moe --experts 4 --top-k 2 --data logs/hcsuda_agent_dataset.jsonl` (`0.029115 -> 0.029114` on Radeon 680M Vulkan).
  * `scripts/hcs_train_suite.py`: Dense (`5.7144 -> 2.5889` loss, `29.41%` acc), MoE (`5.6972 -> 2.3282` loss, `32.55%` acc), Image-Gen (`0.114538 -> 0.004579` MSE, `9.41 -> 23.39` dB PSNR).
  * `scripts/eval_v8_models.py`: Before/After gate promoted `models/trained/hcsuda-dense-scratch-q8.bin` (496 KB) and `models/trained/hcsuda-moe-scratch-q8.bin` (430 KB).
* **Unified Diffusion Routing (`sd-cli`):** Fixed `-m` vs `--diffusion-model` selection so single-file checkpoints (`sd_turbo-f16-q8_0.gguf`) render cleanly on Radeon 680M Vulkan (`docs/screenshots/v8-sdturbo.png`).
* **Pure-English `README.md` & `v8.0.0` Baselines:** Rewritten from scratch with Mermaid architecture/pipeline graphs and fresh `radeon680m-2026-12-01-v8.json` / `ryzen7735hs-cpu-2026-12-01-v8.json` benchmarks.

## Previous `v7.0.0` highlights (included)

* **`hcscoder` CLI & Hardware Auto-Detect Installer:** `hcscoder.exe` (`-p` one-shot or interactive
  REPL with `/help`, `/status`, `/model`) auto-starts `hcsbridge-rest.exe`, discovers local GGUF
  models, and executes multi-turn tool calls. `install.ps1` auto-detects GPUs, Vulkan loader, and
  `hcsdoctor --json`, writes `%LOCALAPPDATA%\HCSUDA\hardware-profile.json`, installs all 10 binaries,
  and creates Start Menu shortcuts for **HCSUDA Studio**, **HCSUDA Coder**, and **HCSUDA Doctor**.
* **QLoRA 4-bit / PEFT LoRA Training & Synthetic Agentic Dataset:**
  * Native `hcsuda qlora-train` (`Q4_0` base + LoRA on Radeon 680M Vulkan: `86.82 ms`, `25` steps).
  * `scripts/generate_agent_dataset.py` (`240` ChatML tool-calling + negative examples) &
    `scripts/train_agent_qlora.py` (`initial_loss: 3.351954 -> final_loss: 2.89292` in 30 steps).
* **Built-in VLM & Local TTS/STT:**
  * `hcsuda vlm` (`SmolVLM-256M-Instruct-Q8_0.gguf` + `mmproj` on `flux-generated.png`: `11.83 s`).
  * `hcsuda tts` (`de_DE-thorsten-medium.onnx` via `piper` + `onnxruntime`: `2.91 s`, `111,660` bytes WAV).
* **ImageStudio 1:1 Size Preservation & Edit Tools:**
  * `readImageDimensions()` preserves exact input PNG/BMP width & height on `--init-img` edits.
  * Added `cropImage`, `resizeImage`, `rotateImage90`, `flipImage`, `applyGrayscale`, `applySharpen`.
* **V7 Studio UI, REST & MCP:**
  * `/api/v1/hardware/profile`, `/api/v1/studio/image-edit`, `/api/v1/qlora/train`, plus 12 MCP
    tools (`hcsuda_vlm_capabilities`, `hcsuda_qlora_status`).

## Evidence (measured 2026-12-01 on `7.0.0`)

* `windows-tests` (Radeon 680M Vulkan): **222/222** HCS tests passed (2 symlink skips), `ctest` 2/2.
* `windows-cpu-only`, `windows-validation`, `windows-release`, `windows-analyze`: verified.
* Python & MCP tests: `test_rest_framing.py`, `test_stdio.py`, `test_sdk.py` (`12` tools, `sdk=1.27.2`),
  `test_hcsuda_py.py` (`7.0.0`): PASS.
* Installer gates: `ARTIFACT_PASS`, `INSTALLER_TEST_PASS`, `UPGRADE_TEST_PASS`,
  `CROSS_VERSION_UPGRADE_PASS` (`v6.0.0 -> v7.0.0`).

*Made with love by HCSMedia & timfromhcs.*
