# V27 Visual QA — current proof manifest (2026-12-10T19:42Z)

> Rule: screenshots carry layout/state information. Counts, hashes and commands stay in Markdown. Every image states its scope. Browser viewport ≠ Android VM ≠ physical phone.

## Capture contract

- Shot list: `docs/v27/VISUAL_SHOTLIST.json` (locale `de-DE`, timezone `Europe/Berlin`, DPR 1, animations disabled, caret hidden, CSS scale).
- Reproducible script: `docs/scripts/capture-screenshots.mjs` (requires a pinned `playwright` devDependency; not installed in this work item).
- Actual capture in this run: Playwright browser tooling with equivalent explicit viewport, `colorScheme`, `reducedMotion`, `localStorage hcs_studio_theme`, and `scale:'css'`. This is stated honestly; the Node script is the committed reproducible contract, not a claim that `npm install` was run.
- Server: local `hcsbridge-rest.exe --port 18765`, loopback only, generated bearer token (never in argv), `HCSUDA_NO_BROWSER=1`.
- Commit: `567b06b6554e67b6af1aacd84f2292d5e805b79f` + uncommitted V27 source edits at capture time.

## Current screenshots

| File | Bytes | SHA-256 (first 16) | Scope / state |
|---|---:|---|---|
| `studio-desktop-dark-1280x800.png` | 184,127 | `41122630844DC76B` | Browser, dark theme, desktop |
| `studio-desktop-light-1280x800.png` | 194,952 | `AB04508CC69A6D01` | Browser, light theme, desktop (theme drift fix included) |
| `studio-tablet-820x1180.png` | 175,582 | `B7D83E334D867CE5` | Browser, tablet viewport |
| `studio-mobile-390x844.png` | 91,058 | `232862908A9CA135` | Browser, mobile viewport, **not** Android |
| `studio-reduced-motion-1280x800.png` | 183,979 | `D2E77DE409D8D44D` | Browser, `prefers-reduced-motion: reduce` |
| `studio-dashboard-1440x900.png` | 216,048 | `BF2C93D6982EB902` | Browser, dashboard/KPI viewport |

## ARIA snapshots (Playwright accessibility tree, YAML)

| File | Bytes | Scope |
|---|---:|---|
| `aria/studio-desktop-dark-1280x800.aria.yml` | 49,400 | desktop dark roles/names/states |
| `aria/studio-desktop-light-1280x800.aria.yml` | 49,400 | desktop light roles/names/states |
| `aria/studio-mobile-390x844.aria.yml` | 49,505 | mobile roles/names/states |

Volatile values (clocks, tokens, ports) are not masked in these snapshots; they are captured from a fixture server and reviewed, not treated as a CI baseline with a tolerance. No `--check` comparator is claimed.

## Historical, not current proof

- `docs/screenshots/v26/android-vm-boot-1080x2400.png` (1,347,200 B) and `android-vm-settings-1080x2400.png` (141,601 B): real Android 35 AVD `hcsuda_v26` via `adb screencap`, AOSP system UI only — no SHWTY APK built.
- `docs/screenshots/v26/studio-mobile-390x844.png` (90,714 B) and `studio-desktop-1280x800.png` (183,470 B): browser viewport, V26.
- All `docs/screenshots/v9…v18/**` are versioned provenance, not current evidence.

## Social preview

`docs/assets/social-preview.png` — 1280×640, 145,855 bytes (<1 MB), generated from a deterministic HTML card via Playwright. Upload to GitHub Settings is an owner action unless an API path is verified.

*Made with love by HCSMedia & timfromhcs.*
