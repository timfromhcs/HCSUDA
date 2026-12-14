# V34 Unified Parity — C API = Rust = Vulkan = CPU (2026-12-14)

One operation class (vecadd_f32 n=64..1M + matmul 256³) across four surfaces.
Oracle rule: CPU backend is the reference; others must match within test tolerances
(`ffi_smoke` asserts |diff| < 1e-5 on vecadd outputs).

| Surface | Command | Result |
|---|---|---|
| C++ CPU (oracle) | `hcsbench --json --device 1 --reps 30 --warmup 5` | 24 kernels `verified:true`, raw JSON `docs/v30s/bench/device1-20261214.json` |
| Vulkan Quadro P400 | `hcsbench --json --device 0 --reps 30 --warmup 5` | 24 kernels `verified:true`, raw JSON `docs/v30s/bench/vulkan-p400-20261214.json` |
| Rust FFI → shim → Vulkan | `cargo test -p hcsuda-rt --test ffi_smoke` (PATH incl. shim dir) | `ffi_smoke PASS backend=vulkan n=64`, devices=2 (2026-12-14) |
| Rust FFI no-shim (CI/hosted) | `HCSUDA_NO_SHIM_LINK=1 cargo test -p hcsuda-rt --test ffi_smoke` | honest SKIP stub, exit 0 (V30-002 fix) |
| C ABI smoke | ctest `hcs_c_abi_smoke` (windows-release + cpu-only) | Passed in full CTest runs 23/23 and 22/22 |
| Rust workspace | `cargo test --workspace`, clippy `-D warnings`, `fmt --check` | Exit 0 (2026-12-14) |
| CUDA (Tesla P4, torch) | matmul 256³ CPU vs CUDA | max_abs_diff 3.81e-05 FP32 (see CUDA_RE_PROBE.md; separate from the four-surface table above) |

Verdict: **PARITY_PASS for the four HCSUDA surfaces** on this machine for the measured
kernel set. CUDA-torch parity is recorded separately and does not claim `cudaLaunchKernel`
execution (R-03 remains open, narrowed).
