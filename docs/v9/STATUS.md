# HCSUDA V9 Status

- **UTC Timestamp:** `2026-12-01T13:41:00Z`
- **Europe/Berlin Timestamp:** `2026-12-01T14:41:00+01:00`
- **Branch:** `feat/v9-phase0`
- **Baseline SHA:** `87991ca5016c458242a7231e957817cbfee52d76` (`main`)
- **Work Items Completed:**
  - `V9-001`..`V9-019`: Phases 0–6 complete (`226/228` tests, `windows-validation` zero errors, REST/MCP/SDK `sdk=1.27.2`, `v9` baselines with `timing_mode`).
  - `V9-020`..`V9-023`: Phase 7–9 `v9.0.0-rc.1` release candidate built across all 5 CMake presets (`windows-tests`, `windows-release`, `windows-cpu-only`, `windows-validation`, `windows-analyze`), `hcsuda-9.0.0rc1-py3-none-any.whl`, `HCSUDA-Setup-x64.exe` (`39c66a1845106072a2e1a20e98ac7225fea26d83df7ede376da0250bdbde7f1a`), `ARTIFACT_PASS`, `INSTALLER_TEST_PASS`, `UPGRADE_TEST_PASS`.
- **External Blockers:** A1 (OV/EV Authenticode certificate), A2 (disposable clean Windows 11 VM), A3 (physical Intel/NVIDIA GPU hardware). Per `AGENTSv9.md` §0.2, `v9.0.0-rc.1` is produced rather than labeling `V9.0.0 Stable` before owner sign-off / A1–A3 resolution.
