# HCSUDA V9 Claims Ledger

Every externally visible claim must match current source code and reproducible evidence.

| Claim | Status | Accurate Scope / Qualification |
|---|---|---|
| Vulkan 1.4 & CPU AVX2/FMA compute runtime | `verified` | Tested on AMD Ryzen 7 7735HS + Radeon 680M (248/251 on all four Vulkan-enabled Windows presets, 217/246 CPU-only Windows, 220/246 Linux CPU, 7/7 CTest everywhere, 2026-12-04, `10.0.0-rc.3`). Intel/NVIDIA remain externally blocked (A3). |
| CUDA source migration (`hcsport`) | `verified` (subset) | Supports documented CUDA C++ subset only; CUBIN/SASS & proprietary CUDA libraries (`cuDNN`, `cuBLAS`, etc.) are `unsupported`. |
| Textual PTX importer | `experimental` | Small scalar subset only; not generic PTX or binary translation. |
| `hcsbench` kernel timings | `verified` (wall-clock) | Measures host submit+wait wall-clock latency, not pure GPU-only shader time. `rc.3` exports 30 chronological `samples_ms` per kernel with median/p10/p90 and `verified:true`; README table regenerates from the two fresh 2026-12-04 raw JSON files. |
| Native REST / Python inference adapter contract (`rc.3`) | `verified` (catalog parity only) | `PYTHON_NATIVE_ADAPTER_CONTRACT_AGREE_PASS scenarios=2 adapters=7` across env-override and PATH-resolution scenarios. Version/provider/model are `unverified`, cancellation `declared_only`; no engine version, loaded model or quality claim. |
| LoopCD (`rc.3`) | `experimental` (reference math/candidate), `unsupported` (runtime) | Capability probe and loop-delta math have unit tests; a candidate file or checkpoint is never reported as runtime support (`LOOPCD_CANDIDATE_GATE_PASS`). No qualified runtime promotion path. |
| `DenseTinyLLM` & `MoeTinyLLM` (`hcs_train_suite.py`) | `experimental` / demo | Small byte-level educational toy models, not general-purpose LLMs. |
| `HCSQ8V1` checkpoint format | `verified` (custom demo) | Tensor-wise symmetric INT8 (`HCSQ8V1`), **not** GGUF `Q8_0` block quantization. |
| `FluxDistilledGenerator` | `experimental` / demo | Educational CNN trained on 2 local teacher images; not a general image generator. |
| `hcsinfer` (`llm`, `image`, `vlm`, `stt`, `tts`, `upscale`) | `smoke-tested` (external adapters) | Orchestrates external binaries (`llama-cli`, `sd-cli`, `llama-mtmd-cli`, `whisper-cli`, ONNX TTS/Real-ESRGAN 4x Python); not native HCSUDA inference kernels. |
| SHWTY Mobile `Qwen2.5-0.5B` LoRAs (agent + SD-Turbo prompter, SLERP merge) | `smoke-tested` | Synthetic fingerprinted splits (agent `val_loss 3.76→1.61`, prompter `2.71→0.64`). Held-out use-case metrics: identity `1.00`, SD-Turbo schema `0.79`, tool-call name-only F1 `0.40` / strict `0.0`, JEV `0/2`, safety `1/3`. Weak and narrow; not a general-purpose model. |
| Auto-RSI QLoRA cycle (`/api/v1/rsi/cycle`, `event: rsi`) | `experimental` / demo | Bounded native 32×32 QLoRA demo step; `promoted` is derived from measured loss only. Not full-model retraining or autonomous self-improvement. |
| Opt-in LAN mode + phone pairing, discovery, vision & voice (`--lan`, `/api/v1/mobile/*`) | `verified` (loopback) / `experimental` (LAN) | Loopback by default; `--lan` requires a 6-digit pairing code exchanged once for the bearer token. **No TLS**. `mobile/vision` stores bounded in-memory frames (`<= 65536` bytes), supports optional local `SmolVLM2` (`llama-mtmd-cli`) summary (`"analyze":true`), and injects into `agent/stream` (`"include_mobile_frame":true` / `#pinMobile`). `mobile/voice` transcribes bounded PCM16 WAV via `whisper-cli` (or `409`). UDP discovery answers `HCSUDA-DISCOVER`. No physical phone tested. |
| `SHWTY-Mobile-v10.0.0.apk` (Android LAN client) | `smoke-tested` (build-verified) | Headless Android SDK 35 build, **debug-signed** (not release-signed). Implements LAN pairing, status, SSE chat, 64 KiB-safe app-window frame upload, UDP discovery, and Push-to-Talk voice (`RECORD_AUDIO`). No physical device has run it. |
| `agent-bench` | `smoke-tested` | 3-prompt local smoke test, **not** SWE-bench. |
| Physical Intel / NVIDIA GPU support | `externally blocked` | Only AMD Radeon 680M + CPU-only have physical hardware evidence locally (Blocker A3). |
| Windows installer signing | `externally blocked` | Unsigned user-mode EXE verified by SHA-256 only (Blocker A1). |
| Dual Windows installers (Vulkan + CPU) & pure-Python wheel | `verified` (sandbox, `rc.3`) | Per-user install → doctor → reinstall → uninstall in a TEMP sandbox for both `HCSUDA-v10.0.0-Setup-x64-*.exe` (Vulkan `8770744…`, CPU `6090001…`), user data preserved, `vulkan-1.dll` unchanged. Wheel `hcsuda-10.0.0rc3-py3-none-any.whl` installs/imports in a clean venv with `native_loaded=False`. **Unsigned** (A1); no clean VM (A2). |
| `SHWTY-Mobile-v10.0.0.apk` (`rc.3` rebuild) | `smoke-tested` (build-verified) | Headless Android SDK 35 build, SHA-256 `5559eb63…`; `apksigner verify` passes v2/v3 with an Android **debug** key, not a release key. No physical device run. |
