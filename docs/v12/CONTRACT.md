# v12 CONTRACT (done = command + exit 0)

| ID | Done when | Check (exit 0 = pass) |
|---|---|---|
| C1 | Doc/version consistency at 12.0.0 | `powershell -File scripts/check-doc-consistency.ps1` + `check-version-manifest.ps1` |
| C2 | Native CPU build and tests | `cmake --build --preset windows-cpu-only && ctest --preset windows-cpu-only --output-on-failure` |
| C3 | Native Vulkan build and tests | `cmake --build --preset windows-release && ctest --preset windows-release --output-on-failure` |
| C4 | Real benchmark evidence | `hcsbench --json` with 8 kernels × CPU/P4, samples_ms, timing_source |
| C5 | Memory ledger | `python scripts/hcs_mem_budget.py selftest` (12/12) |
| C6 | Signing decision | `Get-AuthenticodeSignature` Valid OR `A1_OPEN` recorded with SHA256 |
| C7 | Online release | `gh release view v12.0.0` with assets + SHA256SUMS |
| C8 | Cloud | Vercel deployment READY with release commit |
| C9 | README current | README shows v12.0.0 + honest blockers |

Human-verified acceptance (not loopable): clean-VM UX, physical Intel GPU, phone hardware.
