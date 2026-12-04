# SHWTY Mobile — emulator proof (2026-12-04)

> Alle Ergebnisse wurden auf einem **lokalen Android-Emulator** erzeugt, nicht auf einem
> physischen Gerät. Building, Installieren und Ausführen fanden auf demselben Windows-11-Host
> statt (AMD Ryzen 7 7735HS, Android SDK 35, AVD `hcsuda_rc4`, API 35, x86_64, WHPX-Beschleunigung).

## Umgebung

```powershell
$sdk = "$env:LOCALAPPDATA\Android\Sdk"
& "$sdk\emulator\emulator.exe" -avd hcsuda_rc4 -no-snapshot -gpu swiftshader_indirect -port 5554
$adb = "$sdk\platform-tools\adb.exe"
& $adb wait-for-device
# sys.boot_completed = 1, ro.build.version.release = 15, emulator-5554 device
```

## Build und Installation

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\build_android_apk.ps1
# APK_BUILD_PASS bytes=157672668 sha256=4e8b6f49915632c9... (final build after all fixes)
& $adb uninstall com.hcsuda.shwty
& $adb install artifacts\SHWTY-Mobile-v10.0.0.apk   # Success
& "$sdk\build-tools\35.0.1\apksigner.bat" verify --verbose artifacts\SHWTY-Mobile-v10.0.0.apk
# verifies v2/v3 scheme, debug-signed, not a release key
```

## Nachgewiesene Abläufe

| Workflow | Kommando | Ergebnis |
|---|---|---|
| Chat, lokal, keine externe API | `adb shell am start -n com.hcsuda.shwty/.MainActivity --es prompt Hello` | `files/last_answer.txt` = `Hello! How can I help you today?` |
| RSI-Loop, 2 Zyklen | `adb shell am start -n com.hcsuda.shwty/.MainActivity --es rsi test` | `files/rsi.json` = `{"ok":true,"promoted":true,"best_score":2,"checkpoint_hash":"c1fae3a2...","cycles":[{"cycle":1,"score":2,"chars":122},{"cycle":2,"score":2,"chars":122}]}` |
| Alles-in-einem Selbsttest | `adb shell am start -n com.hcsuda.shwty/.MainActivity --es selftest 1` | `files/selftest.json` = `{"result":"SELFTEST_PASS","model":{"ok":true,"answer_chars":77,"streamed_chars":77,"model":"ort=1.18.0 vocab=49152"},"calc":{"ok":true,"result":14.000000},"image":{"ok":true},"train":{"ok":true,"examples":1,"weight_update":false,"mode":"prompt_adapter_demo"},"web_default":false}` |
| Screenshots | `powershell -File tests/android/test_local_chat.ps1 -SkipBuild` → `adb shell screencap -p /sdcard/hcsuda-proof.png; adb pull ...` | gültiges PNG, `docs/screenshots/android/emulator-chat.png`, 83.719 Bytes |
| Repeatable proof | `powershell -NoProfile -ExecutionPolicy Bypass -File tests/android/test_local_chat.ps1 -RepoRoot . -SkipBuild` | `ANDROID_LOCAL_CHAT_PASS selftest=PASS rsi_cycles=2 answer_chars=32 screenshot_bytes=83719` |

Der Selbsttest ruft echte Funktionen auf: ONNX-Generierung, Rechner, prozedurale Bilddatei,
Trainings-Demo (nur Prompt-/Beispielzustand) und RSI-Checkpoint im geräte-lokalen Speicher.
`web_default:false` ist der dokumentierte Standard; der `web`-Tool ist nur nach explizitem
Opt-in pro Sitzung aktiv, und es werden keine Prompts oder Modelldaten mitgesendet.

## Ehrliche Grenzen

- Kein physisches Android-Gerät — der Emulator ist ein x86_64-Gast mit WHPX; ARM64-Geräte
  sind nicht getestet. Die AAR enthält ARM64-Binaries, aber es gibt keinen Geräte-Claim.
- Das Modell ist `SmolLM2-135M-Instruct` (Apache-2.0). Die Antworten sind kleinmodell-typisch;
  es wird keine Gemini-/Großmodell-Qualität behauptet.
- Bildgenerierung ist ein deterministischer Canvas-Generator, **kein** Diffusionsmodell.
- „Training" speichert Beispiele/Prompt-Adapter-Digest ohne Gewichtsupdate
  (`weight_update:false`). Kein allgemeines On-Device-LLM-Training.
- Der RSI-Score ist eine lokale Heuristik (Länge +、`because`); `promoted` bezeichnet genau
  diesen gemessenen Score, keine Modellverbesserung im Gewichtsraum.
- „Internet" ist ein opt-in Tool (`web`), lokal standardmäßig aus. Kein autonomer Cloud-Zugriff,
  keine Telemetrie, kein Model-Upload.

## Behobene Fehler

Siehe `docs/v9/FAILURES.md`, Eintrag `V12-F-006` (Emulator-Build-/Runtime-Kette).
