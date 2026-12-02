# Duo Subagent Assignment — HCSUDA V10 (`duo_engineer`)

> **Strict Rule:** Execute **ONLY** the tasks listed below and edit **ONLY** the files in your ownership list.<br>
> **Forbidden Actions:** Do NOT edit any file outside your ownership list, do NOT run `git commit`, `git checkout`, `git merge`, or `git push`, and do NOT spawn subagents.

---

## Your Ownership List (Exclusive Write Scope)
1. `docs/v10/DUO_EXCHANGE.md`
2. `android/shwty-mobile/AndroidManifest.xml`
3. `android/shwty-mobile/java/com/hcsuda/shwty/MainActivity.java`
4. `tests/inference/test_upscale_onnx.py`

---

## Phase 1 — V10 Plan Review & Exchange (First Turn)
1. Read `docs/v10/V10_MASTERPLAN.md`, `android/shwty-mobile/AndroidManifest.xml`, and `android/shwty-mobile/java/com/hcsuda/shwty/MainActivity.java`.
2. Verify all constraints against Android SDK 35 + Java 8 (`javac -source 8 -target 8`) + `rest_server.cpp` (`kMaxBodyBytes = 65536`):
   - Confirm exact payload size budget for `POST /api/v1/mobile/vision` (`{"image_base64":"...","label":"android-screen"}` must fit strictly in `<= 65536` bytes).
   - Confirm exact audio budget & PCM16 WAV format for `POST /api/v1/mobile/voice` (`{"audio_wav_base64":"...","language":"en"}` must fit strictly in `<= 65536` bytes -> `<= 44000` PCM bytes at `16000 Hz`, mono, 16-bit LE + 44-byte RIFF/WAVE header).
   - Confirm `scripts/hcs_upscale_onnx.py` CLI interface (`--model`, `--input`, `--output`, `--tile`, `--overlap`).
3. Write your concise technical review, edge-case checks, and agreement/proposals into `docs/v10/DUO_EXCHANGE.md` under `## Duo Review (Phase 1)`.
4. Reply to the Lead Agent summarizing your Phase 1 review and wait for Phase 2 greenlight.

---

## Phase 2 — Implementation & Verification (After Lead Exchange)
1. **Update `android/shwty-mobile/AndroidManifest.xml`:**
   - Add `<uses-permission android:name="android.permission.RECORD_AUDIO" />`.
2. **Update `android/shwty-mobile/java/com/hcsuda/shwty/MainActivity.java`:**
   - **Fix `captureFrame()` 64 KiB bug:** Build the JSON body (or check `encoded` length against exact JSON overhead) and ensure total UTF-8 JSON bytes `<= 65536`. If PNG exceeds the limit, retry with JPEG (e.g. quality 80 -> 60) and/or smaller `maxDim` (`280` / `200`) before failing cleanly with an informative status message.
   - **Implement Push-to-Talk Voice (`toggleVoice()`):**
     - Add button `Start Voice` / `Stop & Send Voice` in `buildUi()`.
     - Check `checkSelfPermission(Manifest.permission.RECORD_AUDIO)` (minSdk 24 already supports `checkSelfPermission` / `requestPermissions`!). If denied, request permission and explain in `statusView`.
     - Record 16,000 Hz mono PCM16 (`AudioFormat.ENCODING_PCM_16BIT`, `CHANNEL_IN_MONO`) on a background thread, hard-capped at `44000` PCM bytes (~1.375 s, so WAV + JSON fits safely under 65,536 bytes).
     - Prepend a valid 44-byte RIFF/WAVE header, Base64-encode (`NO_WRAP`), `POST /api/v1/mobile/voice` with `Authorization: Bearer <token>`, display the transcript in `statusView` / `chatView`, and if non-empty, put it in `messageField` (and optionally send via `chat()`).
   - Keep zero external dependencies (pure Android SDK + `org.json`), Java 8 syntax (`-source 8 -target 8`), and clean `onDestroy()` cleanup of `AudioRecord`.
3. **Create `tests/inference/test_upscale_onnx.py`:**
   - Standard-library `unittest` (no extra deps outside `.venv`) testing `scripts/hcs_upscale_onnx.py`:
     - Missing/nonexistent model or invalid image fails closed (non-zero exit).
     - Valid synthetic BMP/PNG + synthetic minimal 4× ONNX model (or verified against `onnxruntime` session behavior) produces a 4× enlarged valid image (`out_w == 4 * in_w`, `out_h == 4 * in_h`).
4. **Verify locally (read/build check):**
   - Run `powershell -NoProfile -ExecutionPolicy Bypass -File scripts/build_android_apk.ps1` and verify `apksigner verify` passes cleanly.
   - Run `.\.venv\Scripts\python.exe -B tests/inference/test_upscale_onnx.py` and verify all tests pass.
   - Record exact commands & outputs in `docs/v10/DUO_EXCHANGE.md` under `## Duo Implementation Report (Phase 2)` and message Lead Agent when done.
