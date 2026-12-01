# HCSUDA V9 Status

- **UTC Timestamp:** `2026-12-01T13:25:00Z`
- **Europe/Berlin Timestamp:** `2026-12-01T14:25:00+01:00`
- **Branch:** `feat/v9-phase0`
- **Baseline SHA:** `87991ca5016c458242a7231e957817cbfee52d76` (`main`)
- **Work Items Completed:**
  - `V9-001`..`V9-005`: Phase 0 durable docs, 80/10/10 record split, `HCSQ8V1` distinction, version-manifest gate, Studio UI branding.
  - `V9-006`..`V9-008`: Phase 1.1–1.2 C ABI audit + `abi_null_handles_and_struct_sizes_fail_closed` + `concurrent_cpu_contexts_and_thread_local_errors_are_isolated` (`225/227`).
  - `V9-009`..`V9-010`: Phase 1.3–1.4 `windows-validation` (`VK_LAYER_KHRONOS_validation`, zero errors, `225/227`).
  - `V9-011`..`V9-013`: Phase 2 HCSIR/`hcsport`/PTX audit + `translate_rejects_warp_intrinsics_and_cublas_calls` (`226/228`).
  - `V9-014`..`V9-016`: Phase 3 `hcsbench` `"timing_mode":"wall_clock_submit_and_wait"`; `v9` baselines captured.
  - `V9-017`..`V9-019`: Phase 4–6 REST/MCP/SDK (`sdk=1.27.2`), OpenAPI (`21 paths`), `hcsinfer probe`, `hcsuda train-scratch --arch moe`, `UI_TEST_MATRIX.md` & `RELEASE_GATES.md` updated.
- **External Blockers:** A1 (OV/EV Authenticode certificate), A2 (disposable clean Windows 11 VM), A3 (physical Intel/NVIDIA GPU hardware).
- **Next Single Work Item:** Phase 7–9 (`V9-020`) — Bump to `9.0.0-rc.1` (or `9.0.0` release candidate), run all 5 CMake presets + installer/upgrade tests + Python wheel, and open PR / merge to `main` if owner approves.
