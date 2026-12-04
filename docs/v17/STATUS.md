# HCSUDA V17 — Status (Release v10.1.0) — ABGESCHLOSSEN

| Schritt | Status |
|---|---|
| Version-Bump 10.0.0→10.1.0 (Header/CMake/Python/Android) | ✅ |
| Installer Vulkan (Release) `2a961f56…` | ✅ |
| Installer CPU (Release) `ebdd26a7…` | ✅ |
| Wheel 10.1.0 `25d91416…` | ✅ |
| APK 10.1.0 `ea207f8a…` | ✅ |
| Digests + SHA256SUMS-v10.1.0 + SBOM | ✅ |
| Gates (version-manifest, doc-consistency, bench, secrets, supply-chain, artifact, installer) | ✅ alle grün |
| Commit/Merge/Tag/Push | ✅ `c451ae1`, Tag `v10.1.0` |
| GitHub-Release `v10.1.0` (Latest, kein Pre-Release, 10 Assets) | ✅ |
| Hosted CI 9/9 | ✅ |

## Log

- 2026-12-04: Version auf 10.1.0 gebumpt; Release-Builds gestartet.
- 2026-12-04: Installer/Wheel/APK gebaut, Digests + `SHA256SUMS-v10.1.0.txt` + SBOM aktualisiert.
- 2026-12-04: Gates grün — `VERSION_MANIFEST_PASS base=10.1.0`, `DOC_CONSISTENCY_PASS version=10.1.0 tag=v10.1.0`,
  `BENCH_TABLE_PASS rows=8`, `SECRET_SCAN_PASS`, Supply-Chain clean, `ARTIFACT_PASS sha256=2a961f56`,
  `INSTALLER_TEST_PASS`.
- 2026-12-04: Commit/Merge/Tag/Push (`c451ae1`, `v10.1.0`); GitHub-Release **Latest, kein Pre-Release**:
  <https://github.com/timfromhcs/HCSUDA/releases/tag/v10.1.0>; Hosted CI 9/9 grün.
