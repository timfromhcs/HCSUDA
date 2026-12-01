# HCSUDA 5.0.0 — release notes

HCSUDA `v5.0.0` (HCS Unified Compute Runtime) is the V5 release on the `5.0.0` line.
It ships a verified Vulkan 1.4 + CPU (AVX2/FMA) compute runtime, stable C ABI v1, 25 built-in
compute kernels, `HddRamStreamBuffer`, `hcsport` CUDA-source migration, bounded REST/MCP v1 +
dual-era (`2025-11-25` stdio + opt-in loopback HTTP) services, `hcsinfer` experimental multimodal
CLI, cross-platform Python wheel `hcsuda-5.0.0-py3-none-any.whl`, and the single-file user-mode
Windows installer `HCSUDA-Setup-x64.exe`.

**Honest external boundaries:** The Windows installer is **unsigned** (no OV/EV Authenticode
certificate configured; verified via SHA-256). Hardware QA is verified on **AMD Ryzen 7 7735HS +
AMD Radeon 680M (Vulkan 1.4.315)** and CPU-only profiles (Windows/Linux/macOS); Intel/NVIDIA
discrete GPUs and a disposable Clean-VM have not been tested locally (see `docs/release/EXTERNAL_BLOCKERS.md`).

**Local installer artifact:** `HCSUDA-Setup-x64.exe`, unsigned, SHA-256
`2FD40CCAB8E199CA941619F1C0B6152512CD2068679571E31B20FBA0CA428557`, 6,543,872 bytes.
**Python wheel artifact:** `hcsuda-5.0.0-py3-none-any.whl`, SHA-256
`370BC2AAD57170449BCC332C3C4624E9CB13CFE607E8FC26DEA3A0BD513DDB2A`, 3,200 bytes.
**Cloud artifact:** <https://hcsuda-webgpu-demo.vercel.app> (standalone WebGPU/WASM demo with
21 kernel references — **not** the native runtime).

## What is included in `v5.0.0`

* **Runtime & C ABI v1:** Product version `5.0.0`, device discovery and capability reporting,
  host-visible buffers with `VK_EXT_memory_budget` cap and reclamation, synchronous/asynchronous
  dispatch, HEvent flow markers, bounded linear HCSGraph replay.
* **Backends:** Vulkan (dynamic `vulkan-1.dll` load, no bundled loader or driver) and CPU
  (scalar + runtime AVX2/FMA), with explicit backend reporting and CPU-only mode.
* **Kernels:** 25 verified built-in kernels (`hcsbench --list-kernels total=25`).
* **Compiler/migration:** HCSIR v1 verifier/interpreter/GLSL lowering and GPU SPIR-V execution;
  `hcsport` with 13 conformance-tested CUDA source shapes; bounded read-only CUBIN/fatbin/PTX
  inspection; experimental scalar PTX subset. **No CUBIN/SASS execution.**
* **Memory & Model Vault:** `HddRamStreamBuffer` (F16/Q8_0/Q4_0), canonical path allowlist,
  SHA-256 verification (`verify_model_manifest.py`), GGUF header/tensor inspection (`hcsgguf`),
  and J-Space SAE tooling.
* **Experimental Multimodal CLI (`hcsinfer`):**
  * LLM inference via external `llama-cli` Vulkan/CPU (`Qwen2.5-1.5B-Instruct-Q4_K_M` measured at
    367.2 t/s prompt / 61.6 t/s gen on Radeon 680M vs 109.9 t/s / 33.0 t/s on CPU).
  * `image-studio` Auto-Fit + 2× Lightroom upscale proof (`studio-upscale-2x.png`).
  * `train` / `train-scratch` / `autoresearch` with atomic checkpoint publishing.
  * `quantize` / `stream-quant` (`32.93 ms` for 262,144 elements in 1 MiB RAM peak).
  * `agent-bench` (explicitly a **3-prompt local smoke check, not SWE-bench**).
* **Services & UI:** REST on `127.0.0.1` with random bearer token, bounded HTTP framing, Origin
  checks, rate limit, and bounded local translation jobs; MCP dual-era (`2025-11-25` stdio +
  opt-in authenticated loopback HTTP); live local Control Center UI (`ui-dashboard.png`).

## Evidence (measured 2026-12-01 on `5.0.0`)

* `windows-tests` (Radeon 680M Vulkan): **217/217** HCS tests passed (2 symlink skips), `ctest` 2/2.
* `windows-cpu-only`: **187/187** HCS tests passed (27 Vulkan skips), `ctest` 2/2.
* `windows-validation`: `VK_LAYER_KHRONOS_validation` enabled, `ctest` 2/2, zero validation errors.
* `windows-release` (`ctest` 2/2) & `windows-analyze` (`/analyze`): clean builds.
* Native tool tests: `test_rest_framing.py`, `test_stdio.py`, `test_sdk.py` (`sdk=1.27.2`),
  `test_training_checkpoint.py`, `test_image_studio.py`, `test_manifest.py`, `test_hcsuda_py.py`: PASS.
* Contract gates: `SECRET_SCAN_PASS` (271 tracked files), `OPENAPI_PASS` (15 paths, 8 required
  endpoints), `SHADER_COVERAGE_PASS` (25/25), `WASM_TEST_PASS` (21 kernels), `ARTIFACT_PASS`,
  `INSTALLER_TEST_PASS`, `UPGRADE_TEST_PASS`.

*Made with love by HCSMedia & timfromhcs.*
