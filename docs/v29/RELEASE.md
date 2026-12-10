# V29 Release proof — v16.0.1 patch

Tag/release created from the final commit after the gates below passed. Previous stable: v16.0.0.

| Field | Value |
|---|---|
| Version | 16.0.1 in CMake, header, Python, Rust, SBOM, CITATION, README |
| Toolchain | MinGW GCC 16.2.0, CMake 4.4.4, Python 3.11.9 (hosted CI 3.14.10 also supported via stdlib fallback) |
| Repeat build | `SOURCE_DATE_EPOCH=1796935000`, installer SHA-256 `cddd6d3bbf0953c3869cf69d5b883a3d0fd4f90edefea9364f5a33e810ae3085` twice |
| CTest | 19/19 targets with `HCS_DLM_RUNTIME_FORCE_STDLIB=1` (16 passed, 3 explicitly Skipped) |
| Asset 1 | `HCSUDA-v16.0.1-Setup-x64-MinGW-VulkanCPU.exe` SHA-256 `cddd6d3bbf0953c3869cf69d5b883a3d0fd4f90edefea9364f5a33e810ae3085` |
| Asset 2 | `hcsuda-16.0.1-py3-none-any.whl` SHA-256 `f9ffe9846d064a96af2f031360faad1bc52da49e5fe221e87e834404dd06721b` |
| Checksums | `SHA256SUMS-v16.0.1.txt` plus per-asset `.sha256` sidecars |
| Rollback | previous stable v16.0.0 assets (`7b971527…`, `cd765dbb…`) remain published and verifiable |

Verification commands: `gh release view v16.0.1 --json tagName,isPrerelease,assets`, `gh release download v16.0.1`, `git rev-parse main origin/main HEAD`, `git rev-list -n 1 v16.0.1`, `vercel_get_alias`, HTTP 200 fetch of the alias, and the hosted CI workflow for the release commit.

Inherited blockers remain documented: A1/A2/A3, B-006, B-007, R-03 and Q-NEW-01.

*Made with love by HCSMedia & timfromhcs.*
