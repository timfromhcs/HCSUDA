# V40 Screenshots — fresh 2026-12-14

Capture: `scripts/capture_headless.py` (Edge headless, fixed window sizes, fresh
profile per shot) against the local loopback Studio and a local static server
for `webgpu-demo/`. Studio light theme + interactive states: Browse captures in
`docs/screenshots/v30s/` (same day). Android: AVD `hcsuda_v26` via `adb screencap`.

| File | SHA-256 (16) | Viewport proves |
|---|---|---|
| `studio-1440x900.png` | `5be0f1d0f2fa5ac5` | Desktop wide layout |
| `studio-1280x800.png` | `669d5a2755fa3740` | Desktop standard (960px breakpoint above) |
| `studio-tablet-820x1180.png` | `3b01f4796390dce2` | Tablet between 960/640 breakpoints |
| `studio-mobile-390x844.png` | `02b60ff066398587` | Mobile reflow below 640px breakpoint |
| `webdemo-1280x800.png` | `351b4a2cd7019718` | Vercel demo desktop (local server, same files) |
| `webdemo-mobile-390x844.png` | `275c1129ce67edee` | Vercel demo mobile viewport |

Plus AVD shots in `docs/screenshots/v30s/` (`shwty-avd-main.png`, `shwty-avd-models.png`,
`shwty-avd-shell-df.png` — the last from V39, same APK lineage).
