# V28 Release proof — v16.0.0 (historical)

> Superseded by published stable `v16.0.2`; current release proof is `docs/v29/RELEASE.md`.

> State at the release commit: gates measured, assets built from the final tree, SHA256SUMS generated. The tag/release and cloud deployment are created from this exact commit; verify with `gh release view v16.0.0` and `vercel_get_alias`.

## Final inputs

| Field | Value |
|---|---|
| Version | 16.0.0 everywhere including CITATION, SBOM, Cargo, README |
| Commit | the tagged commit, verify with `git rev-list -n 1 v16.0.0` |
| Last stable before this release | v15.0.0 (`cda945f`) |
| Toolchain | MinGW GCC 16.2.0, CMake 4.4.4, Python 3.11.9, Rust GNU 1.100.1, torch 2.7.1+cu126 |
| Reproducibility | `SOURCE_DATE_EPOCH=1796934000`; installer SHA-256 `7b971527036ca309b9284c25debf2027fe85acc100ae2eb17066302226535ba9` in two independent clean builds, 7,910,814 bytes both times |

## Assets and checksums

| Asset | SHA-256 |
|---|---|
| `HCSUDA-v16.0.0-Setup-x64-MinGW-VulkanCPU.exe` | `7b971527036ca309b9284c25debf2027fe85acc100ae2eb17066302226535ba9` |
| `hcsuda-16.0.0-py3-none-any.whl` | `cd765dbb621b16a79dc967357ffe056f6c5897875ce953a717154b0b3e9a0c38` |
| per-asset `.sha256` sidecars + `SHA256SUMS-v16.0.0.txt` | generated after the final build |

A single MinGW installer contains CPU + Vulkan backends; separate MSVC variants were not rebuilt in this session.

## Gate evidence

All repo gates, Rust suite, CTest 19/19, synthetic diffusion training test, SWE-local and Agent-Bench v2 selftests were measured on this tree with exit codes in `EVIDENCE_INDEX.md`. G-HONESTY retains A1/A2/A3, B-006/B-007, R-03, Q-NEW-01 and the three explicit UI skips.

## Verification commands

```powershell
gh release view v16.0.0 --json tagName,isPrerelease,assets
gh release download v16.0.0 --dir <temp>
Get-FileHash <assets> -Algorithm SHA256
git rev-parse main origin/main HEAD
git rev-list -n 1 v16.0.0
```

Cloud: deploy `webgpu-demo` from the release commit, then `get_alias` must show that deployment id and an HTTP 200 fetch of `https://hcsuda-webgpu-demo.vercel.app/`.

## Rollback note

Rollback is to the previous stable tag `v15.0.0` and its verified assets (`HCSUDA-v15.0.0-Setup-x64-MinGW-VulkanCPU.exe` SHA-256 `916d00d53caacf5c4f1354347cbeeee3d6514cf515e4e8ed122b9276d8d78109`, wheel `040461f3991846cea13b376418918f63058fd2af99338bba9816be89aa224830`) and the previous cloud deployment. No published tag or asset is overwritten.

*Made with love by HCSMedia & timfromhcs.*
