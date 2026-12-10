# HCSUDA — current honest status (2026-12-10)

This is the single source of truth for the **current** state. Older per-version ledgers remain historical evidence; if they contradict this file, this file wins.

## Release

| Item | Value |
|---|---|
| Stable release | **v13.0.0** (`prerelease: false`, published 2026-12-10) |
| Assets | `HCSUDA-v13.0.0-Setup-x64-CPU.exe` SHA-256 `2d8513eb15898cc733f981af0d6790f9bcd980608b6dc1b4faf97ea53c19a513`; `HCSUDA-v13.0.0-Setup-x64-Vulkan.exe` SHA-256 `e94a9165445dfd50d1e9d45b9639633e030a214f72a29b340ce70bfcbb689528`; `hcsuda-13.0.0-py3-none-any.whl` SHA-256 `e7109ccacfbbbd29dcf675ac860d948e900dc58a8b8621e0e6239220a5f46d68`; per-artifact `.sha256` + `SHA256SUMS-v13.0.0.txt` |
| main | `768214bbd827658d490af5fc24cfce685d81bc6d` |
| Cloud | Vercel `dpl_FPM8eZviHG5hupxfntjq3V7of2Jn` **READY**, production, alias `hcsuda-webgpu-demo.vercel.app`, source = final `main` commit. This is a standalone WebGPU/WASM demo, **not** the native runtime. |
| Version | 13.0.0 in header/CMake/pyproject/PyInit/README; `DOC_CONSISTENCY_PASS`, `VERSION_MANIFEST_PASS`, `SECRET_SCAN_PASS` (651 files), `git diff --check` exit 0 |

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
