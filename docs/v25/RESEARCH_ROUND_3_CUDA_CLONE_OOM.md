# Research Round 3 — CUDA-to-Win clone, OOM protection, toolchain (V25.2, 2026-12-10)

| Source | Finding | Decision |
|---|---|---|
| CUDA 13 release notes + NVIDIA architecture blog | Pascal (sm_61) offline compilation removed in 13.x; 12.9 apps keep running | pin CUDA 12.9; driver 582.78 untouched |
| PyTorch RFC #190385 + compatibility matrix | cu126 wheels support Python 3.9–3.12; torch 2.7.1+cu126 carries sm_6x; cu128+ drops Pascal | dedicated Python 3.11 venv, verify real `torch.cuda` op |
| Pascal Survival Guide (SHA `528c2dcb…`) | frozen matrix; scripts fail loudly on cu128+ wheel; never touch driver | pin + verify-real-kernel pattern; SBOM per pin |
| llama.cpp issues #30235/#32229 + sm61 fork | `I=64→128` `upstream-reported +12% pp512`; `GGML_CUDA_DISABLE_FUSION=1`; fork ~40% microbatch | build stock pinned b13099 first; measure; patches separate packages |
| ZLUDA v6 blog | improved Windows, alpha quality | keep opt-in external interop; never bundle/claim |
| VUDA/chipStar/clspv/triton-windows | research-only | HCSIR→GLSL→SPIR-V stays supported route; no CUBIN/SASS |
| HCSUDA `hcsuda_cuda_compat.h` | no `cudaLaunchKernel`; always-success sync/error stubs; no fabricated CC | explicit gated launch path + real status propagation |
| HCSUDA PTX importer C++/Rust | allowlist lacks sm_61; C++ 8 FP32 opcodes, Rust +3 integer → parity gap | add sm_61 tested subset; restore parity; never CUBIN/SASS |
| B-007 + adapter proposal | full-offload 5.63 GB teacher crashed old PC; need budget preflight, `no_alloc`, `HCS_E_OUT_OF_MEMORY` | generalise Memory Budget Ledger; B-007 stays halt |
| PyTorch allocator docs / NIM | `expandable_segments:True` reduces fragmentation | scoped to venv launcher only; document incompatibility |
| UI/doc audit (repo + `hcs_ui_keyless_check.py` 17/17) | install/keyless already implemented; `--token` on cmdline; double confirm; no cancel; count drift 34/37/45/46 paths, 19/22 a11y | UX/docs packages: one confirm, cancel, token via stdin, regenerate counters, Model-Hub E2E |

**V25-R3 decision:** source-migration runtime, never binary/ABI fake. Clone upgrades: `sm_61` allowlist, real launch/status, C++/Rust parity, shared Memory Budget Ledger, documented discrete-GPU capability. No driver/pagefile/BIOS/global-env changes.

*Made with love by HCSMedia & timfromhcs.*