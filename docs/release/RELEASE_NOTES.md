# HCSUDA 6.0.0 — release notes

HCSUDA `v6.0.0` (HCS Unified Compute Runtime) delivers the unified `hcsuda` CLI, local Flux
image generation/editing (`flux-3-image-klein-UD-Q4_K_XL.gguf` via `.components.json` auto-discovery),
LLM `finetune` / `quantize` / atomic `lora-merge` / `inference`, Wan 2.2 video pipeline support,
a local tool-calling Agent (`hcsuda agent`), an upgraded V6 Studio web UI, expanded REST/MCP tools
(10 MCP tools), and a complete Windows user-mode installer (`HCSUDA-Setup-x64.exe` packaging all 9
native binaries + Start Menu shortcuts for **HCSUDA Studio** and **HCSUDA Doctor**).

**Honest external boundaries:** The Windows installer is **unsigned** (no OV/EV Authenticode
certificate configured; verified via SHA-256). Hardware QA is verified on **AMD Ryzen 7 7735HS +
AMD Radeon 680M (Vulkan 1.4.315)** and CPU-only profiles; physical Intel/NVIDIA GPUs and a
disposable Clean-VM have not been tested locally (`docs/release/EXTERNAL_BLOCKERS.md`).

**Local installer artifact:** `HCSUDA-Setup-x64.exe`, unsigned, SHA-256
`54186944D137DCAD9BA1CFC2429C50E2E5E184B91BB024F8A2C07FEBC96B8D76`, 7,952,896 bytes.
**Python wheel artifact:** `hcsuda-6.0.0-py3-none-any.whl`, SHA-256
`33656541D6339930E5703D0BE2F8D704A1D3E7EA50E6423C0DB3713727588BCA`, 3,219 bytes.
**Cloud artifact:** <https://hcsuda-webgpu-demo.vercel.app> (standalone WebGPU/WASM demo — **not** the native runtime).

## What is new in `v6.0.0`

* **Unified `hcsuda` CLI & Complete Windows Installer:** `hcsuda.exe` dispatches `doctor`, `bench`,
  `cc`, `port`, `gguf`, `studio`, `mcp`, `llm`, `image`, `video`, `stt`, `tts`, `train`,
  `train-scratch`, `autoresearch`, `finetune`, `quantize`, `lora-merge`, `stream-quant`,
  `image-studio`, `agent`, and `agent-bench`. All 9 binaries are installed by `HCSUDA-Setup-x64.exe`.
* **Local Flux & Image Editing:** `applyDiffusionComponents` auto-resolves `.components.json`
  (`--llm` + `--vae`), `--lora-dir`, `--lora-apply-mode`, `--upscale`, `--init-img`, `--strength`.
  Verified locally with `Flux.3 Image Klein` (`docs/screenshots/flux-generated.png`) and img2img
  editing (`docs/screenshots/flux-edited.png`).
* **LLM Finetune, Quantize & Atomic LoRA Merge:** `hcsuda finetune` (`llama-finetune`),
  `hcsuda quantize` (`llama-quantize`), and atomic `hcsuda lora-merge` (F32 GGUF tensor merge).
* **Wan 2.2 Video Pipeline:** `validateVideoRequest` / `buildVideoCommand` with `--vae-format wan`,
  `--llm`, `--lora-dir`, `--vae-on-cpu`, `--offload-to-cpu`, and bounded frame guard.
* **Local Tool-Calling Agent (`hcsuda agent`):** Multi-turn loop executing safe local HCSUDA tools
  (`hcs_status`, `hcs_devices`, `hcs_memory_budget`, `hcs_image_autofit`, `hcs_translate_cuda`,
  `hcs_inspect_gguf`).
* **V6 Studio UI & Expanded REST/MCP:** Upgraded OLED-dark Control Center (`ui-dashboard.png`),
  new REST endpoints (`/api/v1/infer/probe`, `/api/v1/studio/image-autofit`, `/api/v1/translate/scan`),
  and 10 MCP tools (`hcsuda_probe_backends`, `hcsuda_image_autofit`, `hcsuda_translate_cuda`).

## Evidence (measured 2026-12-01 on `6.0.0`)

* `windows-tests` (Radeon 680M Vulkan): **220/220** HCS tests passed (2 symlink skips), `ctest` 2/2.
* `windows-cpu-only`, `windows-validation` (`VK_LAYER_KHRONOS_validation`, zero errors),
  `windows-release`: all passed `ctest` 2/2; `windows-analyze` clean.
* Python & MCP tests: `test_rest_framing.py`, `test_stdio.py`, `test_sdk.py` (`sdk=1.27.2`),
  `test_training_checkpoint.py`, `test_image_studio.py`, `test_manifest.py`, `test_hcsuda_py.py`: PASS.
* Contract gates: `SECRET_SCAN_PASS`, `OPENAPI_PASS` (18 paths), `SHADER_COVERAGE_PASS` (25/25),
  `WASM_TEST_PASS` (21 kernels), `ARTIFACT_PASS`, `INSTALLER_TEST_PASS`, `UPGRADE_TEST_PASS`.

*Made with love by HCSMedia & timfromhcs.*
