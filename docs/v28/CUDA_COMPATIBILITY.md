# V28.1 CUDA compatibility — conservative contract (2026-12-10T22:08Z)

Evidence: live `nvidia-smi`, `docs/v28/HARDWARE_PROFILE.json`, `docs/compatibility/cuda-api-matrix.md`, Rust/C++ PTX importer code, NVIDIA CUDA 13.0 release notes, PyTorch support table, HIPIFY/ZLUDA/SCALE upstream docs.

## Pins and accepted sources

| Item | Value |
|---|---|
| GPUs | Tesla P4 cc 6.1, 7680 MiB, driver 582.78; Quadro P400 cc 6.1, 2048 MiB, same driver |
| CUDA toolkit | no local `nvcc`; textual PTX target `sm_61` is accepted since V27 in both importers |
| CUDA 13 boundary | NVIDIA removes offline compilation/libraries for <CC7.5 (Maxwell/Pascal/Volta); last toolkit for sm_61 is CUDA 12.9; R580 driver LTS to mid-2028 |
| PyTorch | 2.7.1+cu126 in `.venv-cuda-pascal`; cu128 builds drop Pascal; no upgrade, no community wheel |
| llama.cpp | b13099 pin; a CUDA 12.x build is required for sm_61; CUDA 13-only builds are out of scope |
| PTX ops | C++ 8 FP32 opcodes; Rust 8 FP32 after V27 removed three mis-emitted integer opcodes |
| CUBIN/SASS | unsupported permanently; `hcsport --inspect` is metadata only |
| Atomics / tensor cores / inline PTX | unsupported in HCSIR path; fail closed |
| `nvcuda.dll` proxy | "Never" in `cuda-api-matrix.md:34`; no ZLUDA/HIPIFY/SCALE integration |

## R-03 blocker (unchanged)

`cudaLaunchKernel` is absent; `cudaDeviceSynchronize`, `cudaGetLastError`, `cudaPeekAtLastError` and `cuCtxSynchronize` are always-success stubs. `mapResult` exists but is not wired to launch results. Closing it requires a dispatch mapping plus negative FFI tests; no machine-risking GPU run is authorised. Status: **BLOCKED**, not PASS.

## Portability-layer decisions (web-backed)

- HIPIFY is source-to-source only: `hipify-perl` regex vs `hipify-clang` AST; neither translates inline PTX, hard-coded warp size 32 or build scripts. Use `--examine` first and numeric validation; HCSUDA does not claim HIP/ROCm support.
- ZLUDA targets AMD RX 5000+ only, no Intel currently, preview builds, no legal certainty from the project licence alone, DLL injection. Out of scope.
- SCALE/SYCL source migration is a reference for Intel, not a claimed HCSUDA backend; A3 physical Intel QA remains owner-gated.
- dQwen3.5 needs cu128/Triton; Triton is broken pre-Volta, so CPU-oracle remains the only local DLM numerical reference (Q-NEW-03).

`last_reviewed: 2026-12-10T22:08Z` · `commit: 08fe43d` · `next_single_action: R-03 dispatch mapping + negative FFI tests (owner/hardware gate)`
