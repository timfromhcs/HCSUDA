# V30 Evidence index — commands, exit codes, UTC

Entries are appended with verbatim commands, env prelude, exit codes and hashes. No invented values.

## E-01 · 2026-12-11T12:48Z · repository state

Command: `git status --short; git branch --show-current; git rev-parse HEAD; git log --oneline -15`
Workdir: `D:\HCSUDA`. Exit: 0.
Result: untracked `AGENTS_HCSUDA_V29.md`, `docs/v30/`; branch `build/mingw-portability`; HEAD `5b3299668f180baf5fe938008a53de9871f5bbf0`; latest commit `feat(v28.1): reconcile V28 plan, audit artifacts, two-plane bench gate and version assertion`.

## E-02 · 2026-12-11T12:50Z · toolchain probe

Command: `Test-Path` checks under `D:\Android\Sdk`; `emulator.exe -list-avds`; `Get-ChildItem` on `artifacts/*`; `Get-Command gradle`; `java -version`; `python --version`. Exit: 0.
Result: SDK root True; NDK `29.0.14206865`; `adb.exe` True; `emulator.exe` True; cmdline-tools `latest`; AVD `hcsuda_v26`; `artifacts/android-deps` 1 file / 24,415,212 B; `artifacts/android-models` 14 files / 136,928,012 B; `artifacts/termux-bootstrap` 1 file / 23,092,115 B; `artifacts/dlm_runtime_train` 3 files / 180,073 B; Gradle not on PATH; PATH java `1.8.0_502`; Python `3.11.9`.

## E-03 · 2026-12-11T12:52Z · JBR and bootstrap digest

Commands: `& "C:\Program Files\Android\Android Studio\jbr\bin\java.exe" -version`; `Get-FileHash` on `artifacts/termux-bootstrap/bootstrap-x86_64.zip`; broad Gradle search; `Get-ChildItem` on `artifacts/android-models`. Exit: 0.
Result: JBR `25.0.4.1` (build `25.0.4.1+-16960414-b635.79`); bootstrap `23,092,115 B`, SHA-256 `9285d3d79ea67d7187cc371332b5aea85d7a92ce3c1270a5196ce559edc7dec4`; model core file sizes match the consent manifest; no Gradle distribution found.

## E-04 · 2026-12-11T12:50–12:55Z · web research wave 4

Queries: "Termux bootstrap embed Android app private rootfs PTY foreground service limitations 2026" and "llama.cpp Android NDK JNI arm64 build GGML_CPU_ALL_VARIANTS GGML_BACKEND_DL useLegacyPackaging KleidiAI 2026".
Sources used: `github.com/termux/termux-packages/wiki/Termux-execution-environment`; `github.com/termux/termux-packages/wiki/For-maintainers`; `gist.github.com/Jobians/001995df6a1ce032a28f169de31af923`; `github.com/ggml-org/llama.cpp/blob/master/ggml/src/CMakeLists.txt`; `github.com/ggml-org/llama.cpp/blob/master/docs/android.md`; `github.com/ggml-org/llama.cpp/discussions/23954`; `github.com/ggml-org/llama.cpp/blob/master/.github/workflows/build-android.yml`; `github.com/mikyan/durableagent/blob/main/docs/research/termux-managed-startup.md`.
Findings recorded in `AGENTS_HCSUDA_V29.md` §15–16. No claim of official Termux, no licence clearance, no benchmark value.

## E-05 · 2026-12-11T12:55–13:00Z · V29-001/002 toolchain and asset verification

Command: read `scripts/build_android_apk.ps1`; `Test-Path` on `build-tools\35.0.1\{aapt2.exe,d8.bat,zipalign.exe,apksigner.bat,source.properties}` and `platforms\android-35\android.jar`; `Get-FileHash -Algorithm SHA256` on all manifest assets. Exit: 0.
Result: the build is explicitly Gradle-free (header line 1: "no Gradle/Android Studio"; steps aapt2 → javac → d8 → jar → zipalign → apksigner). All required build tools exist. `GRADLE_MISSING` is therefore **not on the build path** — no 137 MB download is required; the gate is resolved by evidence, not by installation.
Verified SHA-256: `model_int8.onnx` 135,658,354 B `0fab87142e3eb1fcacb881f8282e7473e62ad66920c347b81f088da6fda2da37`; `vocab.json` 800,662 B `82b84012e3add4d01d12ba14442026e49b8cbbaead1f79ecf3d919784f82dc79`; `merges.txt` 466,391 B `0b54e8aa4e53d5383e2e4bc635a56b43f9647f7b13832d5d9ecd8f82dac4f510`; `config.json` 976 B `88f5d2bbac13e61d28787184fa1aa13b7f81f7bda7c3869ece8a8930c27cc5ed`; `generation_config.json` 132 B `3a6555a034b32bf2fc6d35cc16207dc95c8af520b2d45febe48a1ad6cb46ff63`; `special_tokens_map.json` 655 B `2b7379f3ae813529281a5c602bc5a11c1d4e0a99107aaa597fe936c1e813ca52`; `onnxruntime-android-1.18.0.aar` 24,415,212 B `c65855589c61b24d8a8cc821ac2f511f63ea2767150a56d94fb7ba2aad145458`. All match `ASSET_CONSENT.md`. Bootstrap remains quarantined (`9285d3d7…`).

## E-06 · 2026-12-11T13:00Z · V29-004 app-private shell implementation

Command: `javac -source 8 -target 8 -Xlint:-options -encoding UTF-8 -classpath "<android.jar>;<ort classes.jar>" -d logs\java-check\classes <all *.java>` with JBR 25. Exit: 0; 11 class files.
Result: added `LocalTools.shell(Context,String)` with allowlist `echo/pwd/ls/cat`, single-quote shell escaping, canonical-path containment under `getFilesDir()`, 16 KiB output cap and 3000 ms timeout; wired `/shell` chip/hint/handler and a selftest `shell` probe in `MainActivity.java`. Label is explicitly "app-private shell (not Termux)".

## E-07 · 2026-12-11T13:03Z · V29-011 APK build

Command: `& "D:\HCSUDA\scripts\build_android_apk.ps1"`. Exit: 0.
Result: `APK_BUILD_PASS bytes=160638172 sha256=6286e3b49b0ac3fb...`; artifact `artifacts\SHWTY-Mobile-v17.0.0.apk`; full SHA-256 `6286e3b49b0ac3fb79c2ac25c33a9017544894bb114808458791148e55563a70`. Script fixes applied: JBR `JAVA_HOME`/PATH detection, `D:\Android\Sdk` candidate, `-Xlint:-options`, `$ErrorActionPreference='Continue'` with explicit per-step `$LASTEXITCODE` checks, `--version-code 170000 --version-name 17.0.0`, output name `SHWTY-Mobile-v17.0.0.apk`.
`aapt2 dump badging`: `package: name='com.hcsuda.shwty' versionCode='170000' versionName='17.0.0'`, minSdk 24, targetSdk 35, application-debuggable.

## E-08 · 2026-12-11T13:04Z · AVD boot

Command: `emulator.exe -accel-check`; `emulator.exe -avd hcsuda_v26 -no-window -gpu swiftshader -no-boot-anim -port 5554` (desktop-commander PID 8480); `adb wait-for-device`; `adb shell getprop sys.boot_completed`; `adb devices`. Exit: 0.
Result: WHPX 10.0.26200 installed and usable; emulator 37.3.10 with SwiftShader; `emulator-5554 device` online; `sys.boot_completed` still empty at this checkpoint (boot in progress). No screenshot or install claimed yet.

## E-09 · 2026-12-11T13:05–13:10Z · V29-011 APK install and G3 runtime proof

Command: `adb shell getprop sys.boot_completed`; `adb install -r artifacts\SHWTY-Mobile-v17.0.0.apk`; `adb shell am start -n com.hcsuda.shwty/.MainActivity --es selftest 1`; `adb exec-out screencap -p > docs\screenshots\v30\shwty-selftest.png`; `adb exec-out run-as com.hcsuda.shwty cat files/selftest.json`. Exit: 0 for every command.
Result: `boot_completed=1`; `Performing Streamed Install` → `Success`; screenshot `docs\screenshots\v30\shwty-selftest.png` 105,316 B; `files/selftest.json` contains `SELFTEST_PASS`, model `ort=1.18.0 vocab=49152`, and `"shell":{"ok":true,"command":"pwd","exit":0,"root":"/data/user/0/com.hcsuda.shwty/files","label":"app-private shell (not Termux)","output":"/data/data/com.hcsuda.shwty/files\n"}`. G3 is proven for the Option C app-private shell. No official Termux, no root, no external app, no global setting change. AVD `emulator-5554` used; debug-signed APK only (A1 remains open).

## E-10 · 2026-12-11T13:15–13:25Z · V29-006 HF download honesty

Commands: edits in `src/service/download_jobs.{h,cpp}`, `src/api/rest/rest_server.cpp`, `scripts/hcs_hf_download.py`, `tests/unit/test_rest.cpp`, `src/api/rest/studio/{app.js,index.html}`; `cmake --build build\windows-release --config Release -j 4`; `ctest --test-dir build\windows-release -C Release --output-on-failure`; `python -B scripts\hcs_hf_download.py self-test`. Exit: build 0, ctest 0 (17 passed / 3 skipped / 20 total), helper 0.
Result: `DownloadJobSnapshot` now carries `revision` (default `main`) and `expected_sha256`; the resolve URL uses the pinned revision instead of hardcoded `main`; `--sha256` is passed to the helper; the HF token is written to a private stdin pipe and the helper reads it with `--token-stdin`, so it no longer appears in `CreateProcessA` argv; REST parses/validates both fields (`revision` restricted to `[A-Za-z0-9._-]`, max 128; `sha256` exactly 64 hex) and returns both in the job status; Studio adds revision/SHA inputs and a Cancel-download button wired to `DELETE /api/v1/models/hf/download/{id}`. `tests/unit/test_rest.cpp` adds negative cases for bad revision/SHA and asserts both fields round-trip. Helper selftest: `HF_DOWNLOAD_SELFTEST_PASS`. No live HF download was performed (no new asset consent); no token value was printed or logged.

## E-11 · 2026-12-11T13:30Z · V29-005 skills registry

Command: `python -B scripts\check_skills_registry.py`. Exit: 0.
Result: `SKILLS_REGISTRY_PASS count=2` for `skills/hcsuda-core/SKILL.md` and `skills/hcsuda-app-shell/SKILL.md`; each has YAML frontmatter with non-empty `name`/`description`, metadata-first progressive disclosure, no network and no remote HTML. The 12 read-only MCP discovery tools are already covered by `hcs_unit` (test_mcp.cpp); a dedicated REST discovery endpoint was not added in this package and is not claimed.

## E-12 · 2026-12-11T13:31Z · V29-010 tiny synthetic diffusion adapter

Commands: `ctest --test-dir build\windows-release -C Release -R "hcs_dlm_runtime_train|hcs_dlm_reference|hcs_dlm_adapter|hcs_dlm_tools" --output-on-failure` (already covered in the full green run, E-10). Exit: 0.
Result: four V28-derived synthetic diffusion/runtime packages passed (`hcs_dlm_runtime_train`, `hcs_dlm_reference`, `hcs_dlm_adapter`, `hcs_dlm_tools`). This is the same tiny seeded CPU runtime with a real optimizer step and checkpoint digest from `docs/v28/TRAINING_PROOF.md`. No pretrained model, no frontier-model claim, no 9B/Vulkan run. No new mobile tool call was wired into the APK in this package; that sub-item remains pending.

## E-13 · 2026-12-11T13:35–13:42Z · V29-012 mobile benchmark and APK rebuild

Command: edit `MainActivity.java` to write `files/last_timing.txt`; rerun `scripts\build_android_apk.ps1`; `adb install -r`; two `adb shell am force-stop` + `am start ... --es prompt <word>` cycles; `adb exec-out run-as com.hcsuda.shwty cat files/last_timing.txt`; `adb shell dumpsys battery`; `Get-FileHash`. Exit: 0 for all commands.
Result: rebuilt debug APK `artifacts\SHWTY-Mobile-v17.0.0.apk`, 160,638,172 B, SHA-256 `7afad54d937d4368a1f80237d08a944031fd18a1ff124ade53842026f40d398a` (supersedes the earlier `6286e3b4…` build in E-07/E-09). Samples: prefill 1298 ms / decode 1967 ms / 4.6 tok/s; then prefill 1149 ms / decode 1556 ms / 4.5 tok/s. Thermal 250 decicelsius (25.0 C), battery 100 %, no throttling observed. Raw JSON and explicit non-comparability limits in `docs/v30/MOBILE_BENCHMARKS.md`. Both samples are process-restart measurements on an x86_64 emulator; a same-process hot path and physical arm64 QA are not claimed.

## E-14 · 2026-12-11T13:45–13:55Z · V29-007/008 agentic Studio shell (partial)

Commands: edits in `src/api/rest/studio/{app.js,index.html}`; `node --check src/api/rest/studio/app.js`; `cmake --build build\windows-release --config Release -j 4`; `ctest --test-dir build\windows-release -C Release -R "hcs_ui|hcs_unit" --output-on-failure`; `python -B tests\api\test_rest_framing.py build\windows-release\Release\hcsbridge-rest.exe`. Exit: 0 for all commands.
Result: `node --check` 0; build 0; 7/7 selected CTests green (4 skipped UI browser tests remain SKIP, not PASS); REST framing `REST_HTTP_FRAMING_PASS`, `MCP_HTTP_LOOPBACK_PASS`, `OPENAPI_LIVE_ROUTES_PASS covered=46/46`. The IDE panel now uses `fetch` + `ReadableStream` + `TextDecoder` for true incremental SSE, keeps per-thread prompt/events/result in memory with a thread selector and New thread, appends structured tool-call/result cards, and has working Stop (`AbortController.abort()`) and Regenerate (re-run last prompt) controls. No fake approval sheet and no worktree/plan viewer were added: the server executes deterministic read-only local probes without a tool-authorization gate, so such controls would be dead UI (AGENTS rule 14). Those items require an ADR and owner decision.

## E-15 · 2026-12-11T14:00Z · V29-011/G4 foreground service (owner-confirmed fix)

Commands: add `ShwtyForegroundService.java` (notification channel `shwty_local`, ID 4711, `START_STICKY`, `dataSync` type); manifest permissions `FOREGROUND_SERVICE`, `FOREGROUND_SERVICE_DATA_SYNC`, `POST_NOTIFICATIONS` and service entry; `Start svc`/`Stop svc` chips plus `toggleService(boolean)` and `onRequestPermissionsResult` in `MainActivity.java`; `scripts\build_android_apk.ps1`; `adb install -r`; UI taps via `input swipe`/`input tap` (after granting the notification permission); `dumpsys activity services com.hcsuda.shwty`. Exit: build 0, install 0, taps 0, dumpsys 0.
Result: rebuilt debug APK SHA-256 `fdee52a5fb407191…` (supersedes E-13 hash). After tapping `Start svc` and allowing notifications, `dumpsys` reports `ServiceRecord{… com.hcsuda.shwty/.ShwtyForegroundService c:com.hcsuda.shwty}`, `isForeground=true foregroundId=4711`, `foregroundNoti=Notification(channel=shwty_local … ONGOING_EVENT|FOREGROUND_SERVICE)`. After tapping `Stop svc`, no service record remains. No adb global settings were changed; no root; no system DLL/env change.

## E-16 · 2026-12-11T14:05Z · V29-005 discovery endpoint, ADR-009, brand assets

Commands: add `GET /api/v1/skills` in `src/api/rest/rest_server.cpp`; add the path to `docs/api/openapi.json` via `logs\add_openapi.py`; extend `tests\api\test_rest_framing.py`; `cmake --build build\windows-release --config Release -j 4`; `python -B tests\api\test_rest_framing.py build\windows-release\Release\hcsbridge-rest.exe`; `scripts\check-openapi.ps1`. Exit: 0 for all commands.
Result: `OPENAPI_LIVE_ROUTES_PASS covered=47/47`, `OPENAPI_PASS (47 paths, 8 required endpoints)`. The endpoint returns only `name`, `description` and directory `path` parsed from `./skills/*/SKILL.md` frontmatter; it never reads the body, executes content or contacts the network; a missing directory yields an empty list. `docs/v30/ADR-009.md` records the tool-authorization scope decision: all current agent tools are read-only side-effect-free local probes, so an approval sheet would be dead UI (rule 14); approval becomes mandatory before the first side-effecting tool and must be gated server-side. Brand assets `docs/brand/shwty-mark.svg` and `docs/brand/hcsuda-mark.svg` were added as owner-selectable candidates; no brand was self-declared.

## E-17 · 2026-12-11T14:09–14:14Z · screenshots and final documentation

Commands: `adb exec-out screencap -p > docs\screenshots\v30\shwty-service.png`; `hcsbridge-rest.exe --port 8712 --token <64-hex>` (local only); Playwright navigate `http://127.0.0.1:8712/ui/`, click Agent IDE, click Stream Agent (SSE), assert `Thread 1`, JEV output and `tool_call`/`tool_result` cards and full token output, then screenshot to `docs\screenshots\v30\studio-agent-stream.png`. Exit: 0 for all commands.
Result: `shwty-service.png` 525,832 B (app with `isForeground=true`, service chip); `studio-agent-stream.png` 132,067 B (thread selector, tool card `sd_turbo_prompt_optimize`, streamed answer); `shwty-selftest.png` 105,316 B (earlier selftest proof). `docs/v30/{STATUS,GATES,FAILURES,DECISIONS,RELEASE,MOBILE_BENCHMARKS}.md` and `README.md` updated to the measured state. No screenshot was generated from a cloud browser; the Studio run used the local REST server on loopback only and was stopped afterwards.
