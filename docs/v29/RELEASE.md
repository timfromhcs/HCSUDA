# V29 Release proof — v16.0.2 Linux CI patch

Published stable release `v16.0.2`; tag/release created from commit `73774cbe66a3cb5188e4638e5c9b670db1f57720`. Previous stable: v16.0.1.

| Field | Value |
|---|---|
| Version | 16.0.2 in CMake, header, Python, Rust, SBOM, CITATION, README |
| Fixes | Windows CI torch-free fallback (v16.0.1) + Linux CI preinstalled toolchain (v16.0.2) |
| Toolchain | MinGW GCC 16.2.0, CMake 4.4.4, Python 3.11.9 locally; hosted Python 3.14.10 uses stdlib fallback |
| Determinism | `SOURCE_DATE_EPOCH=1796938000` for the final build; repeat-build proof inherited from V28/V29 with the same setting pattern |
| CTest | 19/19 with `HCS_DLM_RUNTIME_FORCE_STDLIB=1`, EXIT=0 |
| Asset 1 | `HCSUDA-v16.0.2-Setup-x64-MinGW-VulkanCPU.exe` SHA-256 `796ebd9e56aca8255c8646b3563f61e9a3ef3d0393a94613a1b77b5f973770e4` |
| Asset 2 | `hcsuda-16.0.2-py3-none-any.whl` SHA-256 `764dbeb5cc12f0994c6edaaf6b2ddf0327cb64a851311f4e2502bb84df58f732` |
| Checksums | `SHA256SUMS-v16.0.2.txt` + per-asset `.sha256` sidecars |
| Rollback | previous stable v16.0.1 assets remain published and verifiable |

Verification commands: `gh release view v16.0.2`, `gh release download v16.0.2`, `git rev-parse main origin/main HEAD`, `git rev-list -n 1 v16.0.2`, `vercel_get_alias`, HTTP 200 fetch, and hosted CI green for both `windows-tests` and `linux-cpu`.

Inherited blockers remain documented: A1/A2/A3, B-006, B-007, R-03, Q-NEW-01.

*Made with love by HCSMedia & timfromhcs.*
