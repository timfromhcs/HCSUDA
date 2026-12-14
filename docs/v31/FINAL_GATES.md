# V31 Final gates — consolidated run 2026-12-11T16:45Z

| Gate | Command | Result |
|---|---|---|
| Doc consistency | `powershell -File scripts/check-doc-consistency.ps1` | `DOC_CONSISTENCY_PASS version=16.0.2 tests=256` |
| Version manifest | `powershell -File scripts/check-version-manifest.ps1` | `VERSION_MANIFEST_PASS base=16.0.2` |
| Secret scan | `powershell -File scripts/check-secrets.ps1` | `SECRET_SCAN_PASS (761 tracked files)` |
| OpenAPI | `powershell -File scripts/check-openapi.ps1` | `OPENAPI_PASS (47 paths, 8 required endpoints)` |
| CTest | `ctest --test-dir build/windows-release -C Release --output-on-failure` | `100% tests passed out of 23`; 3 browser tests Skipped, never PASS |
| Skills registry | `python -B scripts/check_skills_registry.py` | `SKILLS_REGISTRY_PASS count=2` |
| Research ledgers | `python -B scripts/check_research_ledger.py` | `RESEARCH_LEDGER_PASS` (13 source rows) |
| RSI harness | `python -B scripts/hcs_v31_rsi.py` | `RSI_HARNESS_PASS`, `model_training:false`, `promotion:false` |
| Whitespace | `git diff --check` | exit 0 (LF→CRLF warning only) |
| Android build | `powershell -File scripts/build_android_apk.ps1` | `APK_BUILD_PASS`, debug-signed, SHA `67a14a4604f57397…` |
| AVD proofs | `adb install`, `uiautomator`, `screencap`, `run-as cat` | guide/model vault/native step/skills screenshots under `docs/screenshots/v31/` |

Gates not passed: G3/G7 (weights/consent), G8/G9 (buffered REST transport), G10, G12, G14 (partial), G15, G16, G21 (release owner action). `SKIP` is never `PASS`.
