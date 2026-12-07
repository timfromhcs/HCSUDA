# V21-010: Stable-readiness audit (2026-12-07, reference machine)

> **Scope:** full local gate battery against `main` after the V21 kernel wave
> (audit commit `a6e6d5e`), prior release `v10.2.0-rc.2` (`10134a5`).

## Gate table (G0–G13, AGENTS.md §14)

| Gate | Status | Evidence (2026-12-07) |
|---|---|---|
| G0 Repository truth | **Green** | `VERSION_MANIFEST_PASS base=10.2.0 label=10.2.0-rc.2 pyproject=10.2.0rc2`; `DOC_CONSISTENCY_PASS tests=256`; claims ledger updated with 7 honest V21 rows; `git diff --check` clean |
| G1 Build reproducibility | **Green (local+CI)** | windows-tests/cpu-only/validation/release/analyze all `8/8 CTest` locally; `linux-cpu 3/3` in WSL; hosted CI success on `7fb38f4`, `e7f4c1e`, `d4c1aba`, `72dd91d` |
| G2 Runtime correctness | **Green** | 266 unit tests 0 failed (269 selected, 3 explicit skips); ABI/lifecycle/concurrency/memory-cap suites pass |
| G3 Vulkan correctness | **Green** | `windows-validation 8/8`, zero `VUID-` lines; Radeon 680M + validation layers; 4 new V21 kernels verified vs CPU oracles |
| G4 Compiler/migration | **Green** | unchanged tested subset; agent-bench harness hardened (pytest-free oracle, interpreter probing, CMake-resolved interpreter) — `AGENT_BENCH_SELFTEST_PASS` on Windows + WSL + hosted CI |
| G5 Benchmark validity | **Green** | `BENCH_TABLE_PASS rows=8` from the 2026-12-07 raw JSONs; new `gemv_q8_0` (0.218 ms) and `dequant_q8_0` (0.276 ms) rows `verified:true`, submit+wait labelled |
| G6 AI correctness | **Green (demos labelled)** | unchanged honest labels; new fit/catalog surfaces fail closed |
| G7 UI/UX | **Green (local)** | Studio Local Setup section added; a11y/routes/keyboard/E2E suites pass; live screen-reader evidence still open |
| G8 REST/MCP | **Green** | `OPENAPI_PASS (45 paths, 8 required)`; `OPENAPI_LIVE_ROUTES_PASS covered=45/45`; MCP stdio/HTTP harness PASS |
| G9 Packaging | **Green (rc.2 artifacts)** | `SETUP_EXE_PASS` both installers (`desktop_shortcuts=4`, user data preserved, system files unchanged); wheel `WHEEL_SMOKE_PASS 10.2.0-rc.2`; V21 APK rebuild `APK_BUILD_PASS` |
| G10 Supply chain | **Green (non-signature)** | `SECRET_SCAN_PASS (544 tracked files)`; SBOM updated; installers remain **unsigned** (A1) |
| G11 Hardware matrix | **Partial (unchanged)** | AMD UMA + CPU verified; Intel/NVIDIA physically unverified (**A3**); no clean-VM run (**A2**) |
| G12 Reliability | **Green (bounded)** | crash/corrupt-recovery, cancel/queue bounds, bounded soak unchanged; download-jobs race fixed this wave |
| G13 Documentation/evidence | **Green** | V21 masterplan (3 research rounds), closed-format protocol, ADR-V21-001, checkpoints, claims ledger, fresh screenshots unchanged from V13 baseline |

## Stable-tag decision

- Everything locally testable is green; **A1 (Authenticode), A2 (clean VM), A3 (Intel/NVIDIA),
  physical Android device** remain owner-blocked exactly as recorded in
  `docs/release/EXTERNAL_BLOCKERS.md`.
- Per contract §14 the stable `v10.2.0` tag **requires owner sign-off or a documented exception**
  for A1–A3. The agent does not self-declare stable. Recommended next artifact when the owner
  approves: `v10.2.0-rc.3` carrying the V21 wave, then stable upon A1–A3 resolution/exception.

## Residual risks found during the audit

1. `hcs_ui_routes`/`hcs_ui_keyboard` are flaky under parallel CTest (browser contention) — pass
   serially; tracked as a known test-infra limitation, not a product defect.
2. Download-jobs race (cancel vs auto-fail) is now covered by a determinism-tolerant test.
3. `OPENAPI_PASS (45 paths)` — the README OpenAPI count line was reconciled in this wave.
