# HCSUDA — current honest status (2026-12-10)

This is the single source of truth for the **current** state. Older per-version ledgers remain historical evidence; if they contradict this file, this file wins.

## Release

| Item | Value |
|---|---|
| Stable release target | **v16.0.1 hardened CI patch** (tag/assets after V29 gates) · previous stable v16.0.0 |
| Assets (final V29 build) | `HCSUDA-v16.0.1-Setup-x64-MinGW-VulkanCPU.exe` SHA-256 `cddd6d3bbf0953c3869cf69d5b883a3d0fd4f90edefea9364f5a33e810ae3085`; `hcsuda-16.0.1-py3-none-any.whl` SHA-256 `f9ffe9846d064a96af2f031360faad1bc52da49e5fe221e87e834404dd06721b`; `SHA256SUMS-v16.0.1.txt`. Repeat build with `SOURCE_DATE_EPOCH=1796935000` produced the same installer hash twice. |
| Assets (final V28 build) | `HCSUDA-v16.0.0-Setup-x64-MinGW-VulkanCPU.exe` SHA-256 `7b971527036ca309b9284c25debf2027fe85acc100ae2eb17066302226535ba9`; `hcsuda-16.0.0-py3-none-any.whl` SHA-256 `cd765dbb621b16a79dc967357ffe056f6c5897875ce953a717154b0b3e9a0c38`; `SHA256SUMS-v16.0.0.txt`. Repeat build with `SOURCE_DATE_EPOCH=1796934000` produced the same installer hash twice. |
| Assets | `HCSUDA-v15.0.0-Setup-x64-MinGW-VulkanCPU.exe` SHA-256 `916d00d53caacf5c4f1354347cbeeee3d6514cf515e4e8ed122b9276d8d78109`; `hcsuda-15.0.0-py3-none-any.whl` SHA-256 `040461f3991846cea13b376418918f63058fd2af99338bba9816be89aa224830`; `SHA256SUMS-v15.0.0.txt`. Single MinGW installer contains CPU + Vulkan backends; separate MSVC variants were not rebuilt in this session. |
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
