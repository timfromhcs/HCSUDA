# HCSUDA V9 Claims Ledger

Every externally visible claim must match current source code and reproducible evidence.

| Claim | Status | Accurate Scope / Qualification |
|---|---|---|
| Vulkan 1.4 & CPU AVX2/FMA compute runtime | `verified` | Tested on AMD Ryzen 7 7735HS + Radeon 680M (247/250 HCS tests, 3 skips, 7/7 CTest on `windows-tests`/`windows-validation`/`windows-analyze`; 216/245 on `windows-cpu-only`; 219/245 on `linux-cpu`; 7/7 on `windows-release`, 2026-12-02, `10.0.0-rc.2`). |
| CUDA source migration (`hcsport`) | `verified` (subset) | Supports documented CUDA C++ subset only; CUBIN/SASS & proprietary CUDA libraries (`cuDNN`, `cuBLAS`, etc.) are `unsupported`. |
| Textual PTX importer | `experimental` | Small scalar subset only; not generic PTX or binary translation. |
| `hcsbench` kernel timings | `verified` (wall-clock) | Measures host submit+wait wall-clock latency unless Vulkan device timestamps are explicitly enabled; not pure GPU-only shader time. |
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
| Dual Windows installers (Vulkan + CPU) & pure-Python wheel | `verified` (sandbox) | Per-user install → doctor → reinstall → uninstall tested in a TEMP sandbox with user data preserved and the system `vulkan-1.dll` unchanged. **Unsigned** (A1); not validated on a clean disposable VM (A2). |
