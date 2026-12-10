# v12 PROGRESS (session log and gate results)

- 2026-12-10: Research (2+3 rounds) and `MASTERPLAN_V12_STABLE.md` + 3-file loop docs written.
- W0 PASS: ledger files exist, `git diff --check` exit 0.
- W1 PASS: `DOC_CONSISTENCY_PASS version=12.0.0 tag=v12.0.0`, `VERSION_MANIFEST_PASS`.
- W2/W3 PASS: MSVC `windows-cpu-only` 14/14, `windows-release` 15/15; real `hcsbench --json --reps 30 --warmup 5` CPU (wall clock) and Vulkan P400 (`--gpu-time`, gpu_timestamp), raw JSON in `docs/v12/evidence/`.
- W4 OPEN: A1 unsigned — SignPath plan documented, no production certificate yet.
- W5 PARTIAL: memory ledger selftest green previously; P4 calibration documented via torch probe (v11.3).
- W6 PASS: same-origin canvas + scoped REST roles from v11.5 built into v12; CTest green.
- W7/W8 OPEN: clean VM (A2), Intel GPU (A3) — owner gates.
- W9 pending: release + cloud + README.
- W9 PASS: v12.0.0 stable release with assets + SHA256SUMS, cloud deployment READY, README current. See `docs/release/RELEASE_HISTORY.md` and `docs/STATUS_CURRENT.md` for the current v13.0.0 state. Historical v12 file kept for provenance.
