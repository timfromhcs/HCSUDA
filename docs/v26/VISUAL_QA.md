# V26 Visual QA — current proof manifest (2026-12-10T18:05Z)

> Rule: screenshots carry layout/state information. Terminals, hashes, counts and commands remain Markdown tables, never screenshots. Every image below has a capture source and a truthful scope.

## Capture environment

| Item | Value |
|---|---|
| Android VM | AVD `hcsuda_v26`, Pixel 7 profile, `system-images;android-35;default;x86_64`, emulator 37.3.10, WHPX accelerator, 1080x2400, SwiftShader GLES |
| Created with | `sdkmanager "build-tools;35.0.1" "emulator" "system-images;android-35;default;x86_64"`; `avdmanager create avd -n hcsuda_v26 -k "system-images;android-35;default;x86_64" -d pixel_7 --force` |
| Boot command | `& D:\Android\Sdk\emulator\emulator.exe -avd hcsuda_v26 -no-window -no-snapshot -gpu swiftshader_indirect -no-boot-anim` |
| Capture command | `adb shell screencap -p /sdcard/<name>.png` + `adb pull /sdcard/<name>.png docs/screenshots/v26/<name>.png` |
| Boot state | `sys.boot_completed = 1`, `ro.build.version.sdk = 35`, `wm size = 1080x2400`, `adb devices` = `emulator-5554 device` |
| Studio server | local `hcsbridge-rest.exe --port 18765`, loopback only, generated bearer token (never on command line), `HCSUDA_NO_BROWSER=1` |
| Browser capture | Playwright headless, explicit viewport, `scale: 'css'`; only error was favicon 401, no UI failure |

## Screenshots

| File | Bytes | Scope / truth |
|---|---|---|
| `docs/screenshots/v26/android-vm-boot-1080x2400.png` | 1,347,200 | Real Android 35 VM boot desktop, AVD `hcsuda_v26`, via `adb screencap` |
| `docs/screenshots/v26/android-vm-settings-1080x2400.png` | 141,601 | Real Android 35 VM after `adb shell am start -a android.settings.SETTINGS` |
| `docs/screenshots/v26/studio-mobile-390x844.png` | 90,714 | HCSUDA Studio in a **browser mobile viewport**, NOT an Android VM screenshot |
| `docs/screenshots/v26/studio-desktop-1280x800.png` | 183,470 | HCSUDA Studio desktop viewport, same local loopback server |

`docs/screenshots/android/emulator-chat.png` remains a **historical** screenshot from an earlier session; it is not regenerated here and is not evidence for the current build.

## Out of scope / honest gaps

- No SHWTY APK was built in this session: the local model/runtime assets (`artifacts/android-models/onnx/model_int8.onnx`, `artifacts/android-deps/onnxruntime-android-1.18.0.aar`) are absent. The Android VM therefore shows the AOSP system UI, not the SHWTY app.
- No Android UI E2E, no release signing and no physical phone QA are claimed (owner gates A1/A3).
- The favicon 401 is a known local-server behaviour, not a broken control.

*Made with love by HCSMedia & timfromhcs.*
