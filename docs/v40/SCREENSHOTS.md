# V40 Screenshots — fresh 2026-12-14

Capture: `scripts/capture_headless.py` (Edge headless, fixed window sizes, fresh
profile per shot) against the local loopback Studio and a local static server
for `webgpu-demo/`. Studio light theme + interactive states: Browse captures in
`docs/screenshots/v30s/` (same day). Android: AVD `hcsuda_v26` via `adb screencap`.

| File | SHA-256 (16) | Viewport proves |
|---|---|---|
| `studio-1440x900.png` | `12049bf754a5c801` | Desktop wide layout (V42 CSS refresh; earlier hash `5be0f1d0…`) |
| `studio-1280x800.png` | `58105fcb78f96713` | Desktop standard (960px breakpoint above; earlier `669d5a27…`) |
| `studio-tablet-820x1180.png` | `981a3cf6b51a4ad5` | Tablet between 960/640 breakpoints (earlier `3b01f479…`) |
| `studio-mobile-390x844.png` | `a0a75c7f078f6662` | Mobile reflow below 640px breakpoint (earlier `02b60ff0…`) |
| `webdemo-1280x800.png` | `351b4a2cd7019718` | Vercel demo desktop (local server, same files) |
| `webdemo-mobile-390x844.png` | `275c1129ce67edee` | Vercel demo mobile viewport |

Plus AVD shots in `docs/screenshots/v30s/` (`shwty-avd-main.png`, `shwty-avd-models.png`,
`shwty-avd-shell-df.png` — the last from V39, same APK lineage).
