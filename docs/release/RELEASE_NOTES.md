# HCSUDA 10.0.0-rc.2 — release notes

HCSUDA `v10.0.0-rc.2` (HCS Unified Compute Runtime) builds atop `v10.0.0-rc.1` and `v9.5.0-rc.1` per the [V10 Release Masterplan](../v10/V10_MASTERPLAN.md).

**Honest external boundaries:** The Windows installers are **unsigned** (no OV/EV Authenticode
certificate configured; verified via SHA-256). Hardware QA is verified on **AMD Ryzen 7 7735HS +
AMD Radeon 680M (Vulkan 1.4.315)** and CPU-only profiles; physical Intel/NVIDIA GPUs and a
disposable Clean-VM have not been tested locally (`docs/release/EXTERNAL_BLOCKERS.md`).

**Release artifacts (`v10.0.0-rc.2`):**
* `HCSUDA-v10.0.0-Setup-x64-Vulkan.exe` (and `HCSUDA-Setup-x64.exe`), unsigned, 2,933,760 bytes, SHA-256 `bcc106c59bad0f3e5b231263fe965779c3d87de1dd7f7b3d10f412821f2b410f`
* `HCSUDA-v10.0.0-Setup-x64-CPU.exe`, unsigned, 2,254,336 bytes, SHA-256 `1c6955ff4fa2f63be13bf2422072ed8b7bfa51328da17960b5a1ca0e3ffb7cfd`
* `hcsuda-10.0.0rc2-py3-none-any.whl`, pure-Python fallback, 3,394 bytes, SHA-256 `4544a238c534d6f60aa2aa5004d66f14a97f7651f9f1ac70a008d72bd1c6a127`
* `SHWTY-Mobile-v10.0.0.apk`, headless Android SDK 35 debug-signed APK, 20,890 bytes, SHA-256 `28d0ef0cb1996a347e6f09a8bfcf0d735ba4be3417a75918f9b22f8f4ebffc50`
* **Cloud artifact:** <https://hcsuda-webgpu-demo.vercel.app> (standalone WebGPU/WASM demo — **not** the native runtime).

## What is new in `v10.0.0-rc.2`

* **Mobile Vision -> Local `SmolVLM2` -> Studio Agent SSE Wiring:** `POST /api/v1/mobile/vision` accepts bounded PNG/JPEG frames in process memory (`<= 65536` bytes), supports optional local `SmolVLM2-500M` (`llama-mtmd-cli` `-lv 0 --no-log-timestamps`) via an RAII-cleaned temporary image (`"analyze":true`), and feeds pinned mobile context + VLM summary into `POST /api/v1/agent/stream` (`"include_mobile_frame":true` and Studio `#pinMobile` + `#mobileVisionBadge`).
* **Mobile `390x844` Viewport Reflow & Studio UI:** Verified `scrollWidth == innerWidth == 390` via CDP `Emulation.setDeviceMetricsOverride` (`tests/ui/check_e2e_workflows.py`, `10` E2E workflows) with responsive CSS canvas/pre sizing (`docs/screenshots/v10/studio-mobile-390x844.png` and refreshed 9-tab `1280x800` screenshots).
* **Abrupt Crash Recovery & Fail-Closed Pipeline Scripts (Duo Tasks R1/R2):** Added `tests/reliability/check_crash_recovery.py` verifying abrupt `TerminateProcess` recovery, corrupt `.tmp` settings isolation, and 0 orphans (`CRASH_RECOVERY_PASS`); fixed stale paths and silent fallback in `scripts/hcs_vlm_sorter.py` (`--use-vlm` fails closed) and `scripts/hcs_sdturbo_distill.py` (`5/5` in `tests/scripts/test_pipeline_scripts.py`).
* **Real-ESRGAN 4x ONNX Upscaling & Push-to-Talk Voice (from `v10.0.0-rc.1`):** `scripts/hcs_upscale_onnx.py` + `hcsinfer upscale` (`512x512 -> 2048x2048` on `real_esrgan_x4.onnx`), `POST /api/v1/mobile/voice` (**34 OpenAPI paths** covered live `34/34`), UDP discovery, and `SHWTY-Mobile-v10.0.0.apk`.
* **Full 6-Preset Sweep (`10.0.0-rc.2`):** `windows-tests` **247/250** (`7/7` CTest), `windows-validation` **247/250** (`7/7`), `windows-release` (`7/7`), `windows-analyze` **247/250** (`7/7`), `windows-cpu-only` **216/245** (`7/7`), `linux-cpu` **219/245** (`2/2`), plus REST/UDP/MCP/Python/APK/dual-installer verification.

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
