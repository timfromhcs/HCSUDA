# V34 Status — execution ledger (plan: AGENTS_HCSUDA_V34.md)

```text
UTC: 2026-12-14
branch: feat/v29-platform-lane (V30/V33 uncommitted work included)
```

| Package | Status | Evidence |
|---|---|---|
| V34-000 Screenshots/server proof | PARTIAL | Studio GetStarted check proven in browser ("Ready on Quadro P400… 1.84 GiB"); screenshot `docs/screenshots/v30s/studio-getstarted-checked.png` SHA `E1C46971…`. ModelHub shot shows dQwen tree 502 — QA bug found & fixed (direct safetensors download), retake pending rebuild |
| V34-001 Docker GPU smoke | DONE (CPU) / BLOCKED (GPU) | Daemon 29.7.2 started; CPU container `DOCKER_CPU_OK` exit 0; `--gpus all` fails `nvml error: unknown error` exit 125 (Tesla P4/TCC under WSL2). `Dockerfile.lkm` shipped |
| V34-002 CUDA RE probe | DONE | `docs/v34/CUDA_RE_PROBE.md`: P4 cc6.1 TCC, matmul max diff 3.81e-05, sm_61 allowlists C++/Rust; no toolkit/nvcc on host; R-03 stays OPEN narrowed |
| V34-003 Codex density | DONE (code) | Compact-density CSS extended (flat/mono IDE); retake screenshots pending final rebuild |
| V34-004 Android browser tool | DONE (code) | `LocalTools.web()` title+links extraction, opt-in retained; APK rebuild pending; AVD proof pending boot |
| V34-005 Termux shell proof | PENDING | AVD boot in progress |
| V34-006 Own fine-tuning | DONE — measured better | `docs/v34/TRAINING_RESULT.md`: held-out 3.462565 → 1.523570 (240 iters), beats V32 2.956753; adapter SHA `2769d55f…` in `artifacts/v34/` (gitignored) |
| V34-007 Unified parity | DONE | `docs/v34/PARITY.md`: PARITY_PASS for C++/CPU, Vulkan, Rust-FFI, C-ABI on measured kernels |
| V34-008 Final gates + README | PENDING | after APK/C++ rebuilds + AVD |
| V34-009 PR + merge | PENDING | branch push is the next cloud proof |
| V34-010 Release 17.0.0 | PENDING | owner-authorized in V33 plan; tag after merge |

Research: 4 rounds via Browse/Chrome 2026-12-14 (plan §2). Halts unchanged: B-007, A1/A2/A3, R-03.
