# v14 HARDEN — Evidence (2026-12-10)

## H0 Android SDK — PASS

| Item | Value |
|---|---|
| Android Studio | winget `Google.AndroidStudio` 2026.2.3.6, installer exit 0 |
| cmdline-tools | `commandlinetools-win-15859902_latest.zip`, downloaded SHA-256 `90ae805d20434428bffcb699c290860f19bb5f66a67e6b330067e3de801fb04a` (matches pinned upstream value) |
| SDK root | `D:\Android\sdk`; `cmdline-tools\latest\bin\sdkmanager.bat` present |
| Java | Studio JBR `C:\Program Files\Android\Android Studio\jbr` (JDK 17) required — system Java 8 fails sdkmanager |
| Licenses | `sdkmanager --licenses` with 40×`y` → "All SDK package licenses accepted"; license files present in `D:\Android\sdk\licenses` |
| Packages | `platform-tools`, `platforms;android-35`, `build-tools;35.0.0` → all directory checks True |
| adb | `Android Debug Bridge version 1.0.41`, `Version 37.0.3-16887417` |
| sdkmanager | prints official deprecation notice ("use Android CLI"); still functional |
| ANDROID_HOME | Set to SDK root for commands; not persisted globally (no global-env change) |

## H1 Docs links — PASS

`python scripts/hcs_link_check.py` → internal 106, external reported 63, broken 0, exit 0. Repairs: `docs/v12/V12_MASTERPLAN.md` `NEWPLAN` link → existing self-healing plan; three stale V9.5 anchors → file links; README TOC dead anchors removed, v13.0.1 anchor corrected.

## H2 MCP tool contract — PASS

`python tools/hcsmcp/contract.py --selftest` → 14/14. Verified: strict object schemas with `additionalProperties:false`, outputSchema, scope-filtered `tools/list`, `cacheScope:private`, `ttlMs`, stable tool digests, hints present, admin tool denied for read scope, extra fields rejected, idempotent reply, no arbitrary shell/fetch tool. Two selftest assertion bugs were repaired (dict-key vs `.code`) — repair round 1.

## H3 Mobile APK — BLOCKED (precise)

`android/shwty-mobile/` in this clone contains only `AndroidManifest.xml`; no `build.gradle`, `settings.gradle`, `gradlew` or APK artifacts exist anywhere in the repository. No Gradle/Android project source was cloned. Command checked: recursive search for `build.gradle*`, `settings.gradle*`, `gradlew*`, `*.apk` → no usable project found. **APK cannot be rebuilt from this checkout**; older APK evidence in `docs/v12/` refers to files not present here. This is `APK_BLOCKED`, not PASS. SDK itself is ready for a future project import.

## H4–H6

Version, MSVC builds, release, cloud and README are updated in the repository release flow; see `docs/STATUS_CURRENT.md` and `docs/PROOFS.md` for the authoritative current values.

*Made with love by HCSMedia & timfromhcs.*
