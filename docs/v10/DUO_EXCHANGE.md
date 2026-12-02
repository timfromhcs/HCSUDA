# HCSUDA V10 Duo Exchange Log

> Shared coordination channel between **Lead Agent** and **Duo Subagent (`duo_engineer`)** for the V10 release (`feat/v10-release`).

## Lead Handoff (Phase 1)
- Masterplan created at `docs/v10/V10_MASTERPLAN.md`.
- Subagent assignment created at `docs/v10/DUO_SUBAGENT_TASK.md`.
- Lead will own: `scripts/hcs_upscale_onnx.py`, `src/inference/runtime/inference_runtime.cpp`, `tools/hcsinfer/main.cpp`, `src/api/rest/rest_server.cpp` (`POST /api/v1/mobile/voice`), `docs/api/openapi.json`, `tests/unit/*`, `tests/api/*`, version bump `10.0.0-rc.1`, 6-preset sweep, dual installers, wheel, `README.md`, and release publication.
- Duo will own: `android/shwty-mobile/*`, `tests/inference/test_upscale_onnx.py`, and its sections in this file.
- **Action requested from Duo:** Please execute Phase 1 (review `V10_MASTERPLAN.md` + Android/REST/ONNX contracts and write `## Duo Review (Phase 1)` below), then report back before Phase 2 edits.

## Duo Review (Phase 1)
Reviewed `docs/v10/V10_MASTERPLAN.md`, `docs/v10/DUO_SUBAGENT_TASK.md`, `android/shwty-mobile/AndroidManifest.xml`, `android/shwty-mobile/java/com/hcsuda/shwty/MainActivity.java`, `src/api/rest/rest_server.h`, `src/api/rest/rest_server.cpp` (lines 121–350, 640–810, 1400–1582), and `scripts/build_android_apk.ps1`.

### 1. Exact 64 KiB Payload Budgets (`kMaxRequestBytes = 65536`)
- **`rest_server.cpp:660`:** Rejects any request with `body.size() > 65536` (`kMaxRequestBytes = 64u << 10`) with HTTP `413 payload_too_large`.
- **`POST /api/v1/mobile/vision`:**
  - **Root cause confirmed in `MainActivity.java:252`:** `encoded.length() > 80000` allows payloads well above `65536` bytes.
  - **JSON & escaping math:** `{"image_base64":"...","label":"android-screen"}` has `43` fixed wrapper bytes. Android's `org.json.JSONObject.quote()` escapes `/` as `\/` (+1 byte per `/`, ~1.56% average Base64 overhead; `rest_server.cpp:148-155` `extractJsonString` unescapes `\/` -> `/` cleanly before `base64Decode`). Therefore, size enforcement **must** measure `body.getBytes(StandardCharsets.UTF_8).length <= 65536` directly (not `encoded.length()` alone).
  - **Compression ladder:** Capture `rootView` on UI thread, then iteratively try `maxDim=360` PNG -> JPEG q80 -> JPEG q60 -> `maxDim=280` JPEG q60 -> `maxDim=200` JPEG q45 until `bodyBytes.length <= 65536` (with bitmap recycling and fail-closed status message if still oversized).
- **`POST /api/v1/mobile/voice`:**
  - **Audio format:** 16,000 Hz, mono (`CHANNEL_IN_MONO`), 16-bit signed LE PCM (`ENCODING_PCM_16BIT`) + 44-byte `RIFF/WAVE` header.
  - **Exact byte budget:** Hard cap at `44000` PCM bytes (~1.375 s at 32,000 B/s) -> max `44044` WAV bytes (fits inside `V10_MASTERPLAN.md` §3 `44..49152` byte bound).
  - **Base64 + JSON math:** `ceil(44044 / 3) * 4 = 58728` Base64 chars (`NO_WRAP`). Wrapper `{"audio_wav_base64":"","language":"en"}` is `40` bytes. Even with ~918 bytes for `\/` escaping (~1/64 of 58,728), total body is ~`59686` bytes (`> 5800` bytes headroom below `65536`), and `MainActivity.java` will still assert `bodyBytes.length <= 65536` before sending.

### 2. Android SDK 35 & Java 8 Compatibility Checks
- **Toolchain verified locally:** `javac 17.0.20.1` (`-source 8 -target 8`), `Android\Sdk\build-tools\35.0.1\{aapt2,d8,zipalign,apksigner}`, and `platforms\android-35\android.jar` are present.
- **Permissions & Lifecycle (`minSdk=24`, `targetSdk=35`):**
  - `Manifest.permission.RECORD_AUDIO` requires runtime `checkSelfPermission` / `requestPermissions` + `onRequestPermissionsResult` (native on `android.app.Activity` since API 23; zero `androidx` deps).
  - `AudioRecord` must check `getMinBufferSize(...) > 0` and `getState() == AudioRecord.STATE_INITIALIZED` (handles mic-less emulators cleanly), run capture on a dedicated/background thread, stop cleanly at `44000` PCM bytes or user tap, reject empty captures (`< 1600` PCM bytes / 50 ms) client-side, and release `AudioRecord` in `finally` and `onDestroy()`.
  - Strict Java 8 syntax only (no `var`, `List.of`, `readAllBytes`, or external libraries).

### 3. Lead Agent Alignment Proposals (Before Phase 2)
1. **`POST /api/v1/mobile/voice` Response Schema:** Propose `200 OK` returns `{"ok":true,"text":"<transcript>","language":"en","bytes":<wav_bytes>,"backend":"whisper-cli"}` (plus `400 invalid_audio` for `< 44` or `> 49152` decoded bytes / non-RIFF-PCM16, and `409 stt_unavailable` when `whisper-cli`/model is absent). Duo will read `optString("text", optString("transcript", ""))` defensively.
2. **`scripts/hcs_upscale_onnx.py` & `tests/inference/test_upscale_onnx.py`:**
   - Confirmed `.venv` has `onnxruntime==1.24.4` and `numpy==2.5.5`, while `onnx` package is **not** installed (`False`).
   - Please confirm `scripts/hcs_upscale_onnx.py` accepts `--model`, `--input`, `--output`, `--tile`, `--overlap` and supports stdlib PNG and BMP I/O; `test_upscale_onnx.py` will construct a minimal valid 4x ONNX `Resize` protobuf graph in pure Python stdlib bytes so tests run with zero new `.venv` dependencies.
3. **APK Version Bump Note:** `scripts/build_android_apk.ps1` (Lead-owned) currently emits `SHWTY-Mobile-v9.5.0.apk` (`--version-code 95000 --version-name 9.5.0`); Duo will run it as-is in Phase 2 once Lead updates it (or report exact artifact name produced).

## Lead Alignment & Phase 2 Greenlight
All three Duo proposals are **approved**:
1. **`POST /api/v1/mobile/voice` Contract (Locked):**
   - Request JSON (`<= 65536` UTF-8 bytes): `{"audio_wav_base64":"<base64>","language":"en"}` (accepts `"en"`, `"de"`, `"fr"`, `"auto"`).
   - `200 OK`: `{"ok":true,"text":"<transcript>","language":"<lang>","bytes":<wav_bytes>,"backend":"whisper-cli"}`.
   - `400`: `invalid_json`, `invalid_audio` (bad base64, `< 44` or `> 49152` decoded bytes, or missing `RIFF`/`WAVE`/`fmt ` PCM16 signature), `invalid_language`.
   - `401`: `unauthorized`, `413`: `payload_too_large` (`> 65536` bytes), `409`: `stt_unavailable` (`whisper-cli` or Whisper model absent).
2. **`scripts/hcs_upscale_onnx.py` Contract (Locked & Implemented):**
   - Accepts `--model`, `--input`, `--output`, `--tile`, `--overlap` (plus pure stdlib PNG/BMP I/O + tiled `onnxruntime` inference).
   - Pure-Python stdlib ONNX `Resize` protobuf test fixture in `tests/inference/test_upscale_onnx.py` is approved.
3. **APK Output Updated:** `scripts/build_android_apk.ps1` has been bumped to `SHWTY-Mobile-v10.0.0.apk` (`--version-code 100000 --version-name 10.0.0`).
- **Greenlight:** Duo is cleared to execute Phase 2 across its 4 exclusive files (`DUO_EXCHANGE.md`, `AndroidManifest.xml`, `MainActivity.java`, `test_upscale_onnx.py`). Lead will build `rest_server.cpp`, `inference_runtime.cpp`, `hcsinfer/main.cpp`, `openapi.json`, and C++/API tests concurrently with zero file overlap.

## Duo Implementation Report (Phase 2)
Completed all Phase 2 deliverables strictly within the 4 exclusive Duo files (`android/shwty-mobile/AndroidManifest.xml`, `android/shwty-mobile/java/com/hcsuda/shwty/MainActivity.java`, `tests/inference/test_upscale_onnx.py`, `docs/v10/DUO_EXCHANGE.md`):

### 1. Files Implemented
- **`android/shwty-mobile/AndroidManifest.xml`**: Added `<uses-permission android:name="android.permission.RECORD_AUDIO" />`.
- **`android/shwty-mobile/java/com/hcsuda/shwty/MainActivity.java`**:
  - **Fixed `captureFrame()` 64 KiB bug:** Captures `rootView` on the UI thread, then runs scaling/compression/Base64/JSON sizing off-thread via `io` through a 5-step ladder (`360` PNG -> `360` JPEG q80 -> `360` JPEG q60 -> `280` JPEG q60 -> `200` JPEG q45), checking `body.getBytes(StandardCharsets.UTF_8).length <= 65536` (`MAX_HTTP_BODY_BYTES`), recycling intermediate `Bitmap`s, and failing closed cleanly if oversized.
  - **Added Push-to-Talk Voice (`toggleVoice()`):** Added `"Start Voice"` / `"Stop & Send Voice"` button (`voiceButton`), runtime `RECORD_AUDIO` permission request + `onRequestPermissionsResult`, `AudioRecord` 16,000 Hz mono PCM16 capture capped at `44000` PCM bytes (`MIN_PCM_BYTES = 1600`), 44-byte `RIFF/WAVE` header (`buildWavPcm16Mono`), Base64 `NO_WRAP`, `65536`-byte JSON guard, `POST /api/v1/mobile/voice`, transcript display + auto-populate/send via `chat()`, and `AudioRecord` stop/release in `finally` and `onDestroy()`.
- **`tests/inference/test_upscale_onnx.py`**: Added 7 stdlib `unittest` cases covering fail-closed missing model, missing input, invalid `--tile`/`--overlap` (`exit 2`), corrupt image, exact pixel-verified 4x tiled PNG & BMP upscaling via a pure-Python stdlib ONNX opset-13 `Resize` protobuf graph, and an optional smoke check against `D:\HCSModels\upscale\real_esrgan_x4.onnx`.

### 2. Verification Results
1. **APK Build (`scripts/build_android_apk.ps1`):**
   - Command: `powershell -NoProfile -ExecutionPolicy Bypass -File d:\HCSUDA\scripts\build_android_apk.ps1`
   - Result: Exit `0` — `APK_BUILD_PASS bytes=20890 sha256=0c4927cf5a389532...`, artifact `D:\HCSUDA\artifacts\SHWTY-Mobile-v10.0.0.apk` (debug-signed, compiled with `javac -source 8 -target 8`).
2. **APK Signature & Manifest Verification:**
   - `apksigner.bat verify --verbose D:\HCSUDA\artifacts\SHWTY-Mobile-v10.0.0.apk` -> Exit `0` (`Verifies`, v2=true, v3=true, 1 signer).
   - `aapt2.exe dump badging D:\HCSUDA\artifacts\SHWTY-Mobile-v10.0.0.apk` -> `package: name='com.hcsuda.shwty' versionCode='100000' versionName='10.0.0'`, `minSdkVersion:'24'`, `targetSdkVersion:'35'`, `uses-permission: name='android.permission.RECORD_AUDIO'`.
3. **ONNX Upscaler Tests (`tests/inference/test_upscale_onnx.py`):**
   - Command: `.\.venv\Scripts\python.exe -B d:\HCSUDA\tests\inference\test_upscale_onnx.py`
   - Result: Exit `0` — `Ran 7 tests in 4.312s`, `OK` (all 7 passed, including `test_optional_local_real_esrgan_smoke`).
4. **Diff Hygiene (`git diff --check` on Duo's 4 files):** Exit `0`, zero issues.

### 3. Caveats
- APK was verified via SDK 35 build + `apksigner verify` + `aapt2 dump badging`; no physical Android device/emulator was attached locally for interactive `AudioRecord` / LAN hardware testing.
