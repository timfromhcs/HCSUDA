# V34 CUDA Reverse-Engineering Probe — this setup, user-mode only (2026-12-14)

Scope guard: no driver/BIOS/pagefile/system changes; no nvcc (not installed);
no CUBIN/SASS claim. Everything below is read-only probing + driver-API execution
through torch 2.7.1+cu126 (`.venv-cuda-pascal`).

## Inventory (measured)
- Tesla P4: cc 6.1 (Pascal), TCC mode, 7680 MiB, driver 582.78 / CUDA 13.0 (`nvidia-smi`)
- Quadro P400: 2048150 MiB WDDM, display device, Vulkan 1.4.312 (`vulkaninfo`)
- CUDA toolkit directory `C:\Program Files\NVIDIA GPU Computing Toolkit\CUDA`: **absent**;
  `nvcc` not in PATH ⇒ `.cu` compilation is not possible on this machine today.

## Parity measurements (torch, seed 7)
| Probe | Result |
|---|---|
| matmul 256×256×256 FP32, CPU vs Tesla P4 | max_abs_diff **3.81e-05**, mean_abs_diff 3.61e-06 (FP32 accumulation ordering; a 1e-5 bound fails, 1e-4 passes) |
| vecadd-sum 1M elements | CPU 1048602.875 vs CUDA 1048603.0, diff 0.125 (reduction ordering over 1M terms) |

## PTX target allowlists (code inspection)
- C++: `src/translation/ptx_experimental/ptx_import.cpp:154` accepts `sm_61` (Pascal), `sm_70`, `sm_75`, …
- Rust: `crates/hcsuda-ptx/src/lib.rs:227` rejects targets other than the allowlist incl. `sm_61`;
  `crates/hcsuda-ptx/tests/parity.rs` proves `sm_61` import works (green in workspace tests).

## R-03 status after V34
`cudaLaunchKernel` execution through our own launcher remains **unmeasured** (no toolkit).
What is now measured: driver-level CUDA execution on the P4 via torch with FP32 diffs above.
R-03 stays OPEN with this narrower evidence; it is not re-labelled PASS.

## Docker GPU (see also FAILURES)
Docker Desktop 29.7.2 (WSL2) starts; CPU containers run (`DOCKER_CPU_OK`).
`docker run --gpus all nvidia/cuda:12.4.1-base-ubuntu22.04 nvidia-smi` fails:
`nvidia-container-cli: detection error: nvml error: unknown error` (exit 125) —
Pascal/TCC card under WSL2 GPU-PV is not detectable by the container runtime here.
Recorded as blocker `DOCKER_GPU_NVML`; `Dockerfile.lkm` ships the declarative lane.
