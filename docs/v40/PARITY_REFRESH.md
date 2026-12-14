# V40 Parity Refresh — 2026-12-14 (same-day re-runs, pointers to primary evidence)

| Surface | Fresh run today | Result |
|---|---|---|
| C++ CPU (oracle) | `hcsbench --device 1` (docs/v30s/bench/device1-20261214.json) | 24 kernels verified |
| Vulkan Quadro P400 | `hcsbench --device 0` (vulkan-p400-20261214.json) | 24 kernels verified |
| Rust FFI → shim → Vulkan | `cargo test -p hcsuda-rt --test ffi_smoke` | `ffi_smoke PASS backend=vulkan n=64` (delay-load fix, no PATH needed) |
| Rust PTX (sm_61 corpus) | `cargo test -p hcsuda-ptx` | **13 passed** (V38 expansion: mov alias + sm_61 multi-op chain) |
| C ABI smoke | CTest `hcs_c_abi_smoke` in 23/23 runs | Passed |
| CUDA (Tesla P4, torch) | matmul CPU-vs-CUDA probe (V34) | max diff 3.81e-05 FP32; R-03 remains narrowed-open |

Verdict: PARITY_PASS stands for the four HCSUDA surfaces on the measured kernel set.
Full primary evidence: `docs/v34/PARITY.md` + `docs/v30s/BENCHMARKS.md` (raw JSON).
