# HCSUDA `v10.0.0` — stable release record

Published 2026-12-04 from `main`. First **stable** (non-prerelease) release of the 10.x line, built on
the V13 UI/UX modernization. This is the release-of-record for the stable tag.

## Identity

| Item | Value |
|---|---|
| Tag | `v10.0.0` (GitHub **latest**, not a prerelease) |
| Product / ABI / wheel | `10.0.0` / `1` / `hcsuda-10.0.0-py3-none-any.whl` |
| Build presets | `windows-release` (Vulkan) and `windows-cpu-only` (CPU), config **Release** |
| Toolchain | MSVC 19.44, CMake 4.4.0, Windows 11 x64 |
| Reference device | AMD Ryzen 7 7735HS + Radeon 680M (Vulkan 1.4.315), CPU-only |

## Artifacts and digests (SHA-256)

| Artifact | SHA-256 |
|---|---|
| `HCSUDA-v10.0.0-Setup-x64-Vulkan.exe` (= `HCSUDA-Setup-x64.exe` alias) | `d34db71a5960b9974e79b71410cba7e3cfb9d616b1a57e3a93453ed1dea29854` |
| `HCSUDA-v10.0.0-Setup-x64-CPU.exe` | `7e30b5d30ac9baf00910f34260d1f92ce9dcffd966353d2da3329a49b0786f16` |
| `hcsuda-10.0.0-py3-none-any.whl` | `656e2c1ce71b2f05fd3f5fdcfa35ae5932a18b564ecea2a17fed26d447ea4c0e` |
| `SHWTY-Mobile-v10.0.0.apk` | `250c166a420415525f69f5f2fb39572903a306907f6519cb51ef259b0133d499` |

Consolidated: `artifacts/SHA256SUMS-v10.0.0.txt`. SBOM: `docs/release/sbom.json` (CycloneDX 1.5).
The installers are **unsigned**; SHA-256 is the integrity mechanism (A1 open).

## Gates run for this release (all Exit 0)

- `VERSION_MANIFEST_PASS base=10.0.0 label=10.0.0 pyproject=10.0.0`
- `DOC_CONSISTENCY_PASS version=10.0.0 tag=v10.0.0 tests=248/251`
- `BENCH_TABLE_PASS rows=8`
- `SECRET_SCAN_PASS` · `check_supply_chain.py` clean (`sbom_components=5`)
- `ARTIFACT_PASS sha256=d34db71a5960b997 bytes=2976256 imports_checked=True`
- `INSTALLER_TEST_PASS` (user data preserved, Vulkan loader untouched)
- UI contract suites on the same source: a11y 19, routes 9/9, keyboard 40, E2E 12 workflows
- Android emulator (API 35): `SELFTEST_PASS`, answer `Hello! How can I help you today?`

## Honest boundaries (unchanged, externally blocked)

A1 Authenticode, A2 clean disposable Windows-11 VM, A3 physical Intel/NVIDIA GPU, A4 physical
Android device, A5 licensed diffusion/training weights. These are owner-known exceptions recorded
in `docs/release/EXTERNAL_BLOCKERS.md`; the release is marked stable by explicit owner decision
while they remain open, and no measurement is fabricated to hide them.

## Publish commands

```powershell
git tag -a v10.0.0 -m "HCSUDA 10.0.0 stable"
git push origin v10.0.0
gh release create v10.0.0 --latest --title "HCSUDA v10.0.0" --notes-file docs\release\RELEASE_NOTES.md `
  artifacts\HCSUDA-v10.0.0-Setup-x64-Vulkan.exe artifacts\HCSUDA-v10.0.0-Setup-x64-Vulkan.exe.sha256 `
  artifacts\HCSUDA-v10.0.0-Setup-x64-CPU.exe artifacts\HCSUDA-v10.0.0-Setup-x64-CPU.exe.sha256 `
  artifacts\hcsuda-10.0.0-py3-none-any.whl artifacts\hcsuda-10.0.0-py3-none-any.whl.sha256 `
  artifacts\SHWTY-Mobile-v10.0.0.apk artifacts\SHWTY-Mobile-v10.0.0.apk.sha256 `
  artifacts\SHA256SUMS-v10.0.0.txt docs\release\sbom.json
```
