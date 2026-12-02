# HCSUDA V10 Release Masterplan (`v10.0.0-rc.2` -> `v10.0.0`)

> **Baseline:** `main` @ `fffbded` (`v10.0.0-rc.1`, atop `v9.5.0-rc.1`)<br>
> **Working Branch:** `feat/v10-rc2-hardening`<br>
> **Target Release:** `v10.0.0-rc.2` (complete feature/hardening/verification release with honest A1–A3 external-blocker disclosure; promotable to `v10.0.0` Stable upon owner sign-off or resolution of A1–A3)<br>
> **Governing Contract:** `AGENTS.md` (evidence before claims, fail closed, local-first, single-source version manifest, truthful compatibility/signing status)<br>
> **Primary Hardware Profile:** Windows 11 x64 — AMD Ryzen 7 7735HS (8C/16T, AVX2/FMA) + AMD Radeon 680M (RDNA 2, UMA, Vulkan 1.4.315) + Portable Linux CPU (`linux-cpu`) + Android SDK 35 (`SHWTY Mobile`)

---

## 0. Mission & Non-Negotiable Release Principles

1. **Everything advertised in the Studio UI, CLI, APK, and README must actually work end-to-end or fail closed truthfully.**
2. **Zero fabricated evidence:** all test counts, benchmark medians, APK/EXE/wheel hashes, and screenshots are generated from the release commit itself.
3. **Truthful release gating (`AGENTS.md` §0.2, §14):**
   - External owner boundaries **A1** (Authenticode OV/EV code-signing certificate), **A2** (disposable clean Windows 11 VM without dev tools), and **A3** (physical Intel Arc/Iris & NVIDIA GeForce Vulkan hardware) remain external to the local workstation.
   - Therefore this release ships as **`v10.0.0-rc.2`** (version `10.0.0` base, `10.0.0-rc.2` label, `10.0.0rc2` Python wheel) with A1–A3 explicitly disclosed in `README.md`, `docs/release/EXTERNAL_BLOCKERS.md`, and `docs/v9/RELEASE_GATES.md` — ready for immediate Stable promotion once the owner resolves or signs off A1–A3.

---

## 1. Architecture & Subsystem Inventory

| Subsystem | Location | V10 Scope & Contracts |
|---|---|---|
| **HCS-Core & C ABI** | `include/hcsuda/`, `src/core/` | Stable C ABI (`HCS_API_VERSION = 1`, 39 exported symbols verified by `hcs_c_abi_smoke` + `check_c_abi_manifest.py`), C++20 wrappers, structured errors, UMA memory budget cap (`VK_EXT_memory_budget`). |
| **Compute Backends** | `src/backends/vulkan/`, `src/backends/cpu/`, `shaders/hksl/` | 26 built-in kernels (25 compute + `plasma_rgba_u32` live shader), SPIR-V embedded at build time, CPU runtime CPUID dispatch (scalar + AVX2/FMA), Vulkan validation-layer clean (`VK_LAYER_KHRONOS_validation`). |
| **HCSIR & CUDA Migration** | `src/ir/`, `src/translation/`, `tools/hcscc/`, `tools/hcsport/` | 13 tested CUDA C++ elementwise/2D shapes, fail-closed rejection of warp intrinsics / cuBLAS / `__device__` / templates, bounded CUBIN/fatbin/PTX inspection, experimental scalar PTX import. |
| **Local AI & Multimodal Inference** | `src/inference/`, `tools/hcsinfer/`, `scripts/hcs_*.py` | Adapters around `llama-cli`, `llama-finetune`, `llama-quantize`, `sd-cli`, `whisper-cli`, ONNX TTS (`Kokoro-82M` + `Piper` EN/DE/FR via `.venv`), **AND V10 ONNX Real-ESRGAN 4x Upscaler** (`scripts/hcs_upscale_onnx.py`). |
| **REST, OpenAPI & MCP Bridges** | `src/api/rest/`, `src/api/mcp/`, `tools/hcsbridge-*`, `docs/api/openapi.json` | Loopback-first REST service (token auth, Origin checks, 64 KiB body cap, rate limit), **34 OpenAPI paths** (adding `POST /api/v1/mobile/voice`), MCP stdio JSON-RPC (`2025-11-25`, 12 tools, official SDK 1.27.2 verified). |
| **Studio Cockpit UI** | `src/api/rest/studio/{index.html,studio.css,app.js}` | Embedded offline dark-glass cockpit, 9 tabs, instant `EN/DE/FR` switching, live Vulkan/CPU shader canvas, Agent IDE SSE + Sequential Thinking + System-One JEV triage, Visual Pipeline + Train/RSI toggle. |
| **SHWTY Mobile (Android)** | `android/shwty-mobile/`, `scripts/build_android_apk.ps1` | Headless Android SDK 35 APK (`aapt2`/`javac`/`d8`/`zipalign`/`apksigner`): UDP LAN auto-discovery (`8711`), 6-digit PIN pairing, status, SSE Agent Chat, **64 KiB-safe Vision Frame Upload**, and **Push-to-Talk Voice -> Host Whisper STT**. |
| **Packaging & Supply Chain** | `installer/`, `tools/hcsuda_setup/`, `python/`, `docs/release/sbom.json` | Dual single-file Windows installers (`Vulkan` + `CPU`), pure-Python wheel (`hcsuda-10.0.0rc2-py3-none-any.whl`), `SHWTY-Mobile-v10.0.0.apk`, CycloneDX SBOM, SHA-256 checksums, secret & supply-chain scans. |

---

## 2. Hardware Matrix & Compatibility Tiers

- **Verified:** Windows 11 x64 (build 26200) on AMD Ryzen 7 7735HS + AMD Radeon 680M (RDNA 2, UMA, Vulkan 1.4.315); Windows CPU-only (`windows-cpu-only`); Linux CPU-only (`linux-cpu` in Ubuntu WSL, GCC 15.2.0).
- **Smoke-tested (build/loopback only):** `SHWTY-Mobile-v10.0.0.apk` (headless SDK 35 build + `apksigner verify`; no physical Android hardware attached locally).
- **Externally Blocked:**
  - `A1`: Authenticode OV/EV signing certificate.
  - `A2`: Clean disposable Windows 11 VM verification.
  - `A3`: Physical Intel Arc/Iris and NVIDIA GeForce/RTX hardware verification.

---

## 3. Security, Privacy & Local-First Threat Model

- **Default Loopback Isolation:** `hcsbridge-rest` binds `127.0.0.1` by default; `--lan` is strictly opt-in, requires a 6-digit pairing code exchanged once for the per-process bearer token, and answers `HCSUDA-DISCOVER` UDP datagrams only when `--lan` is active.
- **No Unsolicited Network / Telemetry:** Zero cloud uploads, zero background model downloads, zero external CDN dependencies in Studio.
- **Fail-Closed Input Bounds:**
  - Global HTTP body cap remains `64 KiB` (`65536` bytes; `70 KiB` -> HTTP `413`).
  - `POST /api/v1/mobile/vision`: validates strict base64 + PNG/JPEG magic bytes in memory only (`<= 65536` bytes), runs optional local `SmolVLM2-500M` (`llama-mtmd-cli` `-lv 0 --no-log-timestamps`) via an RAII-cleaned temporary image (`"analyze":true`), and feeds the bounded frame + VLM summary into `POST /api/v1/agent/stream` (`"include_mobile_frame":true` / `#pinMobile`).
  - `POST /api/v1/mobile/voice`: validates strict base64 + RIFF/WAVE PCM16 header (`44..49152` bytes), writes only to a unique RAII-cleaned temp `.wav`, invokes `whisper-cli` with bounded timeout, and returns `409 stt_unavailable` when STT backend/model is absent.
  - `hcsinfer image --upscale`: verifies output dimensions strictly exceed input dimensions; never silently skips upscaling (`V9.5-F-007`).

---

## 4. V10 Technical Fixes & Features (Delta from `25fbdaa`)

### 4.1 Real-ESRGAN 4x ONNX Upscaler (`V9.5-F-007` Full Resolution)
- **Root Cause Fixed:** `sd-cli.exe` only supports `.pth`/`.safetensors`/GGUF ESRGAN weights and fails on `.onnx` (`D:\HCSModels\upscale\real_esrgan_x4.onnx`), while `.venv` already includes `onnxruntime==1.24.4` and `numpy`.
- **Implementation:**
  - `scripts/hcs_upscale_onnx.py`: self-contained, zero-new-dependency ONNX 4x image upscaler using `.venv` `onnxruntime` + `numpy` + pure-Python stdlib PNG/BMP codec (`zlib` + `struct`), tiled inference (`tile=128`, `overlap=16`) to stay well within UMA RAM limits, bounded input dimensions (`<= 2048x2048`), deterministic CLI (`--model`, `--input`, `--output`, `--tile`, `--overlap`).
  - `src/inference/runtime/inference_runtime.cpp` & `tools/hcsinfer/main.cpp`: when `req.upscale_model` has `.onnx` extension (case-insensitive), `runImage` generates the base image with `sd-cli.exe` (without passing `--upscale-model` to `sd-cli`) and then runs `scripts/hcs_upscale_onnx.py` via `.venv` (`b.python_exe`) to produce the 4× upscaled output; preserves fail-closed dimension verification (`out_w > in_w && out_h > in_h`) and supports standalone `hcsinfer upscale` subcommand or `image --init-img ... --upscale *.onnx`.
  - `tests/inference/test_upscale_onnx.py`: unit + synthetic ONNX graph tests + conditional local `real_esrgan_x4.onnx` smoke test.

### 4.2 SHWTY Mobile Complete LAN Companion (`V10` APK)
- **Fix 64 KiB Vision Limit Bug:** In `MainActivity.java`, `captureFrame()` previously allowed `encoded.length() > 80000`, exceeding the server's `65536`-byte JSON body cap (`413`). Update `captureFrame()` to compute exact JSON payload length and iteratively downscale / switch PNG -> JPEG quality step-down until `bodyBytes.length <= 65536` (or report cleanly before sending).
- **Add Push-to-Talk Voice (`RECORD_AUDIO` -> `/api/v1/mobile/voice` -> Agent SSE):**
  - `AndroidManifest.xml`: add `android.permission.RECORD_AUDIO`.
  - `MainActivity.java`: add `Push to Talk` toggle button (`Start Voice` / `Stop & Send Voice`), request runtime `RECORD_AUDIO` permission if needed, record 16 kHz mono 16-bit PCM via `AudioRecord` bounded cleanly to `<= 44,000` PCM bytes (~1.375 s, yielding WAV + JSON payload `<= 65536` bytes), wrap in standard 44-byte RIFF/WAVE header, Base64 encode (`NO_WRAP`), `POST /api/v1/mobile/voice`, show transcript in status/chat, and populate/optionally trigger `/api/v1/agent/stream`.
  - `src/api/rest/rest_server.cpp` + `docs/api/openapi.json` + `tests/unit/test_rest.cpp` + `tests/api/test_rest_framing.py`: implement & contract-test `POST /api/v1/mobile/voice` (401/400/200/409).

### 4.3 Version `10.0.0-rc.2`, Repository Hygiene & Tool Fixes
- **Local Tool Fixes (already applied/verified):**
  - `C:\Users\hcsme\.gemini\config\mcp_config.json`: fixed `ast-grep` MCP (`node` + `dist/index.js` + `env.AST_GREP_BIN=...ast-grep.exe`, resolving `spawn EINVAL`).
  - `C:\Users\hcsme\.config\opencode\servers\system-one-jev\index.js`: fixed `local_submodel_status` to probe real `D:\LocalAIBACKEND`, `D:\PrimeAgent`, `D:\HCSModels`, and `D:\AI\bin\llama-vulkan` paths instead of missing `C:\AI\...`.
- **Repo Hygiene:**
  - Untracked `python/hcsuda/__pycache__/__init__.cpython-314.pyc` (`git rm --cached`).
  - Bump version manifest to `10.0.0` / `10.0.0-rc.2` / `10.0.0rc2` across `CMakeLists.txt`, `include/hcsuda/hcsuda_version.h`, `python/pyproject.toml`, `python/hcsuda/__init__.py`, `docs/api/openapi.json`, `scripts/build_android_apk.ps1` (`SHWTY-Mobile-v10.0.0.apk`, versionCode `100000`, versionName `10.0.0`), and installer output names (`HCSUDA-v10.0.0-Setup-x64-Vulkan.exe`, `HCSUDA-v10.0.0-Setup-x64-CPU.exe`).

---

## 5. Verification, Artifacts & README Alignment Gates

1. **All 6 CMake Presets:** `windows-tests` (7/7 CTest), `windows-validation` (7/7, zero Vulkan validation errors), `windows-release` (7/7), `windows-analyze` (Debug 7/7, zero warnings), `windows-cpu-only` (7/7), `linux-cpu` (2/2 in Ubuntu WSL).
2. **Contract & Security Gates:** `check-version-manifest.ps1`, `check-doc-consistency.ps1`, `check-openapi.ps1` (34 paths), `check_supply_chain.py`, `check_bench_table.py`, `check_c_abi_manifest.py`, `check-shader-coverage.ps1`, `check-secrets.ps1`, `git diff --check`.
3. **API / MCP / Python / Inference / UI / Packaging:**
   - `tests/api/test_rest_framing.py` (`covered=34/34`), `tests/api/test_udp_discovery.py`
   - `tests/mcp/test_stdio.py`, `tests/mcp/test_sdk.py`
   - `tests/python/test_hcsuda_py.py` + clean wheel smoke (`hcsuda-10.0.0rc2-py3-none-any.whl`)
   - `tests/reliability/check_crash_recovery.py` + `tests/scripts/test_pipeline_scripts.py`
   - `tests/inference/test_upscale_onnx.py`, `test_tts_helper.py`, `test_image_studio.py`, `test_training_checkpoint.py`, `test_shwty_dataset_split.py`, `test_v95_benchmark_runner.py`, `test_v95_holdout_metrics.py`
   - Live `hcsinfer image --upscale D:\HCSModels\upscale\real_esrgan_x4.onnx` run with verified 4× output image
   - Dual installer EXE builds + `tests/installer/test_setup_exe.ps1` on both
   - Headless APK build + `apksigner verify` + `aapt2 dump badging`
   - Fresh V10 screenshot gallery (`docs/screenshots/v10/*.png` via `check_routes.py`)
4. **README & Docs Sync:**
   - Update `README.md` cleanly for **HCSUDA V10 (`v10.0.0-rc.2`) & SHWTY Mobile**: fix badge test counts (`%2F`), fix OpenAPI route count (`34 paths`), document real ONNX Real-ESRGAN 4x, `SmolVLM2` mobile vision -> agent stream, crash recovery, and SHWTY Mobile (UDP discovery, 64 KiB vision frame, Push-to-Talk voice), keep measured benchmark table and honest AI/signing/hardware caveats (`A1–A3`).
   - Update `docs/KNOWN_LIMITATIONS.md`, `docs/TEST_MATRIX.md`, `docs/AGENT_STATUS.md`, `docs/release/RELEASE_NOTES.md`, `docs/release/RELEASE_CHECKLIST.md`, `docs/release/STABLE_GATE_STATUS.md`, `docs/v9/*`, `docs/v10/*`.

---

## 6. Duo Execution & Exchange Protocol

| Agent | Strict File Ownership | Responsibilities |
|---|---|---|
| **Lead Agent (Main)** | `CMakeLists.txt`, `include/`, `src/`, `tools/`, `scripts/hcs_upscale_onnx.py`, `scripts/build_android_apk.ps1`, `docs/api/openapi.json`, `tests/unit/`, `tests/api/`, `README.md`, `docs/v9/*`, `docs/release/*`, `docs/v10/V10_MASTERPLAN.md` | Architecture, C++/REST `/api/v1/mobile/voice`, ONNX Real-ESRGAN 4x backend integration, version bump, full 6-preset verification, installers, wheel, README, merge & release. |
| **Duo Subagent (`duo_engineer`)** | `docs/v10/DUO_EXCHANGE.md`, `android/shwty-mobile/AndroidManifest.xml`, `android/shwty-mobile/java/com/hcsuda/shwty/MainActivity.java`, `tests/inference/test_upscale_onnx.py` | Review `V10_MASTERPLAN.md` & write review notes to `DUO_EXCHANGE.md`; fix `captureFrame()` <= 64 KiB limit + implement Push-to-Talk Voice (`AudioRecord` -> WAV -> `/api/v1/mobile/voice`) in `SHWTY Mobile`; write `tests/inference/test_upscale_onnx.py`; verify APK compilation/signing. Never touch Lead files or git commits/pushes. |
