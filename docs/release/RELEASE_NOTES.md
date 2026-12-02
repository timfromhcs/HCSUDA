# HCSUDA 10.0.0-rc.1 — release notes

HCSUDA `v10.0.0-rc.1` (HCS Unified Compute Runtime) builds atop `v9.5.0-rc.1` per the [V10 Release Masterplan](../v10/V10_MASTERPLAN.md).

**Honest external boundaries:** The Windows installers are **unsigned** (no OV/EV Authenticode
certificate configured; verified via SHA-256). Hardware QA is verified on **AMD Ryzen 7 7735HS +
AMD Radeon 680M (Vulkan 1.4.315)** and CPU-only profiles; physical Intel/NVIDIA GPUs and a
disposable Clean-VM have not been tested locally (`docs/release/EXTERNAL_BLOCKERS.md`).

**Release artifacts (`v10.0.0-rc.1`):**
* `HCSUDA-v10.0.0-Setup-x64-Vulkan.exe` (and `HCSUDA-Setup-x64.exe`), unsigned, 2,912,768 bytes, SHA-256 `3adc23387ccbf76e5bde2ae1da2bf3e79e27f3f7790c0425d0544e88b5b05b9b`
* `HCSUDA-v10.0.0-Setup-x64-CPU.exe`, unsigned, 2,233,344 bytes, SHA-256 `e031be3815b3f3c5178f2e7b8a572368a68541fbdc5f394c028ce4477b1871ac`
* `hcsuda-10.0.0rc1-py3-none-any.whl`, pure-Python fallback, 3,395 bytes, SHA-256 `116e09c15b5ba50ad1529b1a5ed33385752b0b0603de9e58c02de79ab7b77940`
* `SHWTY-Mobile-v10.0.0.apk`, headless Android SDK 35 debug-signed APK, 20,890 bytes, SHA-256 `0c4927cf5a38953262ade5f1c806f527532e2b10fc088b8aac9a8242cadfb32a`
* **Cloud artifact:** <https://hcsuda-webgpu-demo.vercel.app> (standalone WebGPU/WASM demo — **not** the native runtime).

## What is new in `v10.0.0-rc.1`

* **Real-ESRGAN 4x ONNX Upscaling (`V9.5-F-007` resolved):** `scripts/hcs_upscale_onnx.py` + `hcsinfer upscale` / `hcsinfer image --upscale *.onnx` dispatch `.onnx` super-resolution models through `.venv` `onnxruntime` with tiled inference and fail-closed dimension checks (`512×512 → 2048×2048` verified with `real_esrgan_x4.onnx`; 7 unit tests in `tests/inference/test_upscale_onnx.py`).
* **SHWTY Mobile Push-to-Talk Voice & 64 KiB Vision Fix:** Added `POST /api/v1/mobile/voice` (`rest_server.cpp` + `openapi.json`, now **34 paths** covered live `34/34`), `RECORD_AUDIO` 16 kHz mono PCM16 WAV capture in `MainActivity.java` -> host `whisper-cli` STT -> SSE chat, and fixed `captureFrame()` to enforce `<= 65536` UTF-8 JSON bytes across a PNG/JPEG compression ladder.
* **Full 6-Preset Sweep (`10.0.0-rc.1`):** `windows-tests` **247/250** (`7/7` CTest), `windows-validation` **247/250** (`7/7`), `windows-release` (`7/7`), `windows-analyze` **247/250** (`7/7`), `windows-cpu-only` **216/245** (`7/7`), `linux-cpu` **219/245** (`2/2`), plus REST/UDP/MCP/Python/APK/dual-installer verification.

## Previous `v9.0.0-rc.1` & `v9.5.0-rc.1` highlights (included)

* **V9 Durable Engineering Ledger (`docs/v9/`):** `CLAIMS_LEDGER.md`, `BENCHMARK_PROTOCOL.md`, `COMPATIBILITY_MATRIX.md`, `UI_TEST_MATRIX.md`, `RELEASE_GATES.md`, and `STATUS.md`.
* **Phase 0–3 Hardening:** True 80/10/10 record-level split in `hcs_train_suite.py` / `eval_v8_models.py`, explicit `HCSQ8V1` custom INT8 labeling (not GGUF `Q8_0`), `"timing_mode":"wall_clock_submit_and_wait"` in `hcsbench`, Studio UI V7/H7 -> `HCSUDA Studio` cleanup, C ABI null/struct-size & 4-thread isolation tests, and warp-intrinsic/cuBLAS fail-closed translation tests (`226/228` tests, `windows-validation` zero errors).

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
