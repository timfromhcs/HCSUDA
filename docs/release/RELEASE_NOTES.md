# HCSUDA 7.0.0 — release notes

HCSUDA `v7.0.0` (HCS Unified Compute Runtime) introduces **`hcscoder`** (a Claude Code-style local
agentic CLI with automatic REST/MCP backend startup), **Hardware Auto-Detect** in the Windows
installer (`HCSUDA-Setup-x64.exe`), **4-bit/8-bit QLoRA training** (`hcsuda qlora-train` +
`scripts/train_agent_qlora.py` on a 240-example synthetic tool-calling dataset), **built-in VLM**
(`hcsuda vlm` via `llama-mtmd-cli` + `SmolVLM-256M`), **local Piper ONNX TTS** (`hcsuda tts` with
`de_DE-thorsten-medium.onnx`), **1:1 input image size preservation & 6 ImageStudio transforms**
(`crop`, `resize`, `rotate90`, `flip`, `grayscale`, `sharpen`), **V7 Studio UI** (live 16 kHz mic
capture, QLoRA runner, ImageStudio Transform Lab, MCP Explorer), and **12 MCP tools**.

**Honest external boundaries:** The Windows installer is **unsigned** (no OV/EV Authenticode
certificate configured; verified via SHA-256). Hardware QA is verified on **AMD Ryzen 7 7735HS +
AMD Radeon 680M (Vulkan 1.4.315)** and CPU-only profiles; physical Intel/NVIDIA GPUs and a
disposable Clean-VM have not been tested locally (`docs/release/EXTERNAL_BLOCKERS.md`).

**Local installer artifact:** `HCSUDA-Setup-x64.exe`, unsigned, SHA-256
`A3CE040F2DDF2192CED58EA78CE51257BFC668B468286ADC510898515D0D507A`, 7,952,896 bytes.
**Python wheel artifact:** `hcsuda-7.0.0-py3-none-any.whl`, SHA-256
`9792E02EDD76C6BAAD306EC243BA7707D44389B84DDBB0E5AA47DA1EB9F3E34E`, 3,218 bytes.
**Cloud artifact:** <https://hcsuda-webgpu-demo.vercel.app> (standalone WebGPU/WASM demo — **not** the native runtime).

## What is new in `v7.0.0`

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
