# HCSUDA 10.0.0-rc.3 — release notes

HCSUDA `v10.0.0-rc.3` (HCS Unified Compute Runtime) builds on `v10.0.0-rc.2` and the V11/V12
additive inference work. It is a release candidate, **not** a stable V11/V12 claim: V12 items
004–007 remain open and A1–A3 remain externally blocked.

**Release identity:** tag `v10.0.0-rc.3`, commit `d0c037fc600a3f5a108d65390da840983e1eaf87`,
prerelease <https://github.com/timfromhcs/HCSUDA/releases/tag/v10.0.0-rc.3>. Hosted `CI` run
`47315575712` and `Python Wheels (Cross-Platform)` run `47315640708` completed `success` on that
exact commit; downloaded release assets re-hash to the published digests.

**Honest external boundaries:** the Windows installers are **unsigned** (no OV/EV Authenticode
certificate; integrity is SHA-256 only). Hardware QA is verified on **AMD Ryzen 7 7735HS +
AMD Radeon 680M (Vulkan 1.4.315)** and CPU-only profiles; physical Intel/NVIDIA GPUs, a clean
disposable Windows VM and an Android device run are not claimed (`docs/release/EXTERNAL_BLOCKERS.md`).

**Release artifacts (`v10.0.0-rc.3`, all built from the tagged commit):**
* `HCSUDA-v10.0.0-Setup-x64-Vulkan.exe` (Vulkan payload, unsigned)
* `HCSUDA-v10.0.0-Setup-x64-CPU.exe` (CPU-only payload, unsigned)
* `hcsuda-10.0.0rc3-py3-none-any.whl` (pure-Python fallback; `native_loaded=False`)
* `SHWTY-Mobile-v10.0.0.apk` (Android SDK 35 debug-signed APK)
* `SHA256SUMS-v10.0.0-rc.3.txt`, per-artifact `.sha256` sidecars and CycloneDX SBOM
  (`docs/release/sbom.json`). Exact digests are recorded in the published checksum file, not
  inferred from documentation. Exact digests: Vulkan installer `8770744102c82eed5b83bf489fff06359546d0f61d6ab542bad1d3a23a5d2a80`, CPU installer `60900010d4f6fafa6598fdb7e2ad0c508b59f1356d063d64455703ef01c620d5`, wheel `d42f330c54f1274e284fd2514825106449a84dd94a9fada5f70d1957c2ded062`, APK `5559eb63e744152b8fd9ebf53c3280cf0de497c5a28128818e0a16a9afc00919`.
* **Cloud artifact:** <https://hcsuda-webgpu-demo.vercel.app> (standalone WebGPU/WASM demo — **not** the native runtime).

## What is new in `v10.0.0-rc.3`

* **V11/V12 additive inference contracts:** LoopCD reference math and capability probe, one
  inference-adapter registry used by the CLI and native REST, RSI 2.0 integrity helpers, corpus
  harvesting, bounded distillation and training-free image recycling with regression suites.
  Native and Python adapter catalogs agree field-for-field in two controlled environments;
  version/provider/model are explicitly `unverified`, cancellation `declared_only`, and a
  candidate checkpoint is never promoted to runtime support.
* **Fresh benchmark evidence:** `hcsbench --json` exports chronological raw `samples_ms`
  (5 warm-ups + 30 measured repetitions, every row `verified:true`) for both backends; the README
  table is regenerated from `radeon680m-2026-12-04-v10rc3.json` and
  `ryzen7735hs-cpu-2026-12-04-v10rc3.json` and gated by `scripts/check_bench_table.py`.
* **37 live OpenAPI paths** (up from 34) and REST/MCP/studio adapter and LoopCD capability
  endpoints; `OPENAPI_LIVE_ROUTES_PASS covered=37/37`.
* **Full 6-preset sweep (`10.0.0-rc.3`, 2026-12-04):** `windows-tests` **248/251** (`7/7`),
  `windows-validation` **248/251** (`7/7`, validation layers), `windows-release` **248/251**
  (`7/7`), `windows-analyze` **248/251** (`7/7`, Debug `/analyze`), `windows-cpu-only`
  **217/246** (`7/7`), `linux-cpu` **220/246** (`2/2`); 0 failures, explicit skips only.

## Previous `v10.0.0-rc.2` highlights (included)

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
