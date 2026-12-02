# HCSUDA V9 Compatibility Matrix

| Dimension | Supported Tier | Evidence / Caveat |
|---|---|---|
| OS | Windows 11 x64 (`verified`), Linux CPU (`verified` in CI and locally in Ubuntu WSL) | Clean disposable Windows VM pending (A2); WSL is not a substitute for a clean installed OS. |
| CPU | x86_64 scalar + AVX2/FMA via runtime CPUID | Verified on AMD Ryzen 7 7735HS & GitHub hosted runners. |
| GPU (AMD) | Radeon 680M (RDNA 2, UMA, Vulkan 1.4.315) | `verified` via `windows-tests`, `windows-validation`, `hcsbench`. |
| GPU (Intel / NVIDIA) | `unverified` (`externally blocked` A3) | No physical hardware tested locally. |
| CUDA Source (`hcsport`) | Documented kernel subset (`verified`) | Fails closed on unsupported syntax/APIs. |
| CUDA Binaries (`CUBIN`/`SASS`) | `unsupported` | Never emulated or executed. |
