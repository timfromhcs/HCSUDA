# HCSUDA — current honest status (2026-12-10)

This is the single source of truth for the **current** state. Older per-version ledgers remain historical evidence; if they contradict this file, this file wins.

## Release

| Item | Value |
|---|---|
| Stable release target | **v15.0.0** (`prerelease: false` pending V27 gates) · last published stable v14.0.0 |
| Assets | `HCSUDA-v14.0.0-Setup-x64-CPU.exe` SHA-256 `3b9b8b77033d62060ada54f4a8eae97366a282a6cdd04e02470a55468f2411f7`; `HCSUDA-v14.0.0-Setup-x64-Vulkan.exe` SHA-256 `7f5ec58199fc69654cbbb4b705a59f3af5cb11b42e8a2620fa1117b2fe406838`; `hcsuda-14.0.0-py3-none-any.whl` SHA-256 `6831f75073c2c8b542ee2a266ed33ea0c4498602c123e9199f0a949ad57bea62`; per-artifact `.sha256` + `SHA256SUMS-v14.0.0.txt` |
| main | `a1f1882ba2175c5277a6f5a6a207e58280cd803c` |
| Cloud | Vercel `dpl_D8b8Ru1iZetZ9zQs4x6PkKwDE6aN` **READY**, production, alias `hcsuda-webgpu-demo.vercel.app`, source = final `main` commit. This is a standalone WebGPU/WASM demo, **not** the native runtime. |
| Version | 14.0.0 in header/CMake/pyproject/PyInit/README; `DOC_CONSISTENCY_PASS`, `VERSION_MANIFEST_PASS`, `SECRET_SCAN_PASS` (651 files), `git diff --check` exit 0 |

## Verified in this workspace

- MSVC 17.14.46 + Vulkan SDK 1.4.363.0: `windows-cpu-only` **14/14** and `windows-release` **15/15** CTest, exit 0, installer targets built.
- Real benchmarks: CPU `wall_clock_submit_and_wait` and Quadro P400 Vulkan `gpu_timestamp` (`--gpu-time`), 30 reps + 5 warmups, 8 verified kernels each — `docs/v12/evidence/`.
- Tesla P4 (cc 6.1, TCC, driver 582.78): torch 2.7.1+cu126 FP32 matmul CPU↔GPU max diff `4.196e-05`, thermal peak 43 °C — `docs/v11.3/evidence/cuda-probe.json`. No bf16/FP8 hardware claim.
- Memory ledger 12/12; dLLM server 20/20; canvas regression 9/9; RSI selftest green; Python package test green.
- v13 agentic foundation: HF client 10/10, converter manifest 10/10, train skeleton 5/5 (fixture), agent core 10/10 — `docs/v13/PROGRESS.md`.
- Same-origin denoise canvas and scoped `read`/`inference`/`admin` bearer roles in both `hcsdllm` and `hcsbridge-rest`.

## Honest open items (not PASS)

- **A1** installers unsigned — no Authenticode certificate; SHA-256 + honest warning; SignPath for OSS prepared as plan only (`docs/v12/MASTERPLAN_V12_STABLE.md` §2).
- **A2** no clean disposable Windows VM run.
- **A3** no physical Intel GPU / phone QA; NVIDIA P4/P400 present and measured.
- **B-007** Vulkan full-model/9B halted; **B-006** WSL path infrastructure 81/1.
- **DLM-019/020/023** promotions/training owner-gated; no 9B model downloaded or trained.
- v13 W5–W8: real diffusion training needs ≥18 GiB (P4 has 8), Mobile connector/APK rebuild, Studio deep-link/tray and production signing require owner approval — `docs/v13/FAILURES.md`.
- No abliterated models loaded, built or deployed. No model download without visible consent. No CUDA-13 on Pascal. No self-signed "signature".

## Documentation map

`README.md` · `docs/STATUS_CURRENT.md` (this file) · `docs/PROOFS.md` · `docs/release/RELEASE_NOTES.md` · `docs/release/RELEASE_HISTORY.md` · `docs/v13/*` · `docs/v12/*` · `docs/v11*` · `docs/v25/*` · `docs/KNOWN_LIMITATIONS.md` · `docs/TEST_MATRIX.md`.

*Made with love by HCSMedia & timfromhcs.*
