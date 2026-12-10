# V28.1 Visual QA — current proof manifest (2026-12-10T22:05Z)

Scope: all images below are current for the v16.0.2 code tree; no UI source changed after capture. Browser viewport ≠ Android VM ≠ physical phone. SHA-256 prefixes from live `Get-FileHash`.

| File | Bytes | SHA-256 (first 16) | Scope |
|---|---:|---|---|
| `docs/screenshots/v27/studio-desktop-dark-1280x800.png` | 184,127 | `41122630844dc76b` | Browser, dark, desktop |
| `docs/screenshots/v27/studio-desktop-light-1280x800.png` | 194,952 | `ab04508cc69a6d01` | Browser, light, desktop |
| `docs/screenshots/v27/studio-tablet-820x1180.png` | 175,582 | `b7d83e334d867ce5` | Browser, tablet |
| `docs/screenshots/v27/studio-mobile-390x844.png` | 91,058 | `232862908a9ca135` | Browser, mobile — not Android |
| `docs/screenshots/v27/studio-reduced-motion-1280x800.png` | 183,979 | `d2e77de409d8d44d` | Browser, `prefers-reduced-motion: reduce` |
| `docs/screenshots/v27/studio-dashboard-1440x900.png` | 216,048 | `bf2c93d6982eb902` | Browser, dashboard/KPI |
| `docs/assets/social-preview.png` | 145,855 | `ad2bf85ae8b76add` | 1280×640 social card; upload pending |

## ARIA snapshots

| File | Bytes | SHA-256 (first 16) | State |
|---|---:|---|---|
| `aria/studio-desktop-dark-1280x800.aria.yml` | 49,400 | `ac13d186284f06c6` | Playwright accessibility snapshot |
| `aria/studio-desktop-light-1280x800.aria.yml` | 49,400 | `7670e4bb54acf9bf` | Playwright accessibility snapshot |
| `aria/studio-mobile-390x844.aria.yml` | 49,505 | `ed38a4c2ebc53e02` | Playwright accessibility snapshot |

Honest gaps: volatile values are **not masked** in these snapshots and there is no committed `--check` comparator; they are review artefacts, not a CI regression gate. `docs/scripts/capture-screenshots.mjs` and `docs/v27/VISUAL_SHOTLIST.json` are the deterministic capture contract; the Node script requires a pinned `playwright` devDependency not installed here, and the actual captures were made with Playwright browser tooling using equivalent settings.

Android evidence from V26 (`android-vm-boot-1080x2400.png`, `android-vm-settings-1080x2400.png`) is a real Android 35 AVD via `adb screencap`, showing AOSP system UI only — no SHWTY APK was built, no phone QA.

`last_reviewed: 2026-12-10T22:05Z` · `commit: 08fe43d` · `next_single_action: mask volatile ARIA values and add a --check comparator`
