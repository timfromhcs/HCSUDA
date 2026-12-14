# V30S Failures & blockers

| ID | Status | Trigger / root cause | Attempts | Owner action / next proof |
|---|---|---|---|---|
| CI_RUST_UBUNTU_LINK | FIXED (local, E-06/E-07) | `ffi_smoke` linked `hcsuda_rt` rlib referencing `hcsShim*` unconditionally; no-shim hosts (Ubuntu CI run 48660157365) failed at link before runtime SKIP. Windows masked it (shim in build tree). | 1: cfg-gate `hcsuda_shim_linked` in build.rs + gated test + SKIP stub + `HCSUDA_NO_SHIM_LINK` repro switch + check-cfg. Verified both modes locally. | Proof remains: green Ubuntu job in V30-006/015 cloud run |
| CI_RUST_WINDOWS_CANCELLED | OPEN | Run 48660157365 windows-2022 Rust job `cancelled` (reason unknown — Q-01) | 0 | Read job log in V30-006; must end `success`, not cancelled, in final run |
| W-01 | OPEN | README (uncommitted) says V32 sweep selected 64; `docs/v32/FINAL_GATES.md` says selected 8, G8 FAIL | 0 | V30-008: decide from receipts/metrics.json, align texts |
| W-02 | OPEN | `docs/v30/STATUS.md` says branch build/mingw-portability; actual branch feat/v29-platform-lane | 0 | V30-001 ledger note (historical file; do not rewrite history silently — annotate in v30s) |
| W-03 | OPEN | STATUS_CURRENT dated 2026-12-10 predates V31/V32 work | 0 | V30-013/019 refresh on final tree |
| W-04 | OPEN | `docs/v32/STATUS.md` header IN PROGRESS vs FINAL_GATES final | 0 | V30-008 align |
| W-05 | OPEN | APK hash claims (v31 `67a14a46…` vs artifacts/ file) unverified this cycle | 0 | V30-007 re-measure/rebuild |
| W-06 | OPEN | vulkaninfo lists only Quadro P400; Tesla P4 (TCC) invisible to Vulkan | 0 | HARDWARE_PROBE documents both APIs; never claim P4 as Vulkan device |
| B-007 | HALTED (inherited) | 9B Vulkan full-model OOM crash 2026-12-09; this PC: 15.93 GiB RAM, P400 2 GiB | — | Owner: bounded memory plan + explicit approval. Tiny kernel tests allowed |
| R-03 | OPEN (inherited) | cudaLaunchKernel parity not measured | — | Optional bounded probe on Tesla P4 (Q-12) |
| A1/A2/A3 | OPEN (inherited) | Unsigned installer; no clean-VM run; no physical Intel/phone QA | — | Owner actions (§16/17 of plan) |
| SSE_BUFFERED_NOT_STREAMED | OPEN (V31-008 inherited) | REST uses Content-Length, no chunked flush callback | — | Transport refactor decision (Q-03) |
| AUTHORIZATION_GATE_MISSING | OPEN (V31-009 inherited) | No server-side side-effect tool gate | — | Q-04 owner scope |
| G8_DLM_LANG_FAIL | OPEN (V32 inherited) | Selected 8-step checkpoint EN/DE adherence 0.0 on toy fixtures | — | Q-08 owner training scope; V30-010 re-measures honestly |
| HF_BINARY_UPLOAD | BLOCKED_OWNER | V32 checkpoint binary not on HF (CLI unauthenticated; MCP base64 rejected 3×) | 3 (V32) | Owner `hf auth login` (Q-07) |
