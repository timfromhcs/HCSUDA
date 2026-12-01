# HCSUDA V9 Claims Ledger

Every externally visible claim must match current source code and reproducible evidence.

| Claim | Status | Accurate Scope / Qualification |
|---|---|---|
| Vulkan 1.4 & CPU AVX2/FMA compute runtime | `verified` | Tested on AMD Ryzen 7 7735HS + Radeon 680M (238/241 HCS tests, 3 skips, 7/7 CTest on `windows-tests`; 207/236 on `windows-cpu-only`; 210/236 on `linux-cpu`; 7/7 on `windows-release`, `windows-validation`, `windows-analyze`, 2026-12-01, `V9-065`). |
| CUDA source migration (`hcsport`) | `verified` (subset) | Supports documented CUDA C++ subset only; CUBIN/SASS & proprietary CUDA libraries (`cuDNN`, `cuBLAS`, etc.) are `unsupported`. |
| Textual PTX importer | `experimental` | Small scalar subset only; not generic PTX or binary translation. |
| `hcsbench` kernel timings | `verified` (wall-clock) | Measures host submit+wait wall-clock latency unless Vulkan device timestamps are explicitly enabled; not pure GPU-only shader time. |
| `DenseTinyLLM` & `MoeTinyLLM` (`hcs_train_suite.py`) | `experimental` / demo | Small byte-level educational toy models, not general-purpose LLMs. |
| `HCSQ8V1` checkpoint format | `verified` (custom demo) | Tensor-wise symmetric INT8 (`HCSQ8V1`), **not** GGUF `Q8_0` block quantization. |
| `FluxDistilledGenerator` | `experimental` / demo | Educational CNN trained on 2 local teacher images; not a general image generator. |
| `hcsinfer` (`llm`, `image`, `vlm`, `stt`, `tts`) | `smoke-tested` (external adapters) | Orchestrates external binaries (`llama-cli`, `sd-cli`, `llama-mtmd-cli`, `whisper-cli`, ONNX Python); not native HCSUDA inference kernels. |
| `agent-bench` | `smoke-tested` | 3-prompt local smoke test, **not** SWE-bench. |
| Physical Intel / NVIDIA GPU support | `externally blocked` | Only AMD Radeon 680M + CPU-only have physical hardware evidence locally (Blocker A3). |
| Windows installer signing | `externally blocked` | Unsigned user-mode EXE verified by SHA-256 only (Blocker A1). |
