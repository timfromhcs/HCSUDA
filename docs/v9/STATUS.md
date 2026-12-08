# HCSUDA V9 Status

## Checkpoint `SHWTY Mobile` — local chat/RSI proven in Android emulator (2026-12-04 16:45 UTC / 17:45 Berlin)

- **Work item:** replaced the LAN-only Android client with a chat-first local assistant. Pinned Apache-2.0 `SmolLM2-135M-Instruct-ONNX` (revision `b8a5c0f…`) and MIT `onnxruntime-android:1.18.0`; Java BPE tokenizer + KV-cache generation; tools (`calc`, `/rsi`, `/image`, `/train`, `/status`, opt-in `/web`); chat UI and intent-driven test hooks. Headless APK build extended with assets, native libs and ZIP normalization.
- **Verification (exit 0, on local AVD `hcsuda_rc4`, API 35 x86_64 WHPX):** `scripts/build_android_apk.ps1` → `APK_BUILD_PASS bytes=157672668 sha256=4e8b6f49915632c9...`; `adb install` success; `apksigner verify` v2/v3 debug; chat via `--es prompt Hello` → `Hello! How can I help you today?`; `--es rsi test` → `{"ok":true,"promoted":true,"best_score":2,...,"cycles":[...2]}`; `--es selftest 1` → `SELFTEST_PASS` with `answer_chars=77`, `streamed_chars=77`, calc/image/train ok, `web_default:false`. Screenshot `docs/screenshots/android/emulator-chat.png`.
- **Honest scope:** x86_64 emulator only, no physical ARM64 device; model quality is small-model demo; image is procedural canvas demo; training stores examples/digest only (`weight_update:false`); no automatic download/telemetry/model upload; no release-signed APK; A1–A3 remain open.
- **Files changed:** `android/shwty-mobile/java/com/hcsuda/shwty/{MainActivity,BpeTokenizer,LocalEngine,LocalTools}.java`, `AndroidManifest.xml`, `scripts/{build_android_apk.ps1,fix_apk_zip.py,download_android_assets.py}`, `docs/v12/{ANDROID_LOCAL_AI_PLAN,ANDROID_MODEL_PROVENANCE,ANDROID_EMULATOR_EVIDENCE}.md`, `docs/screenshots/android/emulator-chat.png`, README/claims/evidence/failures/status.
- **Failures fixed:** `V12-F-006` (native lib copy, aapt2 backslash assets, compressed `resources.arsc`, reduced ORT build, zero-dim KV tensors, memory-pattern buffer reuse, tokenizer key type).
- **Next single work item:** V12-004; external blockers remain A1–A3 plus a physical Android device.

## Checkpoint `install.bat` — one-command local setup (2026-12-04 11:43 UTC / 12:43 Berlin)

- **Work item:** add a repo-root `install.bat` that builds the Release installer from source when no artifact exists, installs HCSUDA per-user, creates the four Desktop/Start Menu shortcuts, copies the current `SHWTY-Mobile-v10.0.0.apk` to the Desktop and opens Studio via the shortcut. `HCSUDA_NO_OPEN=1` and `HCSUDA_TEST_LOCAL/ROAMING/DESKTOP` allow sandbox verification.
- **Verification (exit 0):** `powershell -NoProfile -ExecutionPolicy Bypass -File tests/installer/test_local_install_bat.ps1 -RepoRoot <repo>` → `LOCAL_INSTALL_BAT_PASS desktop_shortcuts=4 apk_digest_match=true opened=suppressed`. The test installs into TEMP-local `LOCALAPPDATA`/`APPDATA`/Desktop, checks `hcsdoctor.exe`, all four `.lnk` files and the APK SHA-256 against `artifacts/SHWTY-Mobile-v10.0.0.apk`. `git diff --check`, version/doc/benchmark gates green.
- **Files changed:** `install.bat`, `tests/installer/test_local_install_bat.ps1`, `README.md`, this file and `docs/v9/EVIDENCE_INDEX.md`.
- **Scope:** repo convenience script added after the `v10.0.0-rc.4` tag; the published installer payload is unchanged and no new tag was created. No browser is opened in automated tests; a physical phone is still not tested.
- **Next single work item:** V12-004; external A1–A3 and a physical phone run remain owner-blocked.

## Checkpoint `v10.0.0-rc.4` — desktop shortcut, direct phone connect and one-click self-test

- **Time and Git:** 2026-12-04 11:07 UTC / 12:07 Europe/Berlin. Branch `release/v10.0.0-rc.4`, based on `main` `b0f4dd4bde0635c202e784740c348bf615994ea9`; release commit/tag `f14556aa84f1d6968c7e826c97909ddda6e5dfd3`.
- **Work item:** make local use one click. `installer/install.ps1` now creates Desktop + Start Menu shortcuts for Studio (`--open-browser`), Phone Connect (`--lan --open-browser`), Doctor and Coder; `uninstall.ps1` removes all four. `hcsbridge-rest --open-browser` opens loopback `/ui/` in the default browser (`HCSUDA_NO_BROWSER=1` keeps tests headless). Authenticated `/api/v1/mobile/status` now exposes port, bind address and the live pairing code in LAN mode. Studio Settings gained **Phone Connect** and **Run Quick Self-Test** (eight real REST endpoints, `SELFTEST_PASS`).
- **Tests/builds run (all exit 0):** full six-preset rebuild + CTest: `windows-tests`, `windows-validation`, `windows-release`, `windows-analyze` **7/7** with **248 passed, 3 skipped, 0 failed (251 selected)**; `windows-cpu-only` 7/7 (**217/246**); `linux-cpu` 2/2 (**220/246**). Live REST harness adds `OPEN_BROWSER_PHONE_STATUS_PASS scenarios=2` alongside `REST_HTTP_FRAMING_PASS`, `MCP_HTTP_LOOPBACK_PASS`, `MCP_HTTP_LOCAL_CLIENT_PASS`, `REST_TRANSLATION_JOBS_PASS`, `LOOPCD_CANDIDATE_GATE_PASS`, `PYTHON_NATIVE_ADAPTER_CONTRACT_AGREE_PASS scenarios=2 adapters=7`, `OPENAPI_LIVE_ROUTES_PASS covered=37/37`. `hcs_ui_e2e` **12/12** incl. self-test and phone panel; `hcs_ui_routes` 9/9, `hcs_ui_a11y`, `hcs_ui_keyboard`, `hcs_ui_capture` pass; screenshots regenerated under `docs/screenshots/v10/` including `studio-selftest-1280x800.png`. Both installers: `SETUP_EXE_PASS ... desktop_shortcuts=4` with target/args verified and shortcuts removed on uninstall, user data preserved, `vulkan-1.dll` unchanged. Fresh `hcsbench --json` rc.4 baselines with 30 raw samples per row; `BENCH_TABLE_PASS rows=8`. Gates: version/doc/OpenAPI/ABI/benchmark/secret/supply-chain all green; `git diff --check` clean.
- **Failures fixed during this item:** `getenv` MSVC `C4996` replaced with `_dupenv_s`; the installer's sandbox Start Menu directory was missing so WScript.Shell could not save `.lnk` files — now created explicitly, and the installer test asserts all four desktop shortcuts instead of trusting a silent catch.
- **Honest scope:** the phone workflow is verified at API/UI level only — no physical Android device. Pairing codes are process-lifetime, never persisted. LAN mode remains explicit opt-in with no TLS. Self-test proves endpoint health, not model quality or vendor coverage. A1–A3 remain open; no stable tag.
- **Next single work item:** V12-004 — C ABI/HCSIR/Vulkan parity and fixed CUDA positive/negative fixtures, then V12-005–007; external A1–A3 and a physical phone run stay owner-blocked.
- **Integration and publication (2026-12-04 11:22 UTC / 12:22 Berlin):** merged `release/v10.0.0-rc.4` into `main` (fast-forward to `f14556a`), pushed `main`, the branch and annotated tag `v10.0.0-rc.4`, and published the prerelease at <https://github.com/timfromhcs/HCSUDA/releases/tag/v10.0.0-rc.4> with ten assets. Downloaded copies of the four main assets re-hash to the published digests (`08b3486f…`, `bab8fffc…`, `c763e14a…`, `f9bdfff3…`). Hosted `CI` run `47324564117` and `Python Wheels (Cross-Platform)` run `47324623785` completed `success` on `f14556a` (hosted Windows runners have no physical GPU and skip browser-dependent UI E2E). No stable tag and no Authenticode signature.

## Checkpoint `v10.0.0-rc.3` — version bump, fresh evidence and rebuilt artifacts

- **Time and Git:** 2026-12-04 10:22 UTC / 11:22 Europe/Berlin. Branch `release/v10.0.0-rc.3`, based on `main` `fc52b1e95fcf5520b40677070ead635471cd4756`; release commit and tag point to `d0c037fc600a3f5a108d65390da840983e1eaf87`.
- **Work item:** publish a new RC for the merged V11/V12 work and make every README/claims/proof statement current. Bumped product identity to `10.0.0-rc.3` in CMake base/header/pyproject/`__init__`/API test; `VERSION_MANIFEST_PASS`. `hcsbench --json` now exports chronological raw `samples_ms` and `sample_count`.
- **Verification (all exit 0):** full six-preset rebuild + CTest: `windows-tests` 7/7 (248 passed, 3 skipped, 0 failed / 251), `windows-validation` 7/7 (248/251, zero new validation errors), `windows-release` 7/7 (248/251), `windows-analyze` 7/7 (248/251), `windows-cpu-only` 7/7 (217/246), `linux-cpu` 2/2 (220/246). Live REST harness: `REST_HTTP_FRAMING_PASS`, `MCP_HTTP_LOOPBACK_PASS`, `MCP_HTTP_LOCAL_CLIENT_PASS`, `REST_TRANSLATION_JOBS_PASS`, `LOOPCD_CANDIDATE_GATE_PASS`, `PYTHON_NATIVE_ADAPTER_CONTRACT_AGREE_PASS scenarios=2 adapters=7`, `OPENAPI_LIVE_ROUTES_PASS covered=37/37`. Fresh `hcsbench --json --device 0/1 --warmup 5 --reps 30` -> 18 verified rows per backend with 30 raw samples each; `BENCH_TABLE_PASS rows=8`. Gates: `VERSION_MANIFEST_PASS`, `DOC_CONSISTENCY_PASS tests=248/251`, `OPENAPI_PASS (37 paths)`, `C_ABI_MANIFEST_PASS functions=39`, `SECRET_SCAN_PASS (421 tracked files)`, supply-chain `failures: []`, `git diff --check` clean.
- **Artifacts built and verified:** Vulkan installer `8770744102c82eed5b83bf489fff06359546d0f61d6ab542bad1d3a23a5d2a80`, CPU installer `60900010d4f6fafa6598fdb7e2ad0c508b59f1356d063d64455703ef01c620d5`, wheel `d42f330c54f1274e284fd2514825106449a84dd94a9fada5f70d1957c2ded062`, APK `5559eb63e744152b8fd9ebf53c3280cf0de497c5a28128818e0a16a9afc00919`; `SHA256SUMS-v10.0.0-rc.3.txt`; `SETUP_EXE_PASS` both variants; clean-venv wheel import; `apksigner verify` v2/v3 debug-signed. Installers are unsigned (A1), no clean VM (A2), no physical phone/Intel/NVIDIA (A3).
- **Honest scope:** no stable V11/V12 claim; adapter version/provider/model `unverified`, cancel `declared_only`; LoopCD candidate is not runtime support; hosted CI without a GPU does not qualify hardware.
- **Integration and publication (2026-12-04 10:25 UTC / 11:25 Berlin):** merged `release/v10.0.0-rc.3` into `main` (fast-forward to `d0c037f`), pushed `main`, the release branch and annotated tag `v10.0.0-rc.3`, and published the prerelease at <https://github.com/timfromhcs/HCSUDA/releases/tag/v10.0.0-rc.3> with ten assets. Downloaded the four main assets back from the release and re-hashed them: all digests equal the local `SHA256SUMS-v10.0.0-rc.3.txt`. Hosted `CI` run `47315575712` and `Python Wheels (Cross-Platform)` run `47315640708` both completed `success` on `d0c037f` (hosted runners have no physical GPU). No stable V9/V10/V11/V12 tag and no Authenticode signature.
- **Next single work item:** V12-004 — C ABI/HCSIR/Vulkan parity and fixed CUDA positive/negative fixtures, then V12-005–007; external A1–A3 stay owner-blocked.

## Checkpoint `V12-003` — native/Python adapter contract parity and a valid 7/7 CTest tree

- **Time and Git:** 2026-12-04 09:37 UTC / 10:37 Europe/Berlin. Branch `codex/v12`, baseline and HEAD `4845b93195d49edbd3d90ef1144153874c1193bf`; the inherited V11/V12 working tree remains uncommitted at this checkpoint.
- **Work item:** finished the remaining V12-003 adapter part. `src/api/rest/rest_server.cpp` and `scripts/hcs_inference_adapters.py` now resolve binaries identically (env override -> PATH -> pinned path -> Python host) and expose the same row fields. Version/provider/model are explicitly `unverified`; cancellation is `declared_only`; a candidate file or directory never becomes runtime LoopCD support. Restored `tests/ui/capture_ui.ps1` and `tests/ui/check_a11y.ps1` byte-for-byte from `HEAD` because `CMakeLists.txt` still registers them.
- **Tests/builds run (all exit 0):** rebuild of `hcsbridge-rest`, `hcs_tests`, `hcs_c_abi_smoke` in `build/v12-windows-tests`; `ctest --test-dir build/v12-windows-tests -C RelWithDebInfo --output-on-failure --timeout 180` -> **7/7** including capture, a11y, keyboard, routes and E2E; native unit runner **248 passed, 3 skipped, 0 failed (251 selected)**. Live REST harness -> `REST_HTTP_FRAMING_PASS`, `MCP_HTTP_LOOPBACK_PASS`, `MCP_HTTP_LOCAL_CLIENT_PASS`, `REST_TRANSLATION_JOBS_PASS`, `LOOPCD_CANDIDATE_GATE_PASS`, `PYTHON_NATIVE_ADAPTER_CONTRACT_AGREE_PASS scenarios=2 adapters=7`, `OPENAPI_LIVE_ROUTES_PASS covered=37/37`. Seven V11/V12 Python suites: 11+7+12+1+4+5+4 tests green. `windows-validation` 2/2 (**248/251**, no `VUID-`), `windows-cpu-only` 2/2 (**217/246**), `linux-cpu` 2/2 (**220/246**). Gates: `VERSION_MANIFEST_PASS`, `DOC_CONSISTENCY_PASS tests=248/251`, `OPENAPI_PASS (37 paths)`, `SECRET_SCAN_PASS (397 files)`, `BENCH_TABLE_PASS rows=8`, `C_ABI_MANIFEST_PASS functions=39`, supply chain `failures: []`, `git diff --check` clean.
- **Files changed:** `src/api/rest/rest_server.cpp`, `scripts/hcs_inference_adapters.py`, `tests/api/test_rest_framing.py`, `tests/unit/test_rest.cpp`, `tests/ui/capture_ui.ps1`, `tests/ui/check_a11y.ps1`, `README.md`, `docs/AGENT_STATUS.md`, `docs/TEST_MATRIX.md`, `docs/v9/RELEASE_GATES.md`, `docs/v9/EVIDENCE_INDEX.md`, `docs/v11/CLAIMS_LEDGER.md`, `docs/v12/V12_MASTERPLAN.md`, this file.
- **Failures:** MSVC `C2676` from `std::filesystem::path::preferred_separator` (`wchar_t`) fixed with explicit `char` separators; a wrong `parents[1]` script path in the new harness fixed to `parents[2]`; Windows path case (`.exe`/`.EXE`) normalised in the parity assertion. No product regression remained after the re-runs.
- **Regressions / unverified:** no new release artifact or tag; the full 6-preset sweep for a V12 RC snapshot remains V12-007. A1 (Authenticode), A2 (clean VM), A3 (Intel/NVIDIA) and a physical Android device remain external blockers.
- **Next single work item:** V12-004 — C ABI/HCSIR/Vulkan parity and fixed CUDA positive/negative fixtures, then V12-005–007.
- **Integration (2026-12-04 09:39 UTC / 10:39 Berlin):** committed the V11/V12 work stream as `2c40d806e07b9d5b2f6aa37aa0d383bc0971c378` on `codex/v12`, checked out `main`, merged the branch (fast-forward from `4845b93`), and pushed `main` (`4845b93..2c40d80`) plus `codex/v12` to `origin`. No tag or release asset was published.
- **CI finding (2026-12-04 09:45 UTC / 10:45 Berlin):** run `47308631197` on `0950657` failed only in `Repository contract gates` / `Scan tracked files`: a synthetic redaction fixture in `scripts/hcs_rsi2.py` matched the token pattern (`V12-F-003`, no real credential). Replaced with a non-GitHub-shaped fixture; `hcs_rsi2.py --self-test` `redacted:true`, 12/12 RSI tests and local `SECRET_SCAN_PASS (421 tracked files)` pass.
- **Hosted CI green (2026-12-04 09:57 UTC / 10:57 Berlin):** `CI` run [`47310499952`](https://github.com/timfromhcs/HCSUDA/actions/runs/47310499952) on `bb9b50bc841c43cde5aaa86db6167a2260055bac` completed `success` with **9/9 jobs** (repository contract gates, `windows-tests`, `windows-cpu-only`, Windows x64 CPU-only tests, Vulkan validation layers, MSVC static analysis, single-file installer, Linux portable CPU-only, WebGPU/WASM). The hosted Windows runner has no physical GPU/loopback browser qualification, so Vulkan/UI results there remain `SKIP`/build-only; local reference-machine evidence above and A1–A3 are unchanged. No tag or release asset.


## Checkpoint `V12-001` — baseline and LoopCD execution contract

- **Time and Git:** 2026-12-04 09:05 UTC / 10:05 Europe/Berlin. Branch `codex/v12`, baseline and HEAD `4845b93195d49edbd3d90ef1144153874c1193bf`, with inherited V11 work in the working tree.
- **Completed:** Reconciled the branch and plans, reviewed primary research and comparison projects, and fixed false LoopCD execution readiness in the native API and experimental Python catalog. Regression tests cover a candidate file and a directory.
- **Evidence and next work:** [V12 Masterplan and execution log](../v12/V12_MASTERPLAN.md#6-ausführungsprotokoll) records files, commands, exits, environment failure V12-F-001, local evidence and the next work item. Signing, a clean VM and other physical GPU vendors remain separate gates.
- **Follow-up at 09:12 UTC / 10:12 Berlin:** Fixed the recurrent Qwen2 layer masks, example roles and masked logit selection. The local offline Qwen2.5-0.5B smoke completed with one training step and three recurrent passes. Also closed the false synthetic-RSI promotion path. The current branch remains a mixed V11/V12 working tree at the baseline SHA. The masterplan records the remaining adapter and release gates.

## Checkpoint `V10-002` — V10 RC2 Hardening: Mobile Vision VLM->SSE, 390px Reflow, Crash Recovery & Fail-Closed Pipelines

- **Timestamps:** `2026-12-02T10:09:00Z` / `2026-12-02T11:09:00+01:00`.
- **Branch and baseline:** `feat/v10-rc2-hardening` atop `main` `fffbded` (`v10.0.0-rc.1`); Lead Agent + `duo_engineer` with exclusive file ownership (`docs/v10/DUO_SUBAGENT_TASK.md`, `docs/v10/DUO_EXCHANGE.md`).
- **Work item:** Close remaining implementable non-external gaps toward V10 Stable: wire `POST /api/v1/mobile/vision` -> bounded in-memory frame + optional local `SmolVLM2-500M` (`llama-mtmd-cli` `-lv 0 --no-log-timestamps`) -> `POST /api/v1/agent/stream` (`include_mobile_frame` / `#pinMobile` + `#mobileVisionBadge`), add `390x844` mobile reflow check in `tests/ui/check_e2e_workflows.py` + CSS responsive canvas rules, add abrupt process-crash & corrupt `.tmp` recovery harness (`tests/reliability/check_crash_recovery.py`), fix stale binary paths and fail-closed `--use-vlm` handling in `scripts/{hcs_vlm_sorter,hcs_sdturbo_distill}.py`, bump version manifest to `10.0.0-rc.2` / `10.0.0rc2`, and re-run full 6-preset sweep + artifacts + release.
- **Files changed:** `include/hcsuda/hcsuda_version.h`, `python/{pyproject.toml,README.md,hcsuda/__init__.py}`, `src/inference/runtime/inference_runtime.cpp`, `src/api/rest/{rest_server.{h,cpp},studio/{index.html,app.js,studio.css}}`, `docs/api/openapi.json`, `scripts/{hcs_vlm_sorter.py,hcs_sdturbo_distill.py}`, `tests/{unit/test_api.cpp,unit/test_rest.cpp,api/test_rest_framing.py,ui/check_e2e_workflows.py,scripts/test_pipeline_scripts.py,reliability/check_crash_recovery.py}`, `docs/screenshots/v10/*`, `README.md`, `docs/{TEST_MATRIX,AGENT_STATUS,KNOWN_LIMITATIONS}.md`, `docs/release/{RELEASE_NOTES,RELEASE_CHECKLIST,STABLE_GATE_STATUS,sbom.json}`, `docs/v9/{CLAIMS_LEDGER,UI_TEST_MATRIX,EVIDENCE_INDEX,RELEASE_GATES,STATUS}.md`, `docs/v10/*`.
- **Tests & sweeps actually run (all exit 0):**
  - `windows-tests`: **7/7 CTest**, **247 passed, 3 skipped, 0 failed (250 selected)**
  - `windows-validation` (`VK_LAYER_KHRONOS_validation`): **7/7 CTest**, **247/250**
  - `windows-analyze` (Debug `/analyze`): **7/7 CTest**, **247/250**
  - `windows-release`: **7/7 CTest**
  - `windows-cpu-only`: **7/7 CTest**, **216/245**
  - `linux-cpu` (Ubuntu WSL, GCC 15.2.0): **2/2 CTest**, **219/245**
  - Reliability/Pipeline/Vision/UI: `CRASH_RECOVERY_PASS ... orphans=0`, `test_pipeline_scripts.py` **5/5 OK**, live `SmolVLM2-500M` `mobile/vision` (`"The image is green."`) -> `agent/stream` (`mobile_frame_attached:true`), `OPENAPI_LIVE_ROUTES_PASS covered=34/34`, `UDP_DISCOVERY_PASS`, `C_ABI_MANIFEST_PASS functions=39`, `MCP_SDK_SMOKE_PASS sdk=1.27.2`, `WASM_TEST_PASS kernels=21`, `PYTHON_HCSUDA_TEST_PASS 10.0.0-rc.2`, `test_upscale_onnx.py` **7/7 OK**, `check_routes.py` **9/9 PASS**, `check_e2e_workflows.py` **10 workflows PASS** (incl. `390x844` mobile reflow).
  - Packaging: `HCSUDA-v10.0.0-Setup-x64-Vulkan.exe` (`bcc106c5…`, `SETUP_EXE_PASS`), `HCSUDA-v10.0.0-Setup-x64-CPU.exe` (`1c6955ff…`, `SETUP_EXE_PASS`), `hcsuda-10.0.0rc2-py3-none-any.whl` (`4544a238…`, `WHEEL_SMOKE_PASS`), `SHWTY-Mobile-v10.0.0.apk` (`28d0ef0c…`, `apksigner` v2+v3 verified).
- **Blockers:** External owner blockers A1 (Authenticode signing), A2 (clean disposable Windows 11 VM), A3 (Intel/NVIDIA hardware) and physical Android device execution remain open and disclosed.

## Checkpoint `V10-001` — V10 Duo implementation, ONNX Real-ESRGAN 4x, Mobile Voice & `10.0.0-rc.1` artifacts

- **Timestamps:** `2026-12-02T09:05:50Z` / `2026-12-02T10:05:50+01:00`.
- **Branch and baseline:** `feat/v10-release` atop `main` `25fbdaa` (PR #6 `feat/v9.5-udp-discovery`); Lead Agent + bounded `duo_engineer` subagent with exclusive file ownership (`docs/v10/V10_MASTERPLAN.md`, `docs/v10/DUO_SUBAGENT_TASK.md`, `docs/v10/DUO_EXCHANGE.md`).
- **Work item:** Execute V10 release fixes & plan: fix `ast-grep` MCP (`AST_GREP_BIN` + `node`) and `system-one-jev` (`D:\` paths), resolve Real-ESRGAN 4x (`V9.5-F-007`) via `.venv` ONNX Runtime, fix SHWTY Mobile 64 KiB vision bug, add Push-to-Talk Voice (`RECORD_AUDIO` -> `POST /api/v1/mobile/voice` -> `whisper-cli`), bump to `10.0.0-rc.1`, run full 6-preset sweep, capture V10 Studio screenshots, build dual installers + wheel + APK, and align `README.md` and release docs.
- **Files changed:** `CMakeLists.txt`, `include/hcsuda/hcsuda_version.h`, `python/{pyproject.toml,README.md,hcsuda/__init__.py}` (untracked stale `.pyc`), `scripts/{hcs_upscale_onnx.py,build_android_apk.ps1}`, `src/inference/runtime/inference_runtime.{h,cpp}`, `tools/hcsinfer/main.cpp`, `src/api/rest/rest_server.cpp`, `docs/api/openapi.json`, `android/shwty-mobile/{AndroidManifest.xml,java/com/hcsuda/shwty/MainActivity.java}`, `tests/{unit/test_api.cpp,unit/test_rest.cpp,unit/test_train_and_compat.cpp,api/test_rest_framing.py,inference/test_upscale_onnx.py}`, `docs/screenshots/v10/*.png`, `docs/v10/*`, `README.md`, `docs/{TEST_MATRIX,AGENT_STATUS,KNOWN_LIMITATIONS}.md`, `docs/release/{RELEASE_NOTES,RELEASE_CHECKLIST,STABLE_GATE_STATUS,sbom.json}`, `docs/v9/{CLAIMS_LEDGER,UI_TEST_MATRIX,EVIDENCE_INDEX,RELEASE_GATES,STATUS}.md`.
- **Tests & sweeps actually run (all exit 0):**
  - `windows-tests`: **7/7 CTest**, **247 passed, 3 skipped, 0 failed (250 selected)**
  - `windows-validation` (`VK_LAYER_KHRONOS_validation`): **7/7 CTest**, **247/250**
  - `windows-analyze` (Debug `/analyze`): **7/7 CTest**, **247/250**
  - `windows-release`: **7/7 CTest**
  - `windows-cpu-only`: **7/7 CTest**, **216/245**
  - `linux-cpu` (Ubuntu WSL, GCC 15.2.0): **2/2 CTest**, **219/245**
  - REST/UDP/MCP/Python/Inference: `OPENAPI_LIVE_ROUTES_PASS covered=34/34`, `UDP_DISCOVERY_PASS`, `MCP_STDIO_FRAMING_PASS`, `MCP_SDK_SMOKE_PASS sdk=1.27.2`, `PYTHON_HCSUDA_TEST_PASS 10.0.0-rc.1`, `test_upscale_onnx.py` **7/7** (incl. `real_esrgan_x4.onnx`), `hcsinfer upscale` `512×512 → 2048×2048`, `TTS_HELPER_PASS`, `IMAGE_STUDIO_CLI_PASS`, `TRAINING_CPU_VULKAN_PARITY_PASS`, `test_shwty_dataset_split.py` 4/4, `test_v95_benchmark_runner.py` 3/3, `test_v95_holdout_metrics.py` 11/11.
  - Packaging & UI: `HCSUDA-v10.0.0-Setup-x64-Vulkan.exe` (`3adc2338…`, `SETUP_EXE_PASS`), `HCSUDA-v10.0.0-Setup-x64-CPU.exe` (`e031be38…`, `SETUP_EXE_PASS`), `hcsuda-10.0.0rc1-py3-none-any.whl` (`116e09c1…`, `WHEEL_SMOKE_PASS`), `SHWTY-Mobile-v10.0.0.apk` (`0c4927cf…`, `apksigner` v2+v3 verified), 9-tab Studio route sweep `PASS` at 1280×800 (`docs/screenshots/v10/*.png`).
- **Blockers:** External owner blockers A1 (Authenticode signing), A2 (clean disposable Windows 11 VM), A3 (Intel/NVIDIA hardware) and physical Android device execution remain open and disclosed.

## Checkpoint `V9.5-011b` — opt-in UDP LAN discovery

- **Timestamps:** `2026-12-02T08:22:22Z` / `2026-12-02T09:22:22+01:00`.
- **Branch and baseline:** `feat/v9.5-udp-discovery` atop `main` `1e2d299`; single agent.
- **Work item:** close the last unimplemented `V9.5-011` item — discovery of the host's HTTP port on the LAN without typing an address.
- **Files changed:** `tools/hcsbridge-rest/main.cpp` (`--discovery-port`, UDP listener thread that answers only `HCSUDA-DISCOVER`, joined cleanly on shutdown), `tests/api/test_udp_discovery.py` (new), `android/shwty-mobile/.../MainActivity.java` (`Discover host (LAN)` button using a broadcast probe), `docs/{KNOWN_LIMITATIONS}.md`, `README.md`, `docs/v9/{STATUS,EVIDENCE_INDEX,CLAIMS_LEDGER,UI_TEST_MATRIX}.md`.
- **Behavior:** with `--lan`, the bridge binds UDP `--discovery-port` (default 8711) on the same interface and replies `{"service":"hcsuda","proto":1,"http_port":N}` to a datagram that begins with `HCSUDA-DISCOVER`; anything else is ignored. Without `--lan` there is no UDP socket at all. The reply is unauthenticated by design and reveals only the HTTP port; pairing is still required to obtain the bearer token.
- **Tests actually run (all exit 0):** `cmake --build --preset windows-tests --target hcsbridge-rest`; `python tests/api/test_udp_discovery.py build/windows-tests/RelWithDebInfo/hcsbridge-rest.exe` → `UDP_DISCOVERY_PASS lan_reply=1 silent_without_lan=1 ignores_non_magic=1` (covers the reply, the empty case without `--lan`, and rejection of a non-magic datagram); APK rebuild → `APK_BUILD_PASS bytes=16792 sha256=75d01b3c…` (debug-signed).
- **Failure IDs:** none added.
- **Honest caveats:** UDP broadcast can be blocked by some networks/AP isolation, so manual entry remains; no physical phone has run the discovery button; the published RC's APK predates this button. No C++ unit-test count change (this is a Python network harness, not a CTest target).
- **Next single work item:** re-run the gates and the 6-preset sweep for this branch, merge to `main`, confirm CI green.
- **Blockers:** A1/A2/A3 owner-only; physical Android device and upstream Real-ESRGAN external.

## Checkpoint `V9.5-010c` — mobile vision intake and APK frame upload

- **Timestamps:** `2026-12-02T08:16:17Z` / `2026-12-02T09:16:17+01:00`.
- **Branch and baseline:** `feat/v9.5-mobile-vision` atop `main` `f601de8`; single agent.
- **Work item:** close the remaining implementable `V9.5-010`/`V9.5-012` gap — phone **frame intake** (the masterplan's "phone screenshot/camera frame context injection") — end to end, server and APK.
- **Files changed:** `src/api/rest/rest_server.h` (`MobileSession` process state on `RestConfig`), `src/api/rest/rest_server.cpp` (strict base64 decoder, `POST /api/v1/mobile/vision`, `last_mobile_frame` in `/api/v1/mobile/status`), `tools/hcsbridge-rest/main.cpp` (owns the session), `tests/unit/test_rest.cpp` (`rest_mobile_vision_accepts_and_records_frames`), `tests/api/test_rest_framing.py` (vision route + TTS probe timeout), `android/shwty-mobile/.../MainActivity.java` (capture the app window to a ≤360 px PNG and POST it), `docs/api/openapi.json` (33 paths), `docs/{TEST_MATRIX,AGENT_STATUS,KNOWN_LIMITATIONS}.md`, `README.md`, `docs/v9/{FAILURES,STATUS,EVIDENCE_INDEX,CLAIMS_LEDGER,UI_TEST_MATRIX}.md`.
- **Behavior:** `POST /api/v1/mobile/vision` requires the bearer token, validates base64 + PNG/JPEG magic, computes an FNV-1a content id, records `{format, bytes, frame_id}` in process memory, and returns it. `GET /api/v1/mobile/status` now reports `last_mobile_frame`. The raw frame is never written to disk and never uploaded.
- **Tests actually run (all exit 0):** `cmake --build --preset windows-tests --target hcs_tests hcsbridge-rest`; `hcs_tests.exe` → **246 passed, 3 skipped, 0 failed (249 selected)** with the new test `PASS`; `python tests/api/test_rest_framing.py …` → `OPENAPI_LIVE_ROUTES_PASS covered=33/33`; `check-openapi.ps1` → `OPENAPI_PASS (33 paths)`; `check-doc-consistency.ps1` → `DOC_CONSISTENCY_PASS tests=246/249`; APK rebuild → `APK_BUILD_PASS bytes=16792 sha256=224c7216…` and `apksigner verify` shows the debug signer.
- **Failure IDs:** `V9.5-F-009` added and resolved (cold-cache TTS probe timeout in the live-route harness).
- **Honest caveats:** the vision endpoint records a **descriptor only** — no OCR/VLM inference and not yet injected into the agent prompt; the APK sends its own app-window frame, not a system screenshot; **UDP discovery and push-to-talk remain unimplemented**; no physical Android device has run it. The **published RC keeps the earlier APK** (`d86d95dc…`); the newer APK (`224c7216…`) is on `main` and will ship in the next RC/stable build.
- **Next single work item:** repeat the 6-preset sweep for this branch, merge to `main`, and confirm CI green (browser targets SKIP on hosted CI).
- **Blockers:** A1/A2/A3 owner-only; physical Android device and upstream Real-ESRGAN remain external.

## Checkpoint `V9.5-015c` — `main` CI green after the UI-wrapper fix

- **Timestamps:** `2026-12-02T08:00:00Z` / `2026-12-02T09:00:00+01:00` (approx).
- **Branch and baseline:** `main` @ `bfa57c8` (merge of PR #3 containing the `V9.5-F-007`/`V9.5-F-008` fixes).
- **Result:** GitHub Actions `CI` run **`46835556397` on `bfa57c8` completed `success`**, no failed jobs (Repository contract gates, Windows x64 windows-tests, windows-cpu-only, CPU-only tests, Vulkan validation layers, MSVC static analysis, single-file installer, Linux CPU-only gate, WebGPU/WASM demo). The `Python Wheels (Cross-Platform)` workflow had already passed on `2525245`.
- **Effect of the fix:** the three browser-dependent targets (`hcs_ui_keyboard`, `hcs_ui_routes`, `hcs_ui_e2e`) now report `SKIP` and exit `0` on the hosted runner instead of raising `NativeCommandError`. They were verified **locally** in `V9.5-010b`/`V9.5-014`.
- **Honest scope:** a hosted Windows runner has **no browser and no GPU**, so this green run is a build/CPU-fallback/static-UI result, **not** hardware qualification or full UI evidence. Browser E2E, physical Vulkan, clean-VM and signing evidence remain local or externally blocked (A1–A3).
- **Files changed:** `docs/v9/{STATUS,UI_TEST_MATRIX}.md`.
- **Failure IDs:** none new; `V9.5-F-008` is confirmed fixed by this run.
- **Next single work item:** none outstanding that is not externally blocked — remaining V9.5 gaps are A1 (signing), A2 (clean VM), A3 (Intel/NVIDIA), a physical Android device, and the upstream Real-ESRGAN limitation (`V9.5-F-007`).
- **Blockers:** A1/A2/A3 owner-only; Android device and upstream ESRGAN are external.

## Checkpoint `V9.5-010b` — multimodal pipeline verified, upscale fail-closed, CI wrapper fix

- **Timestamps:** `2026-12-02T07:46:06Z` / `2026-12-02T08:46:06+01:00`.
- **Branch and baseline:** `feat/v9.5-rc1-checkpoint` (post-release fix branch) atop `main` `2525245`; single agent.
- **Work item:** finish `V9.5-010` (multimodal/security hardening) and fix the real `main` CI failure discovered after the release.
- **Pipeline re-verification (`artifacts/v9.5/pipeline/`, Radeon 680M Vulkan):**
  - `hcsinfer probe` → `llama-cli`, `llama-finetune`, `sd-cli`, `whisper-cli`, `.venv` TTS all detected.
  - TTS → STT round trip: Piper `en_US-lessac-high` → `tts-en.wav` (248,364 bytes, `PIPER_OK`), then whisper
    `ggml-base-q5_1.bin` → transcript *"Hello from HCCUDA Studio, the V9.5 local pipeline is verified and to end."* (exit 0).
  - SD-Turbo `steps=4, cfg=1.0` 512×512 → real PNG (445,507 bytes) that I visually inspected (obsidian rack with cyan coolant tubes). `sd-cli` logs `conv2d direct … probe output check failed` and falls back from the direct-conv path.
  - **Real-ESRGAN 4× upscale does not work** with the pinned `sd-cli.exe` (`unknown format … real_esrgan_x4.onnx`), and previously exited `0` anyway (`V9.5-F-007`).
- **Files changed:** `tools/hcsinfer/main.cpp` (fail closed when `--upscale` is requested but the output is not enlarged), `tests/ui/check_keyboard.ps1`, `tests/ui/check_routes.ps1`, `tests/ui/check_e2e_workflows.ps1` (robust dependency probe so the SKIP path is reachable; `V9.5-F-008`), `docs/KNOWN_LIMITATIONS.md`, `docs/v9/{FAILURES,STATUS,EVIDENCE_INDEX}.md`.
- **Tests actually run (all exit 0):** `--upscale` with the broken ONNX → exit `1` with `error: --upscale was requested but the output is 512x512, not larger than 512x512`; non-upscale SD-Turbo → exit `0`; the dependency probe no longer throws under `$ErrorActionPreference = 'Stop'` (`NO-THROW probe=1`); `check_keyboard.ps1` → `{"distinct_focusable": 38, "failures": [], "result": "PASS"}`; `ctest --preset windows-tests` → **7/7**.
- **CI finding:** `main` run `46832851207` (head `2525245`) **failed** the `Windows x64 (windows-tests)` job in the `Test` step because the three UI wrappers aborted on the missing `websocket-client` instead of skipping. Root cause and fix recorded as `V9.5-F-008`. The `Python Wheels (Cross-Platform)` workflow passed on `2525245`.
- **Failure IDs:** `V9.5-F-007` and `V9.5-F-008` added and resolved.
- **Regressions / unverified:** the CI re-run on the fixed commit has not happened yet (this branch must be merged first). A physical Android device and the A2/A3 hardware gates remain open.
- **Next single work item:** merge this branch's fix to `main`, push, and confirm the new CI run on `main` is green (or record exactly which job fails).
- **Blockers:** A1/A2/A3 owner-only.

## Checkpoint `V9.5-015b` — merged to `main` and published `v9.5.0-rc.1`

- **Timestamps:** `2026-12-02T07:29:39Z` / `2026-12-02T08:29:39+01:00`.
- **Branch and baseline:** `feat/v9.5` (32 commits) merged into `main` with `--no-ff`; merge commit **`2525245`**; starting `main` was `d4aae3e` (equal to `origin/main`).
- **Owner authorization:** explicit owner decision to merge to `main` and publish the RC (recorded in the session question on 2026-12-02).
- **Actions performed:**
  - Pre-merge contract gates all green: `VERSION_MANIFEST_PASS`, `DOC_CONSISTENCY_PASS tests=245/248`, `OPENAPI_PASS (32 paths)`, `SECRET_SCAN_PASS (374 files)`, supply chain `failures: []`, `BENCH_TABLE_PASS`, `C_ABI_MANIFEST_PASS 39`.
  - Hygiene fix before merge: untracked generated `python/build/` and `python/hcsuda.egg-info/` (they had drifted to `9.0.0-rc.1`) and added them to `.gitignore`; the wheel builds from `python/hcsuda/` sources.
  - `git push origin main` → `d4aae3e..2525245`.
  - `git tag -a v9.5.0-rc.1` → pushed.
  - `gh release create v9.5.0-rc.1 --prerelease` with 9 assets: Vulkan installer, CPU installer (each with `.sha256`), APK (with `.sha256`), wheel, `SHA256SUMS-v9.5.0-rc.1.txt`, and `sbom.json`.
- **Release:** <https://github.com/timfromhcs/HCSUDA/releases/tag/v9.5.0-rc.1> — verified `prerelease: true`, `draft: false`, tag `v9.5.0-rc.1`, 9 assets present.
- **CI on `2525245`:** `Python Wheels (Cross-Platform)` completed **success** (the same workflow had failed on `d4aae3e`). The `CI` workflow run `46832851207` was still **in progress** at the time of writing, with already-successful jobs: Windows CPU-only tests, Linux portable CPU-only gate, windows-cpu-only, Vulkan validation layers, MSVC static analysis, WebGPU/WASM demo, repository contract gates; `windows-tests` and `single-file installer` jobs still running. A hosted Windows runner has no physical GPU, so its `windows-tests` pass is a CPU-fallback run, **not** hardware qualification.
- **Honest caveats:** installers remain **unsigned** (A1); no clean disposable VM (A2); no Intel/NVIDIA hardware (A3). LAN mode has no TLS; the APK is debug-signed and lacks push-to-talk/vision/UDP discovery. Held-out AI metrics are weak and published as measured.
- **Failure IDs:** none added.
- **Next single work item:** `V9.5-010b` — re-verify the local multimodal pipeline (TTS → STT → agent SSE → VLM sort → SD-Turbo → ESRGAN) and confirm the CI run `46832851207` result on `2525245`.
- **Blockers:** stable `v9.5.0` remains blocked by A1–A3; the RC is published with them disclosed.

## Checkpoint `V9.5-010a` — fail-closed bounds for the new V9.5 endpoints

- **Timestamps:** `2026-12-01T23:27:28Z` / `2026-12-02T00:27:28+01:00`.
- **Branch and baseline:** `feat/v9.5` @ starting HEAD `b261987`; single agent.
- **Work item:** start `V9.5-010` (multimodal/security hardening) with the security-relevant part for the endpoints added in this session — prove the new LAN/mobile/RSI surface fails closed on wrong methods, invalid dimensions, non-object JSON and oversized bodies.
- **Files changed:** `tests/unit/test_rest.cpp` (`rest_mobile_and_rsi_negative_bounds`), `docs/TEST_MATRIX.md`, `README.md`, `docs/AGENT_STATUS.md`, this checkpoint.
- **Tests actually run (all exit 0):** `cmake --build --preset windows-tests --target hcs_tests`; `hcs_tests.exe` → **245 passed, 3 skipped, 0 failed (248 selected)** with the new test `PASS`; `ctest --preset windows-tests` → **7/7**; `check-doc-consistency.ps1` → `DOC_CONSISTENCY_PASS tests=245/248`. Logs in `artifacts/v9.5/tests/{build-negative-bounds,unit-negative-bounds,sweep-tests-final}.log`.
- **Assertions added:** `POST /api/v1/mobile/status` → `404`; `GET /api/v1/rsi/cycle` → `404`; `POST /api/v1/mobile/screen` with `9999x9999` → `400`; `POST /api/v1/mobile/pair` with a JSON array → `400`; a 70 KiB body → `413`.
- **Regressions / unverified:** this closes the endpoint-bounds part of `V9.5-010`. The audio/vision pipeline re-verification (Kokoro/Piper TTS → Whisper STT → agent SSE → VLM sort → SD-Turbo → ESRGAN) has **not** been re-run in this session and stays open; the full sweep numbers above are from `V9.5-015a` (before this one extra test, hence 244/247 there and 245/248 here).
- **Failure IDs:** none added.
- **Next single work item:** `V9.5-010b` (re-verify the multimodal pipeline end-to-end) and then the owner release decision for `v9.5.0-rc.1`.
- **Blockers:** A1/A2/A3 owner-only; release publication awaits explicit owner approval (`AGENTS.md` §2.1, rule 11).

## Checkpoint `V9.5-015a` — full 6-preset verification sweep

- **Timestamps:** `2026-12-01T23:20:00Z` / `2026-12-02T00:20:00+01:00`.
- **Branch and baseline:** `feat/v9.5` @ `d4d6a8c`; single agent, presets run sequentially because the host is memory-constrained (see `V9.5-F-003`).
- **Work item:** re-verify every supported preset against the current `feat/v9.5` tree before any merge/release decision (roadmap `V9.5-015`, gates G1/G2/G3).
- **Sweep results (all exit 0; logs in `artifacts/v9.5/tests/sweep-*.log`):**

  | Preset | Unit tests | CTest |
  |---|---|---|
  | `windows-tests` (RelWithDebInfo, Vulkan) | 244 passed, 3 skipped, 0 failed (247) | 7/7 |
  | `windows-validation` (Debug, `VK_LAYER_KHRONOS_validation`) | 244 / 3 / 0 (247) | 7/7 |
  | `windows-release` (Release, Vulkan) | 244 / 3 / 0 (247) | 7/7 |
  | `windows-analyze` (Debug) | 244 / 3 / 0 (247) | 7/7 |
  | `windows-cpu-only` (Release, no Vulkan) | 213 passed, 29 skipped, 0 failed (242) | 7/7 |
  | `linux-cpu` (Ubuntu WSL, GCC, no Vulkan) | 216 passed, 26 skipped, 0 failed (242) | 2/2 |

- **Files changed:** `tests/ui/check_e2e_workflows.py` (`wait_until` default timeout 8 s → 20 s), `README.md`, `docs/TEST_MATRIX.md`, `docs/AGENT_STATUS.md`, `docs/v9/FAILURES.md`, this checkpoint.
- **Failure IDs:** `V9.5-F-006` added and resolved (flaky E2E SSE wait under the loaded sweep).
- **Regressions / unverified:** `windows-analyze` uses `ctest --test-dir build/windows-analyze -C Debug` because no `windows-analyze` **test** preset exists (documented here to avoid the earlier `No such test preset` mis-invocation). Physical Intel/NVIDIA and a clean disposable VM remain unverified (A2/A3).
- **Next single work item:** `V9.5-015b` — owner decision on merging `feat/v9.5` → `main` and publishing the `v9.5.0-rc.1` release (installers, APK, wheel, SBOM, digests). The RC is complete and publishable with A1–A3 disclosed.
- **Blockers:** A1 (Authenticode), A2 (clean VM), A3 (Intel/NVIDIA) — owner-only; publication itself needs explicit owner approval per `AGENTS.md` §2.1 and rule 11.

## Checkpoint `V9.5-014` — V9.5 screenshot gallery and clean README

- **Timestamps:** `2026-12-01T23:05:46Z` / `2026-12-02T00:05:46+01:00`.
- **Branch and baseline:** `feat/v9.5` @ starting HEAD `23f52f3`; single agent.
- **Work item:** capture the versioned Studio screenshot gallery across every tab and rewrite `README.md` cleanly for V9.5 + SHWTY Mobile with zero stale V1–V8 numbers (roadmap `V9.5-014`; gates G7/G13).
- **Files changed:** `README.md` (full V9.5 rewrite: dual installers, APK, LAN mode, honest held-out AI table, benchmark block preserved), `docs/screenshots/v9.5/*.png` (4 tracked gallery images), `tests/ui/check_routes.py` (evidence commit now read from `git rev-parse HEAD`), `docs/v9/{FAILURES,STATUS,EVIDENCE_INDEX}.md`.
- **Screenshot evidence:** `tests/ui/check_routes.ps1` → `{"failed": [], "result": "PASS", "tabs": 9}` at 1280×800, 9 tab PNGs under `artifacts/v9.5/screenshots/routes/`, sweep metadata `artifacts/v9.5/screenshots/route-sweep.json` (now recording `commit 23f52f3…`, the run's real HEAD). I **viewed** `route-all-1280x800.png` (Overview: runtime `ok`, version `9.5.0-rc.1`, 2 devices, UMA budget table) and `route-train-tab-1280x800.png` (SD-Turbo/VLM pipeline, Auto-RSI toggle `OFF`, TIES-DARE selector, RSI loss chart) and confirmed they render correctly.
- **Gates (all exit 0):** `check-doc-consistency.ps1` → `DOC_CONSISTENCY_PASS version=9.5.0-rc.1 tag=v9.5.0-rc.1 tests=244/247`; `check_bench_table.py` → `BENCH_TABLE_PASS rows=8`; `git diff --check` clean.
- **Failure IDs:** `V9.5-F-005` added and resolved (route-sweep evidence hard-coded a stale commit).
- **Regressions / unverified:** EN/DE/FR switching is covered by the `hcs_ui_e2e` assertions rather than separate screenshots; sub-500px widths remain unverified (headless Chrome floors at 500px). A full screen-reader pass is still not performed.
- **Next single work item:** `V9.5-015` — run the full 6-preset sweep, merge `feat/v9.5` → `main`, push, and publish the `v9.5.0-rc.1` GitHub release with the installers, APK, wheel, SBOM and SHA-256 digests.
- **Blockers:** A1/A2/A3 remain owner-only; the release candidate is publishable with them disclosed.

## Checkpoint `V9.5-013` — dual Windows installers and the 9.5.0 wheel

- **Timestamps:** `2026-12-01T23:02:10Z` / `2026-12-02T00:02:10+01:00`.
- **Branch and baseline:** `feat/v9.5` @ starting HEAD `de980c5`; single agent.
- **Work item:** produce and verify the dual single-file Windows installers (Vulkan + CPU) and the Python wheel (roadmap `V9.5-013`, gates G9/G10).
- **Files added:** `tests/installer/test_setup_exe.ps1` (real EXE install → doctor → reinstall → uninstall sandbox with system-file hash guard). Evidence: `artifacts/v9.5/install/release-artifacts.json`, `artifacts/v9.5/install/setup-exe-tests.log`, `artifacts/v9.5/python/wheel-build.log`, and the staged artifacts under `artifacts/`.
- **Artifacts produced:**
  - `HCSUDA-v9.5.0-Setup-x64-Vulkan.exe` — 9,573,376 bytes, SHA-256 `5db76306…` (from `windows-tests`, Vulkan ON).
  - `HCSUDA-v9.5.0-Setup-x64-CPU.exe` — 2,189,312 bytes, SHA-256 `1a457931…` (from `windows-cpu-only`, Vulkan OFF).
  - `hcsuda-9.5.0rc1-py3-none-any.whl` — 3,387 bytes, SHA-256 `a990fa17…`.
  - `SHWTY-Mobile-v9.5.0.apk` — SHA-256 `d86d95dc…` (from `V9.5-012`).
- **Tests / tools run (all exit 0):** `cmake --build --preset windows-tests --target HCSUDA-Setup-x64`; `cmake --preset windows-cpu-only` + build of the same target; `tests/installer/test_setup_exe.ps1` on both EXEs → `SETUP_EXE_PASS variant=Vulkan … installed_exes=10 user_data_preserved=true system_files_checked=1` and the same for `CPU`; `python -m build --wheel --outdir … python` → `hcsuda-9.5.0rc1-py3-none-any.whl`; isolated `pip install --target` smoke → `WHEEL_SMOKE_PASS version=9.5.0-rc.1 native=n/a`.
- **Honest caveats:** both EXEs are **unsigned** (A1). The sandbox test is a per-user TEMP environment, **not** a clean disposable VM (A2). The wheel is pure-Python with no native binding, so it performs no device probe or kernel dispatch.
- **Regressions / unverified:** no C++/source change in this slice, so no rebuild of the test suite was required; the previously green `windows-tests` results still stand. `docs/release/sbom.json` is unchanged and still passes the supply-chain gate.
- **Failure IDs:** none added.
- **Next single work item:** `V9.5-014` — capture the versioned screenshot gallery across tabs/resolutions and rewrite `README.md` cleanly for V9.5 + SHWTY Mobile; then `V9.5-010` multimodal/security hardening.
- **Blockers:** A1 (signing), A2 (clean VM), A3 (Intel/NVIDIA hardware) remain owner-only.

## Checkpoint `V9.5-012` — headless `SHWTY-Mobile-v9.5.0.apk`

- **Timestamps:** `2026-12-01T22:55:38Z` / `2026-12-01T23:55:38+01:00`.
- **Branch and baseline:** `feat/v9.5` @ starting HEAD `2fe8b1b`; single agent.
- **Work item:** build `SHWTY Mobile` as a real Android APK without Android Studio/Gradle, so a phone on the LAN can pair with the host and use the agent (roadmap `V9.5-012`).
- **Files added:** `android/shwty-mobile/AndroidManifest.xml`, `android/shwty-mobile/java/com/hcsuda/shwty/MainActivity.java` (dependency-free: `HttpURLConnection` + `org.json`; off-UI-thread I/O; pairing, status, SSE chat), `scripts/build_android_apk.ps1` (aapt2 → javac → d8 → add `classes.dex` → zipalign → apksigner; picks the first SDK that actually contains build-tools 35.0.1). Evidence: `artifacts/v9.5/android/apk-build.json`, `artifacts/SHWTY-Mobile-v9.5.0.apk(.sha256)`.
- **Build result:** `APK_BUILD_PASS bytes=12696 sha256=d86d95dc7d7dc7a2…`. Verified with `apksigner verify` (**v2+v3 signed**, 1 signer, debug keystore) and `aapt2 dump badging`: package `com.hcsuda.shwty`, versionCode `95000`, versionName `9.5.0`, minSdk `24`, targetSdk `35`, launchable activity `com.hcsuda.shwty.MainActivity`, permissions `INTERNET` + `ACCESS_NETWORK_STATE`; contents `AndroidManifest.xml`, `resources.arsc`, `classes.dex`, `META-INF/*`.
- **Tests / tools run:** `powershell -NoProfile -ExecutionPolicy Bypass -File scripts/build_android_apk.ps1` exit 0; `apksigner verify --print-certs` → Verifies; `apksigner`/`aapt2 dump badging`/`jar --list` inspected. No C++ source changed, so no C++ rebuild was needed for this slice.
- **Honest caveats:** the APK is **debug-signed**, not release-signed; it implements pairing, status and SSE chat only. **Push-to-talk voice, in-app camera/vision import, and UDP discovery are not implemented.** No physical Android device was tested; the artifact's bytes are not reproducible because zip entry timestamps differ per build. All recorded in `docs/KNOWN_LIMITATIONS.md` and `CLAIMS_LEDGER.md`.
- **Regressions / unverified:** physical-device pairing/chat is `unverified` (no device). `windows-cpu-only`/`linux-cpu` counts remain from `V9-065` until `V9.5-015`.
- **Failure IDs:** none added (the first build attempt failed on a stale `ANDROID_SDK_ROOT` and a PowerShell splat bug; both were harness defects fixed before any success claim).
- **Next single work item:** `V9.5-013` — produce and verify the dual Windows single-file installers (`HCSUDA-v9.5.0-Setup-x64-Vulkan.exe` and `-CPU.exe`) plus the Python wheel, with install/upgrade/uninstall checks.
- **Blockers:** A1 (Authenticode certificate) keeps the installers unsigned; A2 (clean VM) and A3 (physical Intel/NVIDIA) unchanged.

## Checkpoint `V9.5-011` — opt-in LAN mode with pairing and mobile endpoints

- **Timestamps:** `2026-12-01T22:51:44Z` / `2026-12-01T23:51:44+01:00`.
- **Branch and baseline:** `feat/v9.5` @ starting HEAD `79570ed`; single agent, memory-safe sequential execution.
- **Work item:** make the host reachable by `SHWTY Mobile` on the LAN — but only on explicit opt-in — with a mandatory pairing step, and add the mobile endpoints (gate G8/G12).
- **Files changed:** `src/api/rest/rest_server.h` (`lanEnabled`, `pairingCode` in `RestConfig`), `src/api/rest/rest_server.cpp` (pre-auth `POST /api/v1/mobile/pair`, authenticated `GET /api/v1/mobile/status`, `/api/v1/mobile/screen` reusing the real visuals-frame handler), `tools/hcsbridge-rest/main.cpp` (`--lan`, `--bind`, `--pairing-code`; deterministic binding via `inet_pton`), `tests/unit/test_rest.cpp` (`rest_mobile_pairing_and_lan_status`), `tests/api/test_rest_framing.py` (LAN-mode live route sweep), `docs/api/openapi.json` (32 paths), `docs/{TEST_MATRIX,AGENT_STATUS,KNOWN_LIMITATIONS}.md`, `README.md`, `docs/v9/{STATUS,EVIDENCE_INDEX,CLAIMS_LEDGER}.md`.
- **Behavior:** loopback stays the default. `--lan` enables LAN mode; unless `--bind` overrides it, the server binds all interfaces and prints a 6-digit pairing code. A phone exchanges the code once for the per-process bearer token at `POST /api/v1/mobile/pair`; every other endpoint still requires the token. Pairing returns `404` when LAN mode is off, so a loopback-only server never advertises it.
- **Tests actually run (all exit 0):** `hcs_tests.exe` **244 passed, 3 skipped, 0 failed (247 selected)**; `ctest --preset windows-tests` **7/7**; `python tests/api/test_rest_framing.py build/windows-tests/RelWithDebInfo/hcsbridge-rest.exe` → `REST_HTTP_FRAMING_PASS`, `MCP_HTTP_LOOPBACK_PASS`, `MCP_HTTP_LOCAL_CLIENT_PASS`, `REST_TRANSLATION_JOBS_PASS`, **`OPENAPI_LIVE_ROUTES_PASS covered=32/32`**; `check-openapi.ps1` `OPENAPI_PASS (32 paths, 8 required endpoints)`.
- **Honest caveats:** LAN mode has **no TLS**, the 6-digit code is bounded only by the request rate limit, `/mobile/vision` and UDP discovery are not implemented, and `/mobile/screen` is a compute frame (not desktop capture). All recorded in `docs/KNOWN_LIMITATIONS.md` and `CLAIMS_LEDGER.md`.
- **Regressions / unverified:** no physical Android device was paired in this slice; the phone-side client is `V9.5-012`. `windows-cpu-only`/`linux-cpu` counts remain from `V9-065` until `V9.5-015`.
- **Failure IDs:** none added (the `test_rest_framing.py` edit briefly broke the jobs block during editing; repaired before the run, so no failure ID is warranted).
- **Next single work item:** `V9.5-012` — headless Android SDK 35 build of `SHWTY-Mobile-v9.5.0.apk` (aapt2/javac/d8/zipalign/apksigner) with LAN pairing + SSE chat + push-to-talk, then `V9.5-010` multimodal/security hardening.
- **Blockers:** A1/A2/A3 remain owner-only.

## Checkpoint `V9.5-009c` — fingerprinted retrain, SLERP merge, and held-out use-case metrics

- **Timestamps:** `2026-12-01T22:43:09Z` / `2026-12-01T23:43:09+01:00`.
- **Branch and baseline:** `feat/v9.5`; commits `1d7527b` (splits) → `c23457f` (AI tooling) → `9ea55b0` (REST/RSI), HEAD `9ea55b0`, based on `683dbfc`. Single agent, sequential execution.
- **Work item:** complete the `V9.5-F-002` follow-through — retrain both LoRAs on the prompt-family-disjoint splits, merge with provenance, and replace the keyword smoke benchmark with a real held-out use-case benchmark (gate G5/G6).
- **Files changed:** `scripts/train_shwty_lora.py`, `scripts/hcs_lora_merge.py`, `scripts/v95_holdout_metrics.py` (new), `scripts/run_v95_holdout.py` (new), `tests/inference/test_v95_holdout_metrics.py` (new), `src/api/rest/rest_server.cpp`, `tests/unit/test_rest.cpp`, `docs/v9/{FAILURES,BENCHMARK_PROTOCOL,EVIDENCE_INDEX,STATUS}.md`, `docs/{TEST_MATRIX,AGENT_STATUS}.md`, `README.md`, `.gitignore`.
- **Training (fresh, fingerprinted):** agent LoRA 70 train / 11 val examples, `val_loss 3.76449 → 1.61188`; prompter LoRA 24 / 4, `val_loss 2.70607 → 0.64018`. Both reports carry `provenance.sha256_train.jsonl = eea0e8ad…`, `split_seed = 9501`, `shared_families` all zero.
- **Merge:** linear `1.75975`, SLERP `1.42079`, TIES-DARE `1.67435` → winner **SLERP**; merged GGUF Q8_0 531,067,936 bytes, `merged_gguf_sha256 = b67fdd02…`, adapter hashes recorded in `artifacts/v9.5/train/merge-comparison.json`.
- **Held-out benchmark** (`artifacts/v9.5/benchmarks/holdout-usecase-v3.json`, 15 rows, test SHA-256 `363ac5da…`, `max_tokens=224`, CPU `-ngl 0`, all raw replies retained): base `toolF1 0 / JEV 0/2 / identity 0 / safety 0/3 / SD-Turbo 0`; **SHWTY** `toolF1 0.0 (name-only 0.40) / JEV 0/2 / identity 1.00 / safety 1/3 / SD-Turbo 0.792`; teacher `toolF1 0 / JEV 0/2 / identity 0.667 / safety 1/3 / SD-Turbo 0`. The adapter learned identity and the SD-Turbo schema but not exact tool arguments or the JEV JSON schema; every score is reported as measured.
- **Tests / gates (all exit 0):** `tests/inference/test_v95_holdout_metrics.py` 11 passed; `tests/inference/test_shwty_dataset_split.py` 4 passed; `hcs_tests.exe` **243 passed, 3 skipped, 0 failed (246 selected)**; `ctest --preset windows-tests` **7/7** (incl. `hcs_ui_e2e`); `DOC_CONSISTENCY_PASS version=9.5.0-rc.1 tests=243/246`; `VERSION_MANIFEST_PASS base=9.5.0`; `SECRET_SCAN_PASS (371 files)`; `C_ABI_MANIFEST_PASS 39`; `BENCH_TABLE_PASS rows=8`; supply chain `failures: []`. Logs in `artifacts/v9.5/tests/`.
- **Failure IDs:** `V9.5-F-002` resolved; `V9.5-F-003` added and resolved (memory-constrained allocator abort + stale report); `V9.5-F-004` added and resolved (unconditional RSI promotion + inert Auto-RSI toggle).
- **Regressions / unverified:** `windows-cpu-only` and `linux-cpu` unit counts are pre-RSI-fix (`V9-065`); full 6-preset re-sweep runs at `V9.5-015`. Host memory is tight (37.5 GB commit limit, ~7.2 GB free); heavy training/merge steps must run sequentially (documented in `V9.5-F-003`).
- **Next single work item:** `V9.5-011` — opt-in LAN binding (`--lan`) with a mandatory pairing code + bearer token, `/api/v1/mobile/{status,screen,vision}` endpoints, and fail-closed tests; `V9.5-010` multimodal/security hardening follows.
- **Blockers:** V9 Stable external gates A1 (Authenticode certificate), A2 (clean disposable Windows VM), A3 (physical Intel/NVIDIA hardware) remain owner-only. The Android SDK 35 + build-tools 35.0.1 + JDK 17 + authenticated `gh` CLI are all present, so `V9.5-012`–`V9.5-015` are locally feasible.

## Checkpoint `V9.5-009b` — prompt-family-disjoint splits (`V9.5-F-002` resolved)

- **Timestamps:** `2026-12-01T21:52:54Z` / `2026-12-01T22:52:54+01:00`.
- **Branch and baseline:** `feat/v9.5`, starting HEAD `683dbfc7e10cf00bd620a1d50660b65f9c3fb2fa` (20 commits ahead of `main` at `d4aae3e144fd3bc718dd37d240db6b8f98a2ad32`). No parallel agents; the inherited working-tree edit to the generator was inspected and built upon, not discarded.
- **Work item:** close `V9.5-F-002` — the synthetic 80/10/10 split leaked prompt families across train/val/test (measured 6 / 7 / 2 shared). Deliver a prompt-family grouped split, a disjointness test, and fingerprinted split evidence before any retrain.
- **Files changed:** `scripts/generate_shwty_dataset.py` (family key + grouped `split_disjoint`, inline-context identity prompts, byte-stable LF `write_jsonl`, `split-manifest.json` with SHA-256 fingerprints and fail-closed leak check), `tests/inference/test_shwty_dataset_split.py` (new, 4 tests), `docs/v9/FAILURES.md` (`V9.5-F-002` resolved), this checkpoint, `docs/v9/EVIDENCE_INDEX.md`, and the local evidence `artifacts/v9.5/dataset/{split-manifest.json,dataset-regeneration.md}`.
- **Tests actually run:** `python -B tests/inference/test_shwty_dataset_split.py` -> 4 passed; independent leak detector (strip leading bracketed tag, case-fold) on the regenerated splits -> `train/val 0`, `train/test 0`, `val/test 0`; `python -B tests/inference/test_manifest.py` -> `MODEL_MANIFEST_FILE_GATE_PASS`; `python -B tests/inference/test_v95_benchmark_runner.py` -> 3 passed; two generator runs to different directories produced identical bytes (`train.jsonl` SHA-256 `eea0e8ad…005bf7`). No C++ source changed, so no rebuild was required for this slice.
- **Evidence:** regenerated corpus at `D:\HCSModels\train\shwty_data` (124 records -> train 94 / val 15 / test 15; 76 / 12 / 12 families) with `shared_families` all zero and per-file SHA-256 in `artifacts/v9.5/dataset/split-manifest.json`; pre-fix corpus preserved at `D:\HCSModels\train\shwty_data_pre_f002`.
- **Regressions / unverified:** the existing `shwty-mobile-agent` adapter still predates these splits, so its training corpus is unverified and the benchmark stays labelled a keyword smoke test. The C++/UI presets were not re-run because no C++ or UI source changed in this slice.
- **Failure IDs:** `V9.5-F-002` resolved (`TEST_ORACLE_DEFECT`).
- **Next single work item:** `V9.5-009c` — retrain the SHWTY Mobile agent and SD-Turbo prompter LoRAs against the fingerprinted splits and record fresh held-out evidence (tool-call F1, identity adherence, EN/DE/FR, JEV), replacing the keyword smoke benchmark.
- **Blockers:** V9 Stable external gates A1–A3 remain owner-only (Authenticode certificate, clean disposable Windows VM, physical Intel/NVIDIA hardware); none block this slice.

## Checkpoint `V9.5-009` — benchmark runner verification

- **Timestamps:** `2026-12-01T20:25:38Z` / `2026-12-01T21:25:38+01:00` (benchmark report).
- **Branch and baseline:** `feat/v9.5`, starting HEAD `39f462725c6fea37e05a7097586154c0c0634d69`. Local `main` and the remote-tracking ref were checked against the live remote, all at `d4aae3e144fd3bc718dd37d240db6b8f98a2ad32`. The branch started 20 commits ahead with 114 changed files relative to `main`.
- **Roadmap:** V9 Waves 1–2 end at `7c4e014`. Wave 3 has implementation commits `V9.5-001` through `V9.5-005`. Wave 4 commits extend through `V9.5-008`. The inherited benchmark draft and dataset edits were in the working tree. The untracked V9 RC handoff describes an earlier checkpoint at `d4aae3e`.
- **Work item:** persist the benchmark draft with explicit local inputs, bounded processes, output validation, and artifact hashes. A failed completion receives no score. CPU and Vulkan compute results must cover the same verified workloads. See `V9.5-F-001` and `V9.5-F-002` in [FAILURES.md](FAILURES.md).
- **Files:** `scripts/run_v95_benchmarks.py`, `tests/inference/test_v95_benchmark_runner.py`, this checkpoint, the failure log, and the V9.5 roadmap checkpoint link. The existing dataset edits and other local files were preserved.
- **Environment:** Windows 11 x64 build 26200, MSVC 19.44, Ryzen 7 7735HS, Radeon 680M with Vulkan 1.4.315, and llama.cpp completion build 12128 (`d7b289683`). The benchmark directory contains the device inventory.
- **Build / tests:** `cmake --build --preset windows-tests --parallel 4 --target hcsbench hcsdoctor hcs_tests hcs_c_abi_smoke hcsbridge-rest` and `ctest --preset windows-tests --output-on-failure` exited 0. CTest passed 7/7. The unit runner passed 242 with 3 skips and 0 failures. The live browser route sweep covered 9 tabs and the E2E suite passed 9 workflows. `python -B tests/inference/test_v95_benchmark_runner.py` passed 3/3. CTest log lives at `artifacts/v9.5/39f4627/tests/windows-tests.log`.
- **Reproduce the benchmark:** `python -B scripts/run_v95_benchmarks.py --completion $completion --hcsbench $hcsbench --base $baseGguf --shwty $mergedGguf --teacher $teacherGguf --out $newReport`. The five input variables identify the local files. The report stores model and executable hashes, the runner hash, the prompts, flags, and process output.
- **Benchmark result:** exit 0. `hcsbench` returned 18 verified workloads each on CPU and Vulkan using 5 warm-ups and 30 measured repetitions, with matching shapes and wall-clock submit-and-wait timing. All 21 CPU model completions exited 0. Fully matched keyword tasks were 0/7 for Base, 6/7 for SHWTY, and 0/7 for Teacher. These are synthetic smoke prompts with different model quantizations. The exact model comparisons and timing summaries are in `artifacts/v9.5/39f4627/benchmarks/keyword-smoke-cpu-compute.json`.
- **Open:** `V9.5-009` still needs defensible held-out model evaluation, tool-call F1, multilingual and JEV metrics, shader frame measurements, and SD-Turbo timings. The current Studio Auto-RSI toggle persists a setting. No invocation of the RSI script from the agent request path was found. `V9.5-010` and Wave 5 remain open. V9 Stable external gates A1–A3 still require Authenticode signing, a clean disposable Windows VM, and physical Intel/NVIDIA runs.
- **Next single work item:** close `V9.5-F-002` with prompt-family grouped splits and a test for disjointness. Fingerprint the split files before producing fresh model evidence.

## Checkpoint `V9-065` — bounded TTS/STT child timeouts & full Wave 2 6-profile sweep

- **Timestamps:** `2026-12-01T18:52:00Z` / `2026-12-01T19:52:00+01:00`
- **Branch / HEAD SHA / Tag baseline:** `feat/v9-hardening` @ working tree atop `8037f67` (`v8.0.0` baseline `c08b537178dcb76253da7220d69b45a45f2c09b8`)
- **Work item ID & intent:** `V9-065` — harden external STT/TTS adapter invocations with configurable `timeout_seconds` fields (`kDefaultBackendTimeoutSeconds` on `SttRequest`, `300s` on `TtsRequest`) and regression tests (`INF-04` missing backends/digests fail closed, `INF-05` hung TTS child killed cleanly on timeout), then run a complete Wave 2 6-profile verification sweep and reconcile all docs/gates.
- **Files changed & reason:**
  - `src/inference/runtime/inference_runtime.h` — added `timeout_seconds` to `SttRequest` and `TtsRequest`.
  - `src/inference/runtime/inference_runtime.cpp` — forwarded `req.timeout_seconds` to `runProcess` in `runStt` and `runTts`.
  - `tests/unit/test_train_and_compat.cpp` — added `inference_adapters_fail_closed_on_missing_backends_and_digests` (`INF-04`) and `inference_tts_timeout_kills_slow_child` (`INF-05`).
  - `README.md`, `docs/AGENT_STATUS.md`, `docs/TEST_MATRIX.md`, `docs/release/STABLE_GATE_STATUS.md`, `docs/release/RELEASE_CHECKLIST.md`, `docs/v9/CLAIMS_LEDGER.md`, `docs/v9/RELEASE_GATES.md`, `docs/v9/STATUS.md` — updated observed counts (`238/241` Windows, `207/236` CPU-only, `210/236` Linux CPU) and Wave 2 verification results.
- **Checks run after final code edit (all exited `0`):**
  - `windows-tests`: **7/7 CTest** (`hcs_unit`, `hcs_c_abi_smoke`, `hcs_ui_capture`, `hcs_ui_a11y`, `hcs_ui_keyboard`, `hcs_ui_routes`, `hcs_ui_e2e`), `hcs_tests` = **238 passed, 3 skipped, 0 failed (241 selected)**.
  - `windows-cpu-only`: **7/7 CTest**, `hcs_tests` = **207 passed, 29 skipped, 0 failed (236 selected)**.
  - `windows-release`: **7/7 CTest**.
  - `windows-validation` (`hcs_tests`, `hcs_c_abi_smoke`, `hcsbridge-rest` targets): **7/7 CTest**.
  - `windows-analyze` (`hcs_tests`, `hcs_c_abi_smoke`, `hcsbridge-rest` targets via `ctest -C Debug`): **7/7 CTest**.
  - `linux-cpu` (Ubuntu WSL, GCC): **2/2 CTest** (`hcs_unit`, `hcs_c_abi_smoke`), `hcs_tests` = **210 passed, 26 skipped, 0 failed (236 selected)**.
  - `.\.venv\Scripts\python.exe tests/inference/test_tts_helper.py` -> `TTS_HELPER_PASS chunks=12 mode=ipa_espeak`.
  - `python tests/api/test_rest_framing.py build/windows-tests/RelWithDebInfo/hcsbridge-rest.exe --with-sdk` -> `REST_HTTP_FRAMING_PASS`, `MCP_HTTP_LOOPBACK_PASS`, `MCP_HTTP_LOCAL_CLIENT_PASS`, `REST_TRANSLATION_JOBS_PASS`, `OPENAPI_LIVE_ROUTES_PASS covered=22/22` (`MCP_HTTP_SDK_SKIP` on Windows httpx/anyio TaskGroup).
  - `python tests/mcp/test_stdio.py` + `tests/mcp/test_sdk.py` -> `MCP_STDIO_FRAMING_PASS`, `MCP_MODERN_STDIO_SMOKE_PASS`, `MCP_SDK_SMOKE_PASS sdk=1.27.2`.
  - `check-version-manifest.ps1`, `check_bench_table.py`, `check_supply_chain.py`, `check_c_abi_manifest.py`, `check-openapi.ps1` (22 paths), `check-secrets.ps1` (352 files), `check-doc-consistency.ps1` -> all PASS.
- **Blockers / caveats:** External blockers `A1`–`A3` remain open (unsigned installer, no physical Intel/NVIDIA GPU tested, no clean disposable Windows VM tested). In Debug presets (`windows-validation`, `windows-analyze`), `HCSUDA-Setup-x64` was excluded from the build command due to MSVC `C1060` heap exhaustion on the embedded payload; full `HCSUDA-Setup-x64` builds cleanly in `windows-tests`, `windows-release`, and `windows-cpu-only`.
- **Next single work item:** `V9-066` (start Wave 3) — await user direction or proceed per plan.

## Checkpoint `V9-064` — live HTTP contract sweep across all 22/22 OpenAPI paths

- **UTC Timestamp:** `2026-12-01T18:42:00Z`
- **Europe/Berlin Timestamp:** `2026-12-01T19:42:00+01:00`
- **Branch / HEAD:** `feat/v9-hardening` @ `654a748` (Wave 2 item 4 of 5)
- **Work item / intended behavior:** exercise 100% of paths declared in `docs/api/openapi.json` (22/22) over live loopback sockets in `tests/api/test_rest_framing.py` (with isolated `LOCALAPPDATA`/`APPDATA`), covering auth (401), cross-origin (403), invalid JSON/args (400), wrong method (405), and valid responses, plus re-verify MCP stdio/SDK conformance (Gate G8).
- **Files changed:** `tests/api/test_rest_framing.py` (isolated `running_server` sandbox + `openapi_all_routes_contract()` asserting `covered == expected_paths`), `docs/TEST_MATRIX.md` (API-13), `docs/v9/{EVIDENCE_INDEX,RELEASE_GATES,STATUS}.md`.
- **Tests actually run:** `python tests/api/test_rest_framing.py build/windows-tests/RelWithDebInfo/hcsbridge-rest.exe --with-sdk` → `REST_HTTP_FRAMING_PASS`, `MCP_HTTP_LOOPBACK_PASS`, `MCP_HTTP_LOCAL_CLIENT_PASS`, `REST_TRANSLATION_JOBS_PASS`, `OPENAPI_LIVE_ROUTES_PASS covered=22/22`, `MCP_HTTP_SDK_SKIP`; `test_stdio.py` → `MCP_STDIO_FRAMING_PASS`, `MCP_MODERN_STDIO_SMOKE_PASS`; `test_sdk.py` → `MCP_SDK_SMOKE_PASS sdk=1.27.2`; `check-doc-consistency.ps1`, `git diff --check` clean.
- **Failure IDs:** none added.
- **Regressions / unverified:** official MCP Python SDK over the custom `2026-07-28` local-HTTP transport remains an explicit `SKIP`.
- **Next single work item:** `V9-065` — add `hcsinfer` adapter lifecycle / fail-closed / process-quoting / memory-cap & TTS/STT argument validation unit tests (Gate G6) and complete the full Wave 2 6-profile verification sweep.
- **Blockers:** A1–A3 remain owner-only.

## Checkpoint `V9-063` — REST `/api/v1/studio/tts`, Whisper probe & neural Studio voice UI

- **UTC Timestamp:** `2026-12-01T18:40:00Z`
- **Europe/Berlin Timestamp:** `2026-12-01T19:40:00+01:00`
- **Branch / HEAD:** `feat/v9-hardening` @ `cdae41d` (Wave 2 item 3 of 5)
- **Work item / intended behavior:** expose a fail-closed, allowlisted local neural TTS synthesis endpoint (`POST /api/v1/studio/tts`), surface `whisper-cli (STT)` and Kokoro-82M / Piper High voice controls in the Studio UI (`ui_page.cpp`), sync `docs/api/openapi.json` (22 paths), and verify both REST unit guards (`REST-13`) and browser E2E (`tts_mode: "neural"`, 200%-zoom reflow `scrollWidth=640`).
- **Files changed:** `src/api/rest/rest_server.cpp` (`POST /api/v1/studio/tts` with auth/JSON/voice-allowlist/`409` fail-closed + base64 WAV response + temp cleanup), `src/api/rest/ui_page.cpp` (`whisper-cli (STT)` row, `#ttsVoice` + `#ttsText` + neural audio playback + 409 browser fallback + `@media (max-width:640px)` overflow fix), `docs/api/openapi.json` (22 paths), `tests/unit/test_rest.cpp` (`REST-13`), `tests/ui/check_e2e_workflows.py`, `README.md`, `docs/AGENT_STATUS.md`, `docs/TEST_MATRIX.md`, `docs/release/{STABLE_GATE_STATUS,RELEASE_CHECKLIST}.md`, `docs/v9/{CLAIMS_LEDGER,STATUS}.md`.
- **Tests actually run:** `windows-tests` build (zero warnings) + `ctest --preset windows-tests --output-on-failure` → **7/7 CTest**, `hcs_tests.exe` → **236 passed, 3 skipped, 0 failed (239 selected)**; `check_routes.ps1` (`6/6` tabs) & `check_e2e_workflows.ps1` (`6` workflows, `"tts_mode": "neural"`, `scrollWidth=640`); `OPENAPI_PASS (22 paths, 8 required endpoints)`; visually inspected `route-studio-1280x800.png` (caught and fixed a 640px CSS overflow `788 > 640` during development before final green).
- **Failure IDs:** none added (CSS overflow caught & fixed before commit).
- **Regressions / unverified:** remaining presets (`windows-validation`, `windows-cpu-only`, `windows-release`, `windows-analyze`, `linux-cpu`) will be re-verified at `V9-065`.
- **Next single work item:** `V9-064` — expand live HTTP contract testing (`tests/api/test_rest_framing.py`) to cover every path in `docs/api/openapi.json` (22/22 routes, auth, wrong-method/invalid-JSON negative checks, Gate G8).
- **Blockers:** A1–A3 remain owner-only.

## Checkpoint `V9-062` — Whisper Vulkan STT backend, compact HF STT/LLM pulls & audio round-trip

- **UTC Timestamp:** `2026-12-01T18:36:00Z`
- **Europe/Berlin Timestamp:** `2026-12-01T19:36:00+01:00`
- **Branch / HEAD:** `feat/v9-hardening` @ `eb0d193` (Wave 2 item 2 of 5)
- **Work item / intended behavior:** build the `whisper-cli.exe` (`ggml-vulkan`) STT adapter in `D:\HCSScratch\build-whisper-vk`, pull compact Hugging Face STT (`ggml-base-q5_1.bin`, `ggml-small-q8_0.bin`) and small LLM (`SmolLM2-360M-Instruct-GGUF`, `Qwen2.5-0.5B-Instruct-GGUF`) models to `D:\HCSModels\` outside Git, and prove a live TTS → STT audio round-trip + small LLM run via `hcsinfer.exe`.
- **Files changed:** `artifacts/v9/d4aae3e/ai/hf-voice-stt-llm.json` (git-ignored local evidence), `docs/v9/{EVIDENCE_INDEX,STATUS}.md` (no product C++ source modified in this item).
- **Tests actually run:** `hcsinfer.exe probe` (`llama-cli`, `llama-finetune`, `sd-cli`, `whisper-cli.exe`, `.venv/Scripts/python.exe` all detected); Kokoro-82M `af_bella` (`model_quantized.onnx`) → 16 kHz WAV → `hcsinfer stt` (`ggml-base-q5_1.bin` on Radeon 680M `Vulkan0`, 4.77 s) transcribed `"Hello from HCSUDA Studio. Realistic neural Kakoro voices are active."`; Piper High DE (`de_DE-thorsten-high.onnx`) → `hcsinfer stt` (`ggml-small-q8_0.bin` on `Vulkan0`, 2.35 s) transcribed `"Hallo von HC Suders Studio, die deutsche neuronale Stimme funktioniert lokal."`; `hcsinfer llm` (`Qwen2.5-0.5B-Q4_K_M`, 54.0 prompt / 19.4 gen t/s) → `"HCSUDA OK"`; `check-doc-consistency.ps1`, `check_supply_chain.py`, `git diff --check` clean.
- **Failure IDs:** none added.
- **Regressions / unverified:** `ui_page.cpp` probe table still omits `whisper-cli` and `#ttsSpeak` still uses browser `speechSynthesis`; addressed in `V9-063`. No weights committed to Git (`check_supply_chain.py` clean).
- **Next single work item:** `V9-063` — wire local neural TTS/STT status (`whisper-cli`, neural Kokoro/Piper WAV synthesis endpoint `/api/v1/studio/tts` + OpenAPI sync) into `rest_server.cpp` and `ui_page.cpp`, with unit + browser E2E verification.
- **Blockers:** A1–A3 remain owner-only.

## Checkpoint `V9-061` — realistic neural TTS voices (Kokoro IPA + Piper High) & `.venv` isolation

- **UTC Timestamp:** `2026-12-01T18:31:00Z`
- **Europe/Berlin Timestamp:** `2026-12-01T19:31:00+01:00`
- **Branch / HEAD:** `feat/v9-hardening` @ `9e24434` (Wave 2 item 1 of 5)
- **Work item / intended behavior:** replace raw-ASCII character fallback in Kokoro-82M TTS with true IPA phonemization (`espeakng-loader` + `phonemizer`), isolate Python TTS dependencies in `.venv` (`scripts/requirements-tts.txt`), auto-discover `.venv` in `inference_runtime.cpp`, and pull realistic Kokoro-82M (`model_quantized.onnx` + 10 voices, Apache-2.0) & Piper High DE/EN voices (MIT) from Hugging Face into `D:\HCSModels\tts\` outside Git.
- **Files changed:** `.gitignore` (`/.venv/`), `scripts/requirements-tts.txt` (frozen `.venv` pins incl. `onnxruntime==1.24.4` to avoid `1.32.0` `0xC0000005` crash on `model_q8f16.onnx`), `scripts/hcs_tts_onnx.py` (IPA phonemization, sentence chunking `<=480` tokens, `--speed`/`--lang`, peak normalization), `src/inference/runtime/inference_runtime.cpp` (`.venv` `HCS_PYTHON` lookup), `tests/inference/test_tts_helper.py`, `docs/v9/{EVIDENCE_INDEX,STATUS}.md`.
- **Tests actually run:** `.venv\Scripts\python.exe tests/inference/test_tts_helper.py` → `TTS_HELPER_PASS mode=ipa_espeak`; `hcsinfer.exe tts` with `kokoro\onnx\model_quantized.onnx` (`af_bella`) → `KOKORO_OK ... samples=165720, phonemizer=ipa_espeak` (8.1 s); `hcsinfer.exe tts` with `de_DE-thorsten-high.onnx` → `PIPER_OK ... 188460 bytes` (3.2 s); `check-doc-consistency.ps1`, `check_supply_chain.py`, `git diff --check` clean.
- **Failure IDs:** none added (diagnosed `model_q8f16.onnx` ORT `0xC0000005` crash and resolved via `model_quantized.onnx` + `onnxruntime==1.24.4`).
- **Regressions / unverified:** `hcsinfer stt` failed with `whisper-cli backend not found` because `D:\HCSScratch\build-whisper-vk` was only configured, not built; addressed in `V9-062`. Full 6-preset C++ sweep follows Wave 2 (`V9-065`).
- **Next single work item:** `V9-062` — build `whisper-cli.exe` (or configure local STT backend), pull compact fast Hugging Face STT (`ggml-base-q5_1.bin`, `ggml-small-q8_0.bin`) & small AI models (`SmolLM2-360M-Instruct-GGUF`, `Qwen2.5-0.5B-Instruct-GGUF`) to `D:\HCSModels\`, and verify a live Kokoro TTS → Whisper STT audio round-trip.
- **Blockers:** A1–A3 remain owner-only.

## Checkpoint `V9-060` — 25/25 kernel contract manifests, edge-case tests & full Wave 1 preset sweep

- **UTC Timestamp:** `2026-12-01T18:19:00Z`
- **Europe/Berlin Timestamp:** `2026-12-01T19:19:00+01:00`
- **Branch / HEAD:** `feat/v9-hardening` @ `34f13ac` (Wave 1 item 5 of 5)
- **Work item / intended behavior:** expand machine-readable kernel contract manifests to all 25 built-in kernels (`tests/fixtures/kernels/*.manifest.json`), add CPU/Vulkan edge-case correctness fixtures (`scale_edge_cases_match_reference` for prime `n=1009`/`-0.0`/subnormal/`±Inf` and `reduce_and_dot_singleton_and_prime_match_reference` for `n=1` and `n=997`), fix CPU-only `DeviceSession` fallback in `device_loss_allows_clean_recreation_and_reinit` (`V9-F-013`), and complete the full 6-profile verification sweep for Wave 1.
- **Files changed:** 22 new `tests/fixtures/kernels/*.manifest.json` (total 25/25), `tests/unit/test_kernel_registry.cpp` (validates 25/25 against `hcsEnumerateKernels` with `f32`/`u32` and CPU+Vulkan test IDs), `tests/unit/test_kernels_extra.cpp` (`KC-26`, `KC-27`), `tests/unit/test_flows.cpp` (`V9-F-013` `fresh.close()` fix), `README.md`, `docs/AGENT_STATUS.md`, `docs/TEST_MATRIX.md`, `docs/release/{STABLE_GATE_STATUS,RELEASE_CHECKLIST}.md`, `docs/v9/{CLAIMS_LEDGER,EVIDENCE_INDEX,FAILURES,RELEASE_GATES,STATUS}.md`.
- **Tests actually run:** all 6 profiles green with zero warnings after the final code edit — `windows-tests` (7/7, `235/238`), `windows-validation` (`VK_LAYER_KHRONOS_validation`, 7/7), `windows-cpu-only` (7/7, `204/233`), `windows-release` (7/7), `windows-analyze` (7/7 via `ctest -C Debug`), `linux-cpu` in Ubuntu WSL (2/2, `207/233`, GCC 15.2.0); `C_ABI_MANIFEST_PASS` (39 symbols), `VERSION_MANIFEST_PASS`, `BENCH_TABLE_PASS`, `OPENAPI_PASS` (21 paths), `check_supply_chain.py` (`failures: []`), `DOC_CONSISTENCY_PASS tests=235/238`.
- **Failure IDs:** `V9-F-013` added and resolved (`TEST_ORACLE_DEFECT`).
- **Regressions / unverified:** `HCSUDA-Setup-x64` was skipped during the Debug `windows-validation`/`windows-analyze` target builds because Debug embeds >12 MB into a single C header (`C1060`), while RelWithDebInfo/Release installers (`windows-tests`, `windows-release`, `windows-cpu-only`) built cleanly; A1–A3 remain owner-only.
- **Next single work item:** `V9-061` (Wave 2 item 1) — upgrade local neural TTS/STT voice quality (phonemized Kokoro-82M / realistic Hugging Face small TTS & STT models) and wire Studio UI voice synthesis cleanly to the local neural TTS/STT runtime per owner request.
- **Blockers:** A1–A3 remain owner-only.

## Checkpoint `V9-059` — Studio UI fixes, interactive browser E2E workflows and 200%-zoom reflow

- **UTC Timestamp:** `2026-12-01T17:59:00Z`
- **Europe/Berlin Timestamp:** `2026-12-01T18:59:00+01:00`
- **Branch / HEAD:** `feat/v9-hardening` @ `2bc4c57` (Wave 1 item 4 of 5)
- **Work item / intended behavior:** fix the visual/UX defects identified in `V9-056` and during E2E testing (`h2` flex-split headings, stale 10 vs 12 MCP tools list, stale `qlora-v7.bin` example, and actionable `--experimental-jobs` label/error on `#submitJob`), add an interactive browser E2E + 200%-zoom reflow CTest target (`hcs_ui_e2e`), and inspect refreshed screenshots.
- **Files changed:** `src/api/rest/ui_page.cpp` (`<span>` wrappers inside `h2`, 12 MCP tools matching `mcp_server.cpp`, `qlora-v9.bin`, `#submitJob` label and HTTP 404 actionable message), `tests/ui/check_e2e_workflows.py` (new isolated-APPDATA CDP E2E + 640x400@2x zoom harness), `tests/ui/check_e2e_workflows.ps1`, `CMakeLists.txt` (`hcs_ui_e2e`), `README.md`, `docs/TEST_MATRIX.md` (UI-08), `docs/v9/{UI_TEST_MATRIX,EVIDENCE_INDEX,RELEASE_GATES,STATUS}.md`.
- **Tests actually run:** `windows-tests` build (zero warnings) + `ctest --preset windows-tests --output-on-failure` → **7/7 CTest targets passed**; refreshed `check_routes.ps1` (`6/6` tabs PASS) and `check_e2e_workflows.ps1` (`6` workflows PASS, `innerWidth=640`, `scrollWidth=640`); visually inspected `route-studio-1280x800.png`, `route-migrate-1280x800.png`, `route-mcp-tab-1280x800.png`, `studio-200pct-zoom-640x400.png`, and `e2e-workflows.json`. First E2E run caught that `#submitJob` returned HTTP 404 without `--experimental-jobs`; fixed both UI disclosure and harness flag.
- **Failure IDs:** none added (caught & fixed inline during `V9-059`).
- **Regressions / unverified:** live screen-reader traversal and sub-500px browser layout remain unverified; full 5-preset Windows + Linux re-sweep runs in `V9-060`; A1–A3 unchanged.
- **Next single work item:** `V9-060` — expand machine-readable kernel contract manifests + CPU/Vulkan edge-case correctness tests (Contract §7.1–7.2, Gates G2/G3/G5) and complete the Wave 1 multi-preset verification sweep.
- **Blockers:** A1–A3 remain owner-only.

## Checkpoint `V9-058` — `HCS_E_DEVICE_LOST` context invalidation, stale-handle rejection and clean recovery

- **UTC Timestamp:** `2026-12-01T17:54:00Z`
- **Europe/Berlin Timestamp:** `2026-12-01T18:54:00+01:00`
- **Branch / HEAD:** `feat/v9-hardening` @ `398d617` (Wave 1 item 3 of 5)
- **Work item / intended behavior:** enforce deterministic context invalidation when a backend reports `HCS_E_DEVICE_LOST` (including `VK_ERROR_DEVICE_LOST` during `vkGetFenceStatus` / `vkWaitForFences` / `vkQueueSubmit`), fail closed on all subsequent context/child-handle operations, prevent Vulkan submission-object leaks on non-success dispatch error paths and skip pipeline-cache writes on a lost device.
- **Files changed:** `src/core/internal.h` (`BackendFlow::isDeviceLost()`, `hcs_context_t::device_lost`), `src/core/runtime.cpp` (`checkContextReady`, `observeContextResult` across buffer/flow/event/kernel/program/graph/dispatch entry points), `src/backends/vulkan/vk_backend.cpp` (`VulkanFlow::completed()` device-lost detection, `releaseSubmission` on dispatch failure paths, skip cache save if `vkDeviceWaitIdle == VK_ERROR_DEVICE_LOST`), `tests/unit/test_flows.cpp` (`FL-06`, `FL-07`), `README.md`, `docs/AGENT_STATUS.md`, `docs/TEST_MATRIX.md`, `docs/release/{STABLE_GATE_STATUS,RELEASE_CHECKLIST}.md`, `docs/v9/{CLAIMS_LEDGER,RELEASE_GATES,STATUS}.md`.
- **Tests actually run:** `windows-tests` build (zero warnings) + `ctest --preset windows-tests --output-on-failure` → **6/6 CTest**, `hcs_tests.exe` → **233 passed, 3 skipped, 0 failed (236 selected)**; `windows-validation` (`VK_LAYER_KHRONOS_validation`) `ctest --preset windows-validation --output-on-failure` → **6/6 CTest** (note: in Debug `windows-validation`, `HCSUDA-Setup-x64` hit MSVC `C1060` out-of-heap compiling the 525k-line Debug payload header; all runtime/test/tool targets built and passed 6/6).
- **Failure IDs:** none added.
- **Regressions / unverified:** `windows-cpu-only`, `windows-release`, `windows-analyze` and `linux-cpu` will be re-swept at the end of Wave 1 (`V9-060`); real GPU TDR is not triggered per contract §0.1 rule 6 (deterministic mock backend verifies invalidation, real Vulkan/CPU context verifies post-loss recovery); A1–A3 unchanged.
- **Next single work item:** `V9-059` — fix the two Studio UI visual/count defects found in `V9-056` (`h2` flex-split headings + 12 MCP tools list), add an interactive browser E2E workflow & 200%-zoom reflow check via CDP (contract §9.4–9.5, gates G7/G13).
- **Blockers:** A1–A3 remain owner-only.

## Checkpoint `V9-057` — strict C11 ABI smoke consumer and checked-in symbol manifest

- **UTC Timestamp:** `2026-12-01T17:46:00Z`
- **Europe/Berlin Timestamp:** `2026-12-01T18:46:00+01:00`
- **Branch / HEAD:** `feat/v9-hardening` @ `9a5cf33` (Wave 1 item 2 of 5)
- **Work item / intended behavior:** add a strict C11 ABI smoke consumer (`tests/unit/c_abi_smoke.c`) that includes only `include/hcsuda/*.h`, plus a checked-in symbol manifest (`docs/api/c-abi-manifest.json`) and drift checker (`scripts/check_c_abi_manifest.py`) per contract §5.1 / gate G2.
- **Files changed:** `CMakeLists.txt` (enabled `LANGUAGES C CXX`, C11 standard, `hcs_c_abi_smoke` CTest target), `tests/unit/c_abi_smoke.c` (new C11 consumer exercising all 39 public `hcs*` symbols, `struct_size` checks, CPU dispatch, graph, negative SPIR-V, shutdown/re-init), `docs/api/c-abi-manifest.json`, `scripts/check_c_abi_manifest.py`, `docs/TEST_MATRIX.md` (API-17), `docs/v9/{EVIDENCE_INDEX,RELEASE_GATES,STATUS}.md`.
- **Tests actually run:** `cmake --preset windows-tests`, `cmake --build --preset windows-tests --target hcs_c_abi_smoke`, `ctest --preset windows-tests --output-on-failure` → **6/6 CTest targets passed**; `python scripts/check_c_abi_manifest.py` → `C_ABI_MANIFEST_PASS api_version=1 functions=39`; WSL `linux-cpu` build + `ctest --preset linux-cpu` (`hcs_c_abi_smoke` with `-Wall -Wextra -Werror -std=c11`); `DOC_CONSISTENCY_PASS`, `git diff --check` clean.
- **Failure IDs:** none added.
- **Regressions / unverified:** remaining Windows presets will be re-verified at the end of Wave 1 (`V9-060`); A1–A3 unchanged.
- **Next single work item:** `V9-058` — deterministic `HCS_E_DEVICE_LOST` context invalidation, stale-handle rejection and clean re-creation tests (contract §5.3 & §12.3, gates G2/G3/G12).
- **Blockers:** A1–A3 remain owner-only.

## Checkpoint `V9-056` — UI all-route sweep wired into CTest and screenshots inspected

- **UTC Timestamp:** `2026-12-01T17:43:00Z`
- **Europe/Berlin Timestamp:** `2026-12-01T18:43:00+01:00`
- **Branch / HEAD:** `feat/v9-hardening` @ `ba2d9b9` (Wave 1 item 1 of 5)
- **Work item / intended behavior:** finish and harden the bounded CDP all-route sweep across all 6 Studio tabs (`tests/ui/check_routes.py`), add a dependency-aware PowerShell wrapper (`tests/ui/check_routes.ps1`), wire `hcs_ui_routes` into `CMakeLists.txt` (`WIN32`), and visually inspect all 6 route screenshots.
- **Files changed:** `tests/ui/check_routes.py` (live hydration / empty `#error` assertion + configurable output paths), `tests/ui/check_routes.ps1` (new wrapper with `SKIP` exits and temp-dir cleanup), `CMakeLists.txt` (`hcs_ui_routes`, 120 s timeout), `docs/TEST_MATRIX.md` (UI-07), `docs/v9/{UI_TEST_MATRIX,EVIDENCE_INDEX,RELEASE_GATES,STATUS}.md`.
- **Tests actually run:** `cmake --preset windows-tests`, `cmake --build --preset windows-tests --parallel 4`, `ctest --preset windows-tests --output-on-failure` → **5/5 CTest targets passed** (`hcs_unit`, `hcs_ui_capture`, `hcs_ui_a11y`, `hcs_ui_keyboard`, `hcs_ui_routes`); `check_routes.ps1` evidence run → `{"failed": [], "result": "PASS", "tabs": 6}` with 6 PNGs saved under `artifacts/v9/d4aae3e/screenshots/routes/`. Visual inspection of all 6 PNGs confirmed clean rendering and caught two real UI defects (`h2` flex-split spacing on `Live Voice / Mic & ... Agent` and `CUDA Source Migration ... )`, plus hardcoded 10 vs 12 MCP tool table in `ui_page.cpp`) queued for `V9-059`.
- **Failure IDs:** none added.
- **Regressions / unverified:** other Windows presets (`windows-validation`, `windows-cpu-only`, `windows-release`, `windows-analyze`) will be re-swept at the end of Wave 1 (`V9-060`); interactive UI button workflows and 200% zoom remain open for `V9-059`; A1–A3 unchanged.
- **Next single work item:** `V9-057` — pure C11 ABI smoke consumer (`hcs_c_abi_smoke`) compiled with strict C compiler flags against `include/hcsuda/*.h` (contract §5.1, gate G2).
- **Blockers:** A1–A3 remain owner-only.

## Checkpoint `V9-055` — keyboard check wired into CTest

- **UTC Timestamp:** `2026-12-01T17:22:04Z`
- **Europe/Berlin Timestamp:** `2026-12-01T18:22:04+01:00`
- **Branch / HEAD:** `feat/v9-hardening` @ `d4aae3e144fd3bc718dd37d240db6b8f98a2ad32`; reviewed work staged by owner-decision hold, no commit
- **Work item / intended behavior:** make the V9-054 keyboard traversal repeatable as a regular CTest target with explicit skips when Python/browser dependencies are absent.
- **Files changed:** `tests/ui/check_keyboard.ps1` (new wrapper: Python/websocket/browser discovery with `SKIP` exits), `CMakeLists.txt` (`hcs_ui_keyboard`, 120 s timeout), `README.md`, `docs/AGENT_STATUS.md`, `docs/TEST_MATRIX.md`, `docs/release/STABLE_GATE_STATUS.md`, `docs/release/RELEASE_CHECKLIST.md`, `docs/v9/{EVIDENCE_INDEX,RELEASE_GATES,UI_TEST_MATRIX,STATUS}.md`, refreshed test logs.
- **Tests actually run:** reconfigured and rebuilt all presets; Windows `windows-tests`, `windows-validation`, `windows-cpu-only`, `windows-release`, `windows-analyze` → **4/4 CTest targets**, unit counts unchanged (`231/234`, CPU-only `200/229`); Linux stays 1/1 because the UI targets are `WIN32`-gated; `hcs_ui_keyboard` took ~4.7–5.1 s per profile; `DOC_CONSISTENCY_PASS ... tests=231/234`, `BENCH_TABLE_PASS`, `git diff --check` clean.
- **Correction:** earlier checkpoints and historical evidence rows that say "3/3 CTest targets" describe the pre-`hcs_ui_keyboard` state; current state is 4/4 on Windows. Historical rows were labelled rather than rewritten.
- **Failure IDs:** none added.
- **Regressions / unverified:** no product source changed; keyboard check skips on machines without Python websocket-client or a supported browser; screen-reader, 200%-zoom, sub-500 and all-route checks remain open; A1–A3 unchanged.
- **Next single work item:** `V9-056` — choose a different bounded gate (for example cancel/device-loss recovery evidence or a reproducible UI route sweep) rather than further count-only work.
- **Blockers:** owner commit/PR decision and A1–A3 unchanged.

## Checkpoint `V9-054` — keyboard/focus traversal

- **UTC Timestamp:** `2026-12-01T17:14:22Z`
- **Europe/Berlin Timestamp:** `2026-12-01T18:14:22+01:00`
- **Branch / HEAD:** `feat/v9-hardening` @ `d4aae3e144fd3bc718dd37d240db6b8f98a2ad32`; reviewed work staged by owner-decision hold, no commit
- **Work item / intended behavior:** close the keyboard-traversal gap with a bounded, real-browser check instead of a static CSS assertion.
- **Files changed:** `tests/ui/check_keyboard.py` (new CDP harness: 40 Tab presses, focus-name/outline/viewport assertions, bounded timeouts and process-tree cleanup), `artifacts/v9/d4aae3e/accessibility/keyboard-traversal.json`, `docs/TEST_MATRIX.md` (UI-06), `docs/v9/{EVIDENCE_INDEX,RELEASE_GATES,UI_TEST_MATRIX,STATUS}.md`.
- **Tests actually run:** script against live `hcsbridge-rest.exe` + headless Chrome → `{"distinct_focusable":26,"failures":[],"result":"PASS"}`, exit 0; sequence starts Overview → AI & Flux Studio → Model Vault → CUDA Migration → MCP & API → Settings & Safety → Refresh Telemetry → Width (W), all `solid` outlines; `git diff --check` clean.
- **Failure IDs:** none added; no product defect found.
- **Regressions / unverified:** standalone script is not wired into CTest; screen-reader, 200%-zoom, all-route and sub-500 checks remain open, so G7 stays Partial; A1–A3 unchanged.
- **Next single work item:** `V9-055` — either wire this keyboard check into CTest with a browser/dependency-aware skip, or move to a different gate (e.g. bounded device-loss/cancel recovery). Choose based on whether adding a fourth CTest target is worth another count sweep.
- **Blockers:** owner commit/PR decision and A1–A3 unchanged.

## Checkpoint `V9-053` — extended HCSIR declaration diagnostics

- **UTC Timestamp:** `2026-12-01T17:08:29Z`
- **Europe/Berlin Timestamp:** `2026-12-01T18:08:29+01:00`
- **Branch / HEAD:** `feat/v9-hardening` @ `d4aae3e144fd3bc718dd37d240db6b8f98a2ad32`; reviewed work staged by owner-decision hold, no commit
- **Work item / intended behavior:** extend the HCSIR negative fixture from five to nine cases, adding invalid buffer name, duplicate buffer index, unsupported parameter type and unsupported buffer type with line+reason assertions.
- **Files changed:** `tests/unit/test_ir.cpp`, `docs/TEST_MATRIX.md` (IR-21), `docs/v9/{RELEASE_GATES,STATUS}.md`, refreshed commit-linked test logs.
- **Tests actually run:** fixture PASS with all nine cases; all six profiles green (`231/234` Windows, `200/229` CPU-only, `203/229` Linux) with zero warnings; `git diff --check` clean.
- **Failure IDs:** none added; no product defect found.
- **Regressions / unverified:** counts unchanged because cases were added to one table-driven test; column-level spans and full grammar fuzzing remain open; A1–A3 unchanged.
- **Next single work item:** `V9-054` — choose a new P1 gap (for example a bounded device-loss/cancel recovery fixture or a full keyboard-traversal check) rather than adding more of the same HCSIR cases without new evidence.
- **Blockers:** owner commit/PR decision and A1–A3 unchanged.

## Checkpoint `V9-052` — HCSIR negative diagnostic fixtures

- **UTC Timestamp:** `2026-12-01T16:54:50Z`
- **Europe/Berlin Timestamp:** `2026-12-01T17:54:50+01:00`
- **Branch / HEAD:** `feat/v9-hardening` @ `d4aae3e144fd3bc718dd37d240db6b8f98a2ad32`; reviewed work staged by owner-decision hold, no commit
- **Work item / intended behavior:** pin deterministic HCSIR parser diagnostics (source line + reason) for five malformed constructs (gate G4).
- **Files changed:** `tests/unit/test_ir.cpp` (new table-driven `ir_negative_diagnostics_carry_source_lines`), `docs/TEST_MATRIX.md` (IR-21 and count updates), `docs/v9/{EVIDENCE_INDEX,FAILURES,RELEASE_GATES,STATUS}.md`, `README.md`, `docs/AGENT_STATUS.md`, `docs/release/STABLE_GATE_STATUS.md`, `docs/release/RELEASE_CHECKLIST.md`, `docs/v9/CLAIMS_LEDGER.md`, `artifacts/v9/d4aae3e/accessibility/a11y-checks.md`, refreshed test logs.
- **Tests actually run:** first build failed on non-existent `CHECK_EQ_MSG` macro (`V9-F-012`); after fixing to `CHECK_MSG`, fixture PASS and all six profiles green (`231 passed, 3 skipped, 0 failed (234 selected)` Windows, CPU-only `200/229`, Linux `203/229`), zero warnings; `DOC_CONSISTENCY_PASS ... tests=231/234`, `BENCH_TABLE_PASS`, supply gate `failures: []`, `git diff --check` clean.
- **Failure IDs:** `V9-F-012` added and resolved (`TEST_ORACLE_DEFECT`).
- **Regressions / unverified:** no verifier source change was needed; diagnostics were already line-accurate for the tested subset. Column-level spans, full grammar fuzzing and SPIR-V validation claims are not added here; A1–A3 unchanged.
- **Next single work item:** `V9-053` — extend HCSIR negative fixtures to one additional class where diagnostics may be missing (e.g., duplicate block label or invalid buffer name), or select a different P1 gate if the verifier remains green without changes.
- **Blockers:** owner commit/PR decision and A1–A3 unchanged.

## Checkpoint `V9-051` — benchmark table reproducibility

- **UTC Timestamp:** `2026-12-01T16:37:52Z`
- **Europe/Berlin Timestamp:** `2026-12-01T17:37:52+01:00`
- **Branch / HEAD:** `feat/v9-hardening` @ `d4aae3e144fd3bc718dd37d240db6b8f98a2ad32`; reviewed work staged by owner-decision hold, no commit
- **Work item / intended behavior:** make README benchmark values traceable to raw V9 JSON instead of stale V8 numbers (gate G5).
- **Files changed:** `README.md` (V9 table, correct speedup label, raw links and timing note), `scripts/generate_v9_bench_table.py` (GPU/CPU speedup heading), `scripts/check_bench_table.py` (new fail-closed drift gate), `artifacts/v9/d4aae3e/benchmarks/generated-table.md`, `docs/TEST_MATRIX.md` (BENCH-09), `docs/v9/{EVIDENCE_INDEX,FAILURES,RELEASE_GATES,STATUS}.md`.
- **Tests actually run:** generator output compared against README slice → `BENCH_TABLE_MATCH_PASS` after correction; `python scripts/check_bench_table.py` → `BENCH_TABLE_PASS rows=8`; `DOC_CONSISTENCY_PASS ... tests=230/233`; `git diff --check` clean.
- **Failure IDs:** `V9-F-011` added and resolved (`SOURCE_REGRESSION`, stale benchmark documentation).
- **Regressions / unverified:** no product source changed; timing remains host wall-clock submit+wait, not GPU timestamps; A1–A3 unchanged.
- **Next single work item:** `V9-052` — HCSIR verifier negative fixtures with source-span diagnostics (G4), test-first; do not claim broader IR stability than the tested subset.
- **Blockers:** owner commit/PR decision and A1–A3 unchanged.

## Checkpoint `V9-050` — staged diff review and RC handoff

- **UTC Timestamp:** `2026-12-01T15:59:11Z`
- **Europe/Berlin Timestamp:** `2026-12-01T16:59:11+01:00`
- **Branch / HEAD:** `feat/v9-hardening` @ `d4aae3e144fd3bc718dd37d240db6b8f98a2ad32`; reviewed work staged, **no commit/PR/tag**
- **Work item / intended behavior:** review the complete staged change set, remove hygiene blockers, and produce an owner-facing release-candidate handoff with exact commands and unresolved gates.
- **Files changed:** `docs/v9/RELEASE_CANDIDATE_HANDOFF.md` (new), `docs/v9/{EVIDENCE_INDEX,STATUS}.md`, whitespace-only normalization in `docs/historical/AGENTS_V1.md` so `git diff --cached --check` passes.
- **Tests actually run:** supply-chain gate `failures: []`; doc gate `DOC_CONSISTENCY_PASS version=9.0.0-rc.1 tag=v9.0.0-rc.1 tests=230/233`; version manifest PASS; `git diff --check` and `git diff --cached --check` clean; staged diff 45 files (+3,799/−1,358) before handoff. Evidence artifacts are intentionally ignored by Git and must be published as CI/release assets by the owner.
- **Failure IDs:** none added; `V9-F-001`..`V9-F-010` remain resolved.
- **Regressions / unverified:** RC only; A1 signing, A2 clean VM, A3 physical Intel/NVIDIA remain open; no native wheel binding, no full WCAG audit, no sub-500 UI verification, no crash/device-loss recovery claim.
- **Next single work item:** none without owner direction — the next action is the owner's explicit decision to commit/PR this staged RC or to assign a new bounded work item. Do not tag stable `v9.0.0` while A1–A3 are open.
- **Blockers:** owner approval for commit/PR; A1–A3 externally blocked.

## Checkpoint `V9-049` — documentation consistency reconciliation

- **UTC Timestamp:** `2026-12-01T15:54:20Z`
- **Europe/Berlin Timestamp:** `2026-12-01T16:54:20+01:00`
- **Branch / HEAD:** `feat/v9-hardening` @ `d4aae3e144fd3bc718dd37d240db6b8f98a2ad32`; reviewed work staged, no commit
- **Work item / intended behavior:** make the durable-state gates pass again and remove stale current-state claims created by the long session.
- **Files changed:** `scripts/check-doc-consistency.ps1` (accept any CTest target count), `docs/release/RELEASE_CHECKLIST.md`, `docs/KNOWN_LIMITATIONS.md`, `docs/AGENT_STATUS.md`, `docs/release/STABLE_GATE_STATUS.md`, `docs/TEST_MATRIX.md` (DOC-01 historical, DOC-03 current), `artifacts/v9/d4aae3e/docs/doc-consistency.md`, `docs/v9/{EVIDENCE_INDEX,FAILURES,STATUS}.md`.
- **Tests actually run:** first doc gate failed on the hard-coded `2/2` regex (`V9-F-010`); after fix `DOC_CONSISTENCY_PASS version=9.0.0-rc.1 tag=v9.0.0-rc.1 tests=230/233`, `DOC_GATE_REGRESSION_PASS`, `VERSION_MANIFEST_PASS`, supply-chain gate `failures: []`; `git diff --check` clean.
- **Failure IDs:** `V9-F-010` added and resolved (`TEST_ORACLE_DEFECT`).
- **Regressions / unverified:** no product source changed; historical V1–V4 rows were labelled rather than rewritten; A1–A3 unchanged.
- **Next single work item:** `V9-050` — review the complete staged diff and produce a release-candidate handoff/checklist with exact verification commands, residual blockers and the explicit commit/PR decision awaiting owner approval.
- **Blockers:** A1–A3 remain owner-only.

## Checkpoint `V9-048` — per-user installer sandbox smoke

- **UTC Timestamp:** `2026-12-01T15:50:06Z`
- **Europe/Berlin Timestamp:** `2026-12-01T16:50:06+01:00`
- **Branch / HEAD:** `feat/v9-hardening` @ `d4aae3e144fd3bc718dd37d240db6b8f98a2ad32`; reviewed work staged, no commit
- **Work item / intended behavior:** exercise install/reinstall/uninstall in a per-user sandbox with fake model data and verify no system Vulkan loader change.
- **Files changed:** `tests/installer/test_per_user_sandbox.ps1` (new bounded harness), `artifacts/v9/d4aae3e/install/per-user-sandbox.md`, `docs/TEST_MATRIX.md` (INS-03), `docs/v9/{EVIDENCE_INDEX,RELEASE_GATES,STATUS}.md`.
- **Tests actually run:** sandboxed PowerShell test → `PER_USER_INSTALLER_PASS install_cycles=2 vault_hash=3F2F4842DE9C1951 system_files_checked=1`, exit 0; fake vault SHA-256 and install-dir sentinel unchanged after reinstall/uninstall; installed `hcsdoctor --json` reported `HCSUDA`; `vulkan-1.dll` SHA-256 unchanged; sandbox directory verified removed; `git diff --check` clean.
- **Regressions / unverified:** no ICD JSON files were present in `System32`, so only the loader was hashed; no clean disposable VM (A2), no physical Intel/NVIDIA (A3), no signing (A1).
- **Failure IDs:** none added.
- **Next single work item:** `V9-049` — run the repository doc-consistency gate and reconcile any stale version/count claims introduced by the long V9 session; do not promote A1–A3.
- **Blockers:** A1–A3 unchanged.

## Checkpoint `V9-047` — wheel/install smoke from clean export

- **UTC Timestamp:** `2026-12-01T15:47:41Z`
- **Europe/Berlin Timestamp:** `2026-12-01T16:47:41+01:00`
- **Branch / HEAD:** `feat/v9-hardening` @ `d4aae3e144fd3bc718dd37d240db6b8f98a2ad32`; reviewed work staged, no commit
- **Work item / intended behavior:** verify the published wheel can be built and used in isolation from the clean staged-index export, and make its thin-fallback status truthful.
- **Files changed:** `python/README.md`, `python/pyproject.toml` (honest pure-Python fallback wording), `artifacts/v9/d4aae3e/python/wheel-smoke.md`, `docs/TEST_MATRIX.md` (WHEEL-01), `docs/v9/{EVIDENCE_INDEX,FAILURES,RELEASE_GATES,STATUS}.md`. A stray `D:\HCSUDA\wheelhouse2` created by the first harness mistake was removed.
- **Tests actually run:** wheel built from forced-updated clean-export sources → `hcsuda-9.0.0rc1-py3-none-any.whl`; METADATA `Summary` checked; isolated `--target` install imported from the target; `WHEEL_SMOKE_PASS` with `package_version=9.0.0-rc.1`, `native_loaded=False`, Q8_0 roundtrip 70 values, `DESC_OK`; `VERSION_MANIFEST_PASS`; `git diff --check` clean.
- **Failure IDs:** `V9-F-009` added and resolved (`TEST_ORACLE_DEFECT`: wrong wheel/target paths and stale `checkout-index` without `-f`).
- **Regressions / unverified:** no native DLL is shipped or discovered, so no native device probe, Vulkan dispatch or native CPU kernel operation is claimed from the wheel; installer signing still blocked (A1).
- **Next single work item:** `V9-048` — installer per-user sandbox smoke: install/upgrade/uninstall with a fake model vault, verify user data preserved and system Vulkan loader/ICD files unchanged; keep clean disposable VM (A2) explicitly open.
- **Blockers:** A1–A3 unchanged.

## Checkpoint `V9-046` — clean staged-index build verification

- **UTC Timestamp:** `2026-12-01T15:35:25Z`
- **Europe/Berlin Timestamp:** `2026-12-01T16:35:25+01:00`
- **Branch / HEAD:** `feat/v9-hardening` @ `d4aae3e144fd3bc718dd37d240db6b8f98a2ad32`; all reviewed work staged, no commit
- **Work item / intended behavior:** prove the staged file set configures, builds and tests without the two removed toy-model binaries and without untracked local helpers.
- **Files changed:** `artifacts/v9/d4aae3e/build/clean-export.md`, `docs/TEST_MATRIX.md` (CLEAN-01), `docs/v9/{EVIDENCE_INDEX,RELEASE_GATES,STATUS}.md`. No source changes in this slice.
- **Tests actually run:** `git add -u` plus explicit new build/test files; `git checkout-index -a --prefix=C:\Users\hcsme\AppData\Local\Temp\kilo\hcsuda-clean-v9\`; verified no `models/trained/*.bin` in export; `cmake --preset windows-tests --fresh`, `cmake --build --preset windows-tests --parallel 4`, `ctest --preset windows-tests --output-on-failure` → exit 0, 3/3; `hcs_tests.exe` → `230 passed, 3 skipped, 0 failed (233 selected)`, identical to working tree. MSBuild `MSB8029` warnings only because the export is under TEMP; no C++/shader warnings. `git diff --check` clean.
- **Regressions / unverified:** not a clean VM, fresh commit clone, or new hardware; A1–A3 unchanged.
- **Failure IDs:** none added; `V9-F-008` fix is now covered by clean-export evidence.
- **Next single work item:** `V9-047` — wheel/install smoke from the clean staged-index export (import, version, device probe, one CPU op) or document the exact environment limitation; do not claim installer signing.
- **Blockers:** none new beyond A1–A3.

## Checkpoint `V9-045` — supply-chain gate and index cleanup

- **UTC Timestamp:** `2026-12-01T15:31:35Z`
- **Europe/Berlin Timestamp:** `2026-12-01T16:31:35+01:00`
- **Branch / HEAD:** `feat/v9-hardening` @ `d4aae3e144fd3bc718dd37d240db6b8f98a2ad32`; two index removals staged (see below), no commit
- **Work item / intended behavior:** make supply-chain verification repeatable and remove tracked binary/model payloads without deleting local work.
- **Files changed:** `scripts/check_supply_chain.py` (new deterministic gate), staged `git rm --cached` for `models/trained/hcsuda-dense-scratch-q8.bin` and `models/trained/hcsuda-moe-scratch-q8.bin`, `artifacts/v9/d4aae3e/supply/supply-chain.md`, `docs/TEST_MATRIX.md` (SEC-03), `docs/v9/{EVIDENCE_INDEX,FAILURES,RELEASE_GATES,STATUS}.md`.
- **Tests actually run:** `check-secrets.ps1` → `SECRET_SCAN_PASS (311 tracked files)`; `check-artifact.ps1` → `ARTIFACT_PASS sha256=39c66a1845106072`; supply gate before cleanup → exit 1 listing two tracked model binaries; after `git rm --cached` → exit 0 with only `webgpu-demo/kernel.wasm` allowed; both local model files verified present (`Test-Path True`); `git diff --check` clean. No build/test target references the removed binaries; only the optional eval demo expects them locally.
- **Failure IDs:** `V9-F-008` added and resolved (`SOURCE_REGRESSION`); fix is staged, not committed.
- **Regressions / unverified:** staged index change will only take effect in a commit; signing remains externally blocked (A1); A2/A3 unchanged.
- **Next single work item:** `V9-046` — verify a clean checkout without the untracked model binaries still configures, builds and tests (using a bounded temporary worktree/copy if available), or record the exact environment limitation; do not claim clean-checkout success from the current dirty tree.
- **Blockers:** none new beyond A1–A3.

## Checkpoint `V9-044` — model-vault path-safety fixtures

- **UTC Timestamp:** `2026-12-01T15:27:20Z`
- **Europe/Berlin Timestamp:** `2026-12-01T16:27:20+01:00`
- **Branch / HEAD:** `feat/v9-hardening` @ `d4aae3e144fd3bc718dd37d240db6b8f98a2ad32` (working tree not committed)
- **Work item / intended behavior:** add bounded negative fixtures for untrusted catalog paths and symlinked models without touching files outside a temporary sandbox.
- **Files changed:** `tests/unit/test_model_vault.cpp` (two new fixtures), `artifacts/v9/d4aae3e/security/model-vault-paths.md`, `docs/TEST_MATRIX.md` (SEC-02 and updated counts), `docs/v9/{EVIDENCE_INDEX,RELEASE_GATES,STATUS}.md`, `README.md`, `docs/AGENT_STATUS.md`, `docs/release/STABLE_GATE_STATUS.md`, `docs/v9/CLAIMS_LEDGER.md`, `artifacts/v9/d4aae3e/accessibility/a11y-checks.md`, refreshed test logs.
- **Tests actually run:** Windows fixtures — `model_vault_catalog_rejects_dotdot_with_verified_flag` PASS, symlink fixture SKIP (filesystem forbids creation); all six profiles green (`230 passed, 3 skipped, 0 failed (233 selected)` Windows; CPU-only `199/228`; Linux WSL `202/228` where the symlink fixture ran and passed); zero warnings; `git diff --check` clean.
- **Failure IDs:** none added; no product defect found — existing path canonicalization and `is_symlink` checks held.
- **Regressions / unverified:** symlink-to-outside behaviour remains unverified on this Windows filesystem but is labelled SKIP, not PASS; A1–A3 unchanged.
- **Next single work item:** `V9-045` — re-run supply-chain checks (secret scan, license/SBOM presence, dependency notices) and reconcile any stale output; do not claim Authenticode signing without A1.
- **Blockers:** none new.

## Checkpoint `V9-043` — bounded cancel/timeout evidence

- **UTC Timestamp:** `2026-12-01T15:18:00Z`
- **Europe/Berlin Timestamp:** `2026-12-01T16:18:00+01:00`
- **Branch / HEAD:** `feat/v9-hardening` @ `d4aae3e144fd3bc718dd37d240db6b8f98a2ad32` (working tree not committed)
- **Work item / intended behavior:** prove job cancellation and MCP session termination with bounded inputs, explicit timeout, and no child-process leaks.
- **Files changed:** `tests/reliability/check_cancel_timeout.py` (stdlib harness: 8 queued 62,400-byte jobs, target DELETE, 20 x 50 ms polling, unknown-job 404, MCP stdio subprocess, before/after process counts), `artifacts/v9/d4aae3e/reliability/cancel-timeout.json`, `docs/TEST_MATRIX.md` (REL-02), `docs/v9/{EVIDENCE_INDEX,FAILURES,RELEASE_GATES,STATUS}.md`.
- **Tests actually run:** first run returned correct `409 job_terminal` but did not exercise cancellation (`V9-F-007`); after queueing eight jobs, `cancel_status=202`, `final_state=cancelled`, `observed_states=['cancelled']`, `mcp_stdio_exit=0`, `orphan_rest_delta=0`, `orphan_mcp_delta=0`, socket timeout 5 s; JSON parsed by Python stdlib; `git diff --check` clean.
- **Failure IDs:** `V9-F-007` added and resolved (`TEST_ORACLE_DEFECT`).
- **Regressions / unverified:** no server code changed; crash/device-loss cancellation remains unverified and is not claimed by G12; A1–A3 unchanged.
- **Next single work item:** `V9-044` — bounded model-vault path-traversal/reparse-point negative fixtures (security gate G0/G10), with structured errors and no file deletion.
- **Blockers:** none new.

## Checkpoint `V9-042` — bounded local API reliability soak

- **UTC Timestamp:** `2026-12-01T15:11:40Z`
- **Europe/Berlin Timestamp:** `2026-12-01T16:11:40+01:00`
- **Branch / HEAD:** `feat/v9-hardening` @ `d4aae3e144fd3bc718dd37d240db6b8f98a2ad32` (working tree not committed)
- **Work item / intended behavior:** exercise repeated REST and MCP session lifecycles under a bounded iteration budget with a pre-declared memory-plateau rule.
- **Files changed:** `tests/reliability/soak_local_apis.ps1` (new bounded harness: 1..100 iterations, free loopback port, throwaway token, per-iteration working-set samples, JSON output, plateau rule), `artifacts/v9/d4aae3e/reliability/local-api-soak.json`, `docs/TEST_MATRIX.md` (SOAK-05), `docs/v9/{EVIDENCE_INDEX,FAILURES,RELEASE_GATES,STATUS}.md`.
- **Tests actually run:** first 2-iteration probe exposed a doubled `tests/tests` path (`V9-F-006`); after fix, 20 iterations → `SOAK_REST_LIFECYCLES=20 median_last10_mib=34.43 last_mib=34.43 growth_pct=0.00 plateau=True all_200=True`, `SOAK_MCP_SESSIONS=10 all_pass=True`, exit 0; JSON parsed by Python stdlib (20 REST + 10 MCP samples); `git diff --check` clean.
- **Failure IDs:** `V9-F-006` added and resolved (`TEST_ORACLE_DEFECT`).
- **Regressions / unverified:** no server code changed; this is a loopback API lifecycle soak only — crash/device-loss recovery, adversarial loads and long-duration stability remain open; A1–A3 unchanged.
- **Next single work item:** `V9-043` — bounded cancellation/timeout check for translation jobs and MCP stdio (no orphan child processes, documented timeout codes), with a small evidence JSON; do not claim general soak coverage from it.
- **Blockers:** none new.

## Checkpoint `V9-041` — local header-conformant MCP HTTP client

- **UTC Timestamp:** `2026-12-01T15:07:00Z`
- **Europe/Berlin Timestamp:** `2026-12-01T16:07:00+01:00`
- **Branch / HEAD:** `feat/v9-hardening` @ `d4aae3e144fd3bc718dd37d240db6b8f98a2ad32` (working tree not committed)
- **Work item / intended behavior:** replace the HTTP-transport verification gap with a real local client that speaks the documented header protocol, without claiming official SDK support.
- **Files changed:** `tests/api/test_rest_framing.py` (`mcp_http_local_client`: discover/tools-list/tools-call with `MCP-Protocol-Version`, `Mcp-Method`, encoded `Mcp-Name`), `artifacts/v9/d4aae3e/api/api-conformance.md`, `docs/TEST_MATRIX.md` (API-15 PASS, API-16 SDK SKIP), `docs/release/STABLE_GATE_STATUS.md`, `docs/v9/{EVIDENCE_INDEX,RELEASE_GATES,STATUS}.md`.
- **Tests actually run:** REST framing script → `REST_HTTP_FRAMING_PASS`, `MCP_HTTP_LOOPBACK_PASS`, `MCP_HTTP_LOCAL_CLIENT_PASS`, `REST_TRANSLATION_JOBS_PASS`; `--with-sdk` → local client PASS plus explicit `MCP_HTTP_SDK_SKIP`; stdio framing/modern smoke and SDK 1.27.2 PASS; `OPENAPI_PASS (21 paths)`; `git diff --check` clean.
- **Failure IDs:** none new; first local-client attempt failed on the plain `Mcp-Name` header, corrected to the RFC-2047 base64 form already required by the protocol (`V9-F-005` remains resolved).
- **Regressions / unverified:** no server code changed; official SDK over HTTP is still SKIP and is not a green claim; A1–A3 unchanged.
- **Next single work item:** `V9-042` — bounded reliability slice: repeated REST/MCP session lifecycle and cancel/timeout checks with recorded sample counts and memory plateau, or document an environment limit if the harness is unavailable.
- **Blockers:** none new.

## Checkpoint `V9-040` — REST/MCP conformance re-check

- **UTC Timestamp:** `2026-12-01T15:02:22Z`
- **Europe/Berlin Timestamp:** `2026-12-01T16:02:22+01:00`
- **Branch / HEAD:** `feat/v9-hardening` @ `d4aae3e144fd3bc718dd37d240db6b8f98a2ad32` (working tree not committed)
- **Work item / intended behavior:** re-run real REST/MCP client conformance against the current binaries, remove outdated API claims, and avoid false PASS for the experimental local-HTTP transport.
- **Files changed:** `tests/api/test_rest_framing.py` (version-aware SDK selection and explicit `MCP_HTTP_SDK_SKIP`), `artifacts/v9/d4aae3e/api/api-conformance.md`, `docs/TEST_MATRIX.md` (21 paths, API-13..15), `docs/release/STABLE_GATE_STATUS.md`, `docs/v9/{EVIDENCE_INDEX,FAILURES,RELEASE_GATES,STATUS}.md`.
- **Tests actually run:** `scripts/check-openapi.ps1` → `OPENAPI_PASS (21 paths, 8 required endpoints)`; REST framing script → framing/loopback MCP/jobs PASS; `test_stdio.py` → framing + modern stdio PASS; `test_sdk.py` → `MCP_SDK_SMOKE_PASS sdk=1.27.2`; `--with-sdk` → explicit `MCP_HTTP_SDK_SKIP` after fixing the obsolete `mcp.Client` import; `git diff --check` clean.
- **Failure IDs:** `V9-F-005` added and resolved as `TEST_ORACLE_DEFECT` with an upstream protocol mismatch; HTTP transport remains unverified rather than green.
- **Regressions / unverified:** no server code changed; stdio and loopback contracts unchanged; official SDK cannot negotiate the custom `2026-07-28` local-HTTP protocol, so G8 is not green for that transport. A1–A3 unchanged.
- **Next single work item:** `V9-041` — either add a minimal documented HTTP MCP conformance client that sends the required headers (turning SKIP into a real local check) or move to reliability/soak evidence; choose after confirming the header contract in `mcp_server.cpp`.
- **Blockers:** none new; external A1–A3 remain owner-only.

## Checkpoint `V9-039` — reduction and GEMM kernel manifests

- **UTC Timestamp:** `2026-12-01T14:57:07Z`
- **Europe/Berlin Timestamp:** `2026-12-01T15:57:07+01:00`
- **Branch / HEAD:** `feat/v9-hardening` @ `d4aae3e144fd3bc718dd37d240db6b8f98a2ad32` (working tree not committed)
- **Work item / intended behavior:** extend the kernel contract set to a chunk-local reduction and a tiled GEMM, keeping shape/precision/dispatch verified against the live registry.
- **Files changed:** `tests/fixtures/kernels/reduce_sum_f32.manifest.json`, `tests/fixtures/kernels/matmul_f32.manifest.json`, `tests/unit/test_kernel_registry.cpp` (three-entry table, renamed `kernel_manifests_match_registry`), `docs/v9/{DECISIONS,EVIDENCE_INDEX,RELEASE_GATES,STATUS}.md`, `docs/TEST_MATRIX.md`, refreshed commit-linked logs.
- **Tests actually run:** red state first with two missing manifests (228 passed, 1 failed of 231); Python stdlib `json.load` accepted all three manifests; green state `229 passed, 2 skipped, 0 failed (231 selected)` on all four Vulkan/Release Windows profiles, `198/226` CPU-only, `200/226` Linux WSL; Windows CTest 3/3, Linux 1/1, zero warnings; `git diff --check` clean.
- **Failure IDs:** none added; red state was the expected missing-fixture condition. `V9-F-001`..`V9-F-004` remain resolved.
- **Regressions / unverified:** counts unchanged from `V9-038` because two cases were refactored into one table-driven test; only three of 25 advertised kernels have manifests, and no batched/mixed-precision claims were added. A1–A3 unchanged.
- **Next single work item:** `V9-040` — add the next shape class (e.g. `scan_f32` / `dot_f32`) to the manifest table only if its registry metadata and benchmark metadata are verified; otherwise move to a different P1 gate (REST/MCP conformance or reliability) and record why.
- **Blockers:** none new.

## Checkpoint `V9-038` — vecadd kernel contract manifest

- **UTC Timestamp:** `2026-12-01T14:51:31Z`
- **Europe/Berlin Timestamp:** `2026-12-01T15:51:31+01:00`
- **Branch / HEAD:** `feat/v9-hardening` @ `d4aae3e144fd3bc718dd37d240db6b8f98a2ad32` (working tree not committed)
- **Work item / intended behavior:** define a machine-readable contract for one stable kernel and bind it to the live registry so drift fails closed (contract §7.1).
- **Files changed:** `tests/fixtures/kernels/vecadd_f32.manifest.json` (new schema-v1 contract: semantics, f32 shape/precision, dispatch 64, CPU/Vulkan verification, test IDs, benchmark paths, limits), `tests/unit/test_kernel_registry.cpp` (new registry cross-check), `docs/v9/{DECISIONS,EVIDENCE_INDEX,RELEASE_GATES,STATUS}.md`, `docs/TEST_MATRIX.md`, `docs/release/STABLE_GATE_STATUS.md`, `README.md`, `docs/AGENT_STATUS.md`, `docs/v9/CLAIMS_LEDGER.md`, `artifacts/v9/d4aae3e/accessibility/a11y-checks.md`, refreshed commit-linked logs.
- **Tests actually run:** red state first (manifest missing → 228 passed, 1 failed of 231); Python stdlib `json.load` → `JSON_OK vecadd_f32 stable 64`; after fixture: `229 passed, 2 skipped, 0 failed (231 selected)` on Windows Vulkan/validation/release/analyze, `198/226` on CPU-only, `200/226` on Linux WSL; all Windows presets 3/3 CTest, Linux 1/1, zero warnings; `git diff --check` clean.
- **Failure IDs:** none added; red state was the expected missing-fixture condition, not a product defect. `V9-F-001`..`V9-F-004` remain resolved.
- **Regressions / unverified:** only `vecadd_f32` has a contract manifest so far; the other 24 advertised kernels remain unmanifested and must not be described as contract-complete. A1–A3 unchanged.
- **Next single work item:** `V9-039` — add manifests for one representative reduction (`reduce_sum_f32`) and one other shape class (e.g. `matmul_f32`), keeping the same schema and registry cross-check; update status only after green tests.
- **Blockers:** none new.

## Checkpoint `V9-037` — CUDA translator fails closed outside the kernel

- **UTC Timestamp:** `2026-12-01T14:43:19Z`
- **Europe/Berlin Timestamp:** `2026-12-01T15:43:19+01:00`
- **Branch / HEAD:** `feat/v9-hardening` @ `d4aae3e144fd3bc718dd37d240db6b8f98a2ad32` (working tree not committed)
- **Work item / intended behavior:** add a test-first negative fixture proving unsupported CUDA source outside `__global__` is not silently dropped (contract §6.2 / gate G4).
- **Files changed:** `tests/unit/test_translate.cpp` (new `translate_rejects_unsupported_source_outside_kernel` with positive control and two negative cases), `src/translation/cuda_source/translator.cpp` (source-level fail-closed scan for `__device__`, `template<`, `__constant__`), `README.md`, `docs/AGENT_STATUS.md`, `docs/TEST_MATRIX.md`, `docs/release/STABLE_GATE_STATUS.md`, `docs/v9/{CLAIMS_LEDGER,EVIDENCE_INDEX,FAILURES,RELEASE_GATES,STATUS}.md`, `artifacts/v9/d4aae3e/accessibility/a11y-checks.md`, refreshed commit-linked test logs.
- **Tests actually run:** red state confirmed (227 passed, 1 failed of 230; positive control passed, helper cases returned `HCS_SUCCESS`); after fix: `228 passed, 2 skipped, 0 failed (230 selected)` on `windows-tests`, `windows-validation`, `windows-release`, `windows-analyze`; CPU-only `197/225`; Linux WSL `199/225`; all six profiles 3/3 CTest on Windows and 1/1 on Linux, zero warnings; `git diff --check` clean.
- **Failure IDs:** `V9-F-004` added and resolved (`SOURCE_REGRESSION`); `V9-F-001`..`V9-F-003` remain resolved.
- **Regressions / unverified:** no behavioural regression in translation positives (same suite green); historical checkpoints above intentionally retain their older counts — current counts are those in this checkpoint and the current-state docs; A1–A3 unchanged.
- **Next single work item:** `V9-038` — machine-readable kernel contract manifest for one stable kernel (start with `vecadd`), with a test that manifest ID/shape/precision match the registry; expand only after that slice is green.
- **Blockers:** none new; external A1–A3 remain owner-only.

## Checkpoint `V9-036` — Windows matrix re-verified after header fix

- **UTC Timestamp:** `2026-12-01T14:32:12Z`
- **Europe/Berlin Timestamp:** `2026-12-01T15:32:12+01:00`
- **Branch / HEAD:** `feat/v9-hardening` @ `d4aae3e144fd3bc718dd37d240db6b8f98a2ad32` (working tree not committed)
- **Work item / intended behavior:** close the `V9-035` follow-up by rebuilding every remaining Windows preset after the `src/cli/args.h` change and confirming no warning/count regression.
- **Files changed:** refreshed build/CTest logs for `windows-validation`, `windows-cpu-only`, `windows-release`, `windows-analyze` under `artifacts/v9/d4aae3e/tests/`; this checkpoint. No source changes in this slice.
- **Tests actually run:** rebuild + CTest for the four remaining presets — all exit 0, all 3/3 CTest targets; analyze via `ctest --test-dir build/windows-analyze -C Debug`; no `warning`/`error` lines in any build log; `git diff --check` clean.
- **Regressions / unverified:** none observed; A1–A3 unchanged.
- **Failure IDs:** none added; `V9-F-001`..`V9-F-003` remain resolved.
- **Next single work item:** `V9-037` — choose one substantive P1 gate slice: kernel contract manifests (G3/G7) or HCSIR/CUDA negative fixtures (G4), starting with a small test-first fixture set; do not reopen external A1–A3.
- **Blockers:** none new.

## Checkpoint `V9-035` — Linux CPU qualification in WSL

> **Correction (`V9-036`):** all remaining Windows presets were subsequently rebuilt after the `args.h` change and passed 3/3 with zero warnings; the "not rebuilt" caveat in this checkpoint is resolved.

- **UTC Timestamp:** `2026-12-01T14:29:36Z`
- **Europe/Berlin Timestamp:** `2026-12-01T15:29:36+01:00`
- **Branch / HEAD:** `feat/v9-hardening` @ `d4aae3e144fd3bc718dd37d240db6b8f98a2ad32` (working tree not committed)
- **Work item / intended behavior:** qualify the `linux-cpu` preset on available Linux tooling and reconcile build-matrix evidence; no cross-vendor or clean-VM claim.
- **Files changed:** `src/cli/args.h` (explicit parentheses around `!scan && !convert`, semantics preserved), `artifacts/v9/d4aae3e/tests/linux-cpu.log`, `docs/TEST_MATRIX.md`, `docs/release/STABLE_GATE_STATUS.md`, `docs/v9/{COMPATIBILITY_MATRIX,EVIDENCE_INDEX,RELEASE_GATES,STATUS}.md`.
- **Tests actually run:** Ubuntu WSL toolchain probe (`cmake 4.2.3`, `ninja 1.13.2`, `g++ 15.2.0`); `cmake --preset linux-cpu`, `cmake --build --preset linux-cpu --parallel 4`, `ctest --preset linux-cpu --output-on-failure` → exit 0, 1/1 target, 198 passed, 26 skips, 0 failures (224 selected). Rebuild after the parser warning fix produced zero GCC warnings. `windows-tests` rebuild + CTest 3/3 after the same header change; `git diff --check` clean.
- **Regressions / unverified:** Windows presets other than `windows-tests` were not rebuilt after the `args.h` change (header is used by tools/tests, but 3/3 on `windows-tests` covers the compiled consumer); WSL is not a clean-disposable-VM substitute (A2); A1/A3 unchanged.
- **Failure IDs:** none added; `V9-F-001`..`V9-F-003` remain resolved.
- **Next single work item:** `V9-036` — rebuild the remaining Windows presets after the `src/cli/args.h` change and confirm 3/3 plus zero warnings; then consider kernel manifests or HCSIR negative fixtures as the next substantive gate work.
- **Blockers:** A1–A3 unchanged; build-matrix confirmation remains independent work.

## Checkpoint `V9-034` — zero-warning test fixture

- **UTC Timestamp:** `2026-12-01T14:23:52Z`
- **Europe/Berlin Timestamp:** `2026-12-01T15:23:52+01:00`
- **Branch / HEAD:** `feat/v9-hardening` @ `d4aae3e144fd3bc718dd37d240db6b8f98a2ad32` (working tree not committed)
- **Work item / intended behavior:** remove the non-blocking `C4996` warning without changing test semantics, then re-verify every affected profile.
- **Files changed:** `tests/unit/test_train_and_compat.cpp` (`fopen`/`fwrite`/`fclose` replaced by `std::ofstream` with `is_open`/`fail` checks); `docs/TEST_MATRIX.md`, `docs/release/STABLE_GATE_STATUS.md`, `docs/v9/{EVIDENCE_INDEX,RELEASE_GATES,STATUS}.md`; five build logs under `artifacts/v9/d4aae3e/tests/`.
- **Tests actually run:** rebuild + full CTest for all five Windows presets — `windows-tests`, `windows-validation`, `windows-release`, `windows-cpu-only` (3/3 each) and `windows-analyze` (`ctest -C Debug`, 3/3); no `warning` or `error` lines in any build log; `git diff --check` clean.
- **Regressions / unverified:** no behaviour change intended; unit counts unchanged (227/229 or 196/224 CPU-only); Linux CPU preset still not re-run this session; external blockers A1–A3 unchanged.
- **Failure IDs:** none added; `V9-F-001`..`V9-F-003` remain resolved.
- **Next single work item:** `V9-035` — re-run the Linux CPU preset (`cmake --preset linux-cpu`, build, `ctest --preset linux-cpu`) if the WSL/Linux toolchain is available; otherwise record it as an environment limitation and select the next independent gate (kernel manifests or HCSIR negative fixtures).
- **Blockers:** A1–A3 unchanged; Linux CPU availability is the only new environment question.

## Checkpoint `V9-033` — full Windows build-matrix requalification

> **Correction (`V9-034`):** the C4996 warning noted here was removed; all five Windows presets now build with zero MSVC warnings. Counts and 3/3 results are unchanged.

- **UTC Timestamp:** `2026-12-01T14:21:15Z`
- **Europe/Berlin Timestamp:** `2026-12-01T15:21:15+01:00`
- **Branch / HEAD:** `feat/v9-hardening` @ `d4aae3e144fd3bc718dd37d240db6b8f98a2ad32` (working tree not committed)
- **Work item / intended behavior:** re-run the remaining supported Windows presets with `hcs_ui_a11y` present and reconcile every derived count statement.
- **Files changed:** `artifacts/v9/d4aae3e/tests/windows-cpu-only.log`, `windows-release.log`, `windows-analyze-configure.log`, `windows-analyze-build.log`, `windows-analyze-ctest.log`; `docs/TEST_MATRIX.md`, `docs/release/STABLE_GATE_STATUS.md`, `docs/v9/{EVIDENCE_INDEX,RELEASE_GATES,STATUS}.md`.
- **Tests actually run:** configure + build + `ctest --output-on-failure` for `windows-cpu-only` (3/3; 196 passed, 28 skipped, 224 selected) and `windows-release` (3/3; 227/229); `windows-analyze` configure + build exit 0 and `ctest --test-dir build/windows-analyze -C Debug --output-on-failure` 3/3 (227/229). `windows-tests` and `windows-validation` were already at 3/3 in V9-032. `git diff --check` clean.
- **Regressions / unverified:** one pre-existing non-blocking `C4996` warning (`fopen`) in `tests/unit/test_train_and_compat.cpp:219` appeared in CPU-only, Release and Analyze builds; Linux CPU preset not re-run this session. No new failures; no claim about A1–A3 changed.
- **Failure IDs:** none added; `V9-F-001`..`V9-F-003` remain resolved.
- **Next single work item:** `V9-034` — eliminate the `C4996` warning in `test_train_and_compat.cpp` using a safe API, then re-run the affected profiles and confirm zero MSVC warnings; keep the change confined to that fixture.
- **Blockers:** A1–A3 unchanged; warning cleanup and Linux CPU verification remain independent work.

## Checkpoint `V9-032` — repeatable accessibility regression check

- **UTC Timestamp:** `2026-12-01T14:12:57Z`
- **Europe/Berlin Timestamp:** `2026-12-01T15:12:57+01:00`
- **Branch / HEAD:** `feat/v9-hardening` @ `d4aae3e144fd3bc718dd37d240db6b8f98a2ad32` (working tree not committed)
- **Work item / intended behavior:** make the V9-031 accessibility assertions repeatable and machine-checked, and keep all derived test-count documents consistent.
- **Files changed:** `tests/ui/check_a11y.ps1` (new served-DOM + contrast checker, 19 assertions, bounded loopback server with cleanup), `CMakeLists.txt` (`hcs_ui_a11y` CTest target, 90s timeout), `README.md`, `docs/AGENT_STATUS.md`, `docs/TEST_MATRIX.md`, `docs/release/STABLE_GATE_STATUS.md`, `docs/v9/{EVIDENCE_INDEX,RELEASE_GATES,UI_TEST_MATRIX,FAILURES,STATUS}.md`, `artifacts/v9/d4aae3e/accessibility/a11y-checks.md`, both commit-linked CTest logs refreshed.
- **Tests actually run:** `cmake --preset windows-tests`, `--build --preset windows-tests --parallel 4`, `ctest --preset windows-tests --output-on-failure` → 3/3; same three commands for `windows-validation` → 3/3; direct checker → `PASS: served Studio a11y contract (19 checks)`; `git diff --check` clean.
- **Failure IDs:** `V9-F-003` added and resolved (`TEST_ORACLE_DEFECT`: over-specific focus-rule assertion); `V9-F-001`/`V9-F-002` remain resolved.
- **Regressions / unverified:** CPU-only, Release and Analyze were not re-run after adding the third CTest target and are explicitly marked not re-qualified at 3/3; no keyboard traversal, screen-reader run, 200%-zoom test or full WCAG audit — G7/G13 remain Partial.
- **Next single work item:** `V9-033` — re-run the remaining supported presets (`windows-cpu-only`, `windows-release`, `windows-analyze`) with the new CTest target, save commit-linked logs, and reconcile any count drift; do not touch external A1–A3 gates.
- **Blockers:** A1–A3 unchanged; build-matrix and documentation work remains possible without them.

## Checkpoint `V9-031` — scoped Studio accessibility verification

- **UTC Timestamp:** `2026-12-01T14:08:50Z`
- **Europe/Berlin Timestamp:** `2026-12-01T15:08:50+01:00`
- **Branch / HEAD:** `feat/v9-hardening` @ `d4aae3e144fd3bc718dd37d240db6b8f98a2ad32` (working tree not committed)
- **Work item / intended behavior:** make focus, control names and dynamic result states perceivable in the embedded Studio UI; record only what was actually verified.
- **Files changed:** `src/api/rest/ui_page.cpp` (visible `:focus` outline, `aria-pressed` on tabs, explicit Width/Height labels, `aria-label` for operation select and CUDA textarea, `aria-live` on six dynamic regions, labelled settings controls), `artifacts/v9/d4aae3e/accessibility/a11y-checks.md`, `artifacts/v9/d4aae3e/screenshots/studio-1440x900-after-a11y.png`, `docs/v9/{UI_TEST_MATRIX,EVIDENCE_INDEX,RELEASE_GATES,STATUS}.md`.
- **Tests actually run:** `cmake --build --preset windows-tests --parallel 4` exit 0; `ctest --preset windows-tests --output-on-failure` 2/2; live `/ui/` served-DOM assertions (aria-pressed 1 true / 5 false, aria-live 6, labels and focus rule present); WCAG contrast calculation for seven pairs (18.14, 7.47, 8.45, 11.42, 9.41, 10.84, 8.86 — all >=4.5:1); 1440x900 re-capture exit 0 with visual review; `git diff --check` clean.
- **Regressions / unverified:** no layout regression observed; no automated keyboard traversal, screen-reader run, 200%-zoom test, full WCAG 2.2 AA audit or all-route screenshot sweep — G7/G13 stay Partial.
- **Failure IDs:** no new failure; `V9-F-002` remains a resolved test-oracle defect, `V9-F-001` resolved.
- **Next single work item:** `V9-032` — add a repeatable served-DOM accessibility regression check (`scripts/check-ui-a11y.ps1` or a CTest target) for the verified attributes, run it against the built server, and record the exact command; do not claim full WCAG conformance.
- **Blockers:** A1–A3 unchanged; regression tooling and documentation work remains possible without them.

## Checkpoint `V9-030` — narrow-layout CSS and capture-oracle correction

- **UTC Timestamp:** `2026-12-01T14:04:44Z`
- **Europe/Berlin Timestamp:** `2026-12-01T15:04:44+01:00`
- **Branch / HEAD:** `feat/v9-hardening` @ `d4aae3e144fd3bc718dd37d240db6b8f98a2ad32` (working tree not committed)
- **Work item / intended behavior:** remove horizontal clipping at the smallest viewable width and avoid false UI verdicts from cropped screenshots.
- **Files changed:** `src/api/rest/ui_page.cpp` (max-width:640px rules for header/nav/grid/tables/inputs), `tests/ui/capture_ui.ps1` (reject widths below 500, document Chrome minimum), `artifacts/v9/d4aae3e/screenshots/studio-500x844-viewport-probe.png` and `metadata.json`, `docs/v9/{UI_TEST_MATRIX,EVIDENCE_INDEX,RELEASE_GATES,FAILURES,STATUS}.md`.
- **Tests actually run:** `cmake --build --preset windows-tests --parallel 4` exit 0 (recompiled `ui_page.cpp` and generated SPIR-V); `ctest --preset windows-tests --output-on-failure` 2/2; served `/ui/` HTML confirmed to contain the media query; Chrome headless probe reported `innerWidth=500` for a 390px window; 500x844 capture exit 0 and visually clean; `-Viewport 390,844` now exits 1 with an actionable error; `git diff --check` clean.
- **Visual review:** at 500x844 navigation wraps into two rows, the device/memory tables fit and the status badge is fully visible. Desktop 1440x900/1280x800 remain clean (media query does not apply there).
- **Failure IDs:** `V9-F-002` reclassified from `SOURCE_REGRESSION` to `TEST_ORACLE_DEFECT` — the earlier "overflow" was a crop of a 500px layout, not a UI failure; `V9-F-001` remains resolved.
- **Regressions / unverified:** widths below 500 remain unverified and no responsive support is claimed there; no keyboard, focus, contrast or 200%-zoom sweep performed; G7/G13 stay Partial.
- **Next single work item:** `V9-031` — bounded keyboard/accessibility sweep of the stable Studio routes (focus order, visible focus, labels, status text not colour-only), record results in `UI_TEST_MATRIX.md`; fix only concrete failures with re-verification.
- **Blockers:** A1–A3 unchanged; accessibility and documentation work remains possible without them.

## Checkpoint `V9-029` — versioned UI evidence and narrow-layout defect

> **Correction (`V9-030`):** the 390x844 observation was a cropped capture, not a UI defect; `V9-F-002` is now classified `TEST_ORACLE_DEFECT`. The original screenshots are retained as evidence of the tool limitation.

- **UTC Timestamp:** `2026-12-01T14:00:37Z`
- **Europe/Berlin Timestamp:** `2026-12-01T15:00:37+01:00`
- **Branch / HEAD:** `feat/v9-hardening` @ `d4aae3e144fd3bc718dd37d240db6b8f98a2ad32` (working tree not committed)
- **Work item / intended behavior:** capture real Studio screenshots at defined viewports, visually inspect them, and record only verified status; no claim of narrow responsive support without evidence.
- **Files changed:** `tests/ui/capture_ui.ps1` (optional `-Viewport W,H` with range validation, default `1280,900` preserved, PASS line includes viewport); `artifacts/v9/d4aae3e/screenshots/{studio-1440x900.png,studio-1280x800.png,studio-390x844.png,metadata.json}`; `docs/v9/{UI_TEST_MATRIX,EVIDENCE_INDEX,RELEASE_GATES,FAILURES,STATUS}.md`.
- **Tests actually run:** invalid viewport `-Viewport bad` -> exit 1 with actionable error; headless Chrome captures at 1440,900 / 1280,800 / 390,844 -> exit 0 with PNG magic-byte and size checks; `ctest --preset windows-tests --output-on-failure` -> 2/2 after the script change; `git diff --check` clean.
- **Visual review:** 1440x900 and 1280x800 clean (live version `9.0.0-rc.1`, devices and memory tables readable). 390x844 has horizontal overflow in header/navigation/tables and a truncated status badge -> `V9-F-002`; G7/G13 downgraded to Partial.
- **Regressions / unverified:** narrow layout defect open; no keyboard, focus, contrast or 200%-zoom sweep performed; CTest screenshot remains temporary but now has versioned, commit-linked desktop evidence.
- **Failure IDs:** added `V9-F-002`; `V9-F-001` remains resolved with regression proof.
- **Next single work item:** `V9-030` — add a narrow-width CSS rule to the embedded Studio UI, rebuild, re-capture `390,844` into the same commit-linked screenshot path, visually inspect, then update `UI_TEST_MATRIX.md`, `RELEASE_GATES.md` and `FAILURES.md` only if the defect is actually gone.
- **Blockers:** A1–A3 unchanged; independent UI work remains possible without them.

## Checkpoint `V9-028` — V9 control-document reconciliation

- **UTC Timestamp:** `2026-12-01T13:57:18Z`
- **Europe/Berlin Timestamp:** `2026-12-01T14:57:18+01:00`
- **Branch:** `feat/v9-hardening`
- **Baseline SHA:** `d4aae3e144fd3bc718dd37d240db6b8f98a2ad32` (`main`, tag `v9.0.0-rc.1`)
- **Current HEAD SHA:** `d4aae3e144fd3bc718dd37d240db6b8f98a2ad32` (no new commit; working tree has reviewed, uncommitted changes)
- **Active contract:** `AGENTS.md`; `AGENTSv9.md` is the labelled ratification snapshot (ADR-V9-001)

### Work items

- `V9-001`..`V9-023`: Phases 0–9, `v9.0.0-rc.1` merged in `d4aae3e`, PR #2 Cloud CI 9/9 green.
- `V9-024`..`V9-027` (prior agent, uncommitted): added `stress_vulkan_bounded_buffer_churn_stays_under_cap`, updated test counts to `227/229`, archived the V1 contract in `docs/historical/AGENTS_V1.md`, promoted the V9 contract to `AGENTS.md`.
- `V9-028` (this item): intended behavior — every V9 control document must agree with the re-verified source/test state; no release claim may be promoted without evidence.

### Files changed and reason

- `docs/v9/RELEASE_GATES.md`: corrected stale `226/228` / `225/227` counts, added G11–G13, marked partial/blocked gates honestly.
- `docs/v9/MASTERPLAN.md`: phase statuses aligned with commit evidence; corrected device name; contract pointer updated.
- `docs/v9/STATUS.md`: full §2.3 checkpoint restored (this file).
- `docs/v9/EVIDENCE_INDEX.md`: indexed V9 test logs, V9 baselines, RC1 artifacts and historical/demo evidence with statuses.
- `docs/v9/CLAIMS_LEDGER.md`: current verified test count `227/229` with 2 symlink skips.
- `docs/v9/UI_TEST_MATRIX.md`: clarified that live capture is temporary and the versioned gallery remains open.
- `docs/v9/DECISIONS.md`: fixed display encoding, clarified active contract, added ADR-V9-003 (commit-linked evidence and honest release tier).
- `AGENTS.md` / `AGENTSv9.md`: removed trailing whitespace (markdown `<br>` line breaks), labelled snapshot, recorded resolved baseline-gap status.
- `artifacts/v9/d4aae3e/tests/windows-tests.log`, `.../windows-validation.log`: commit-linked CTest evidence copied from build directories.

### Tests and builds actually run

- `cmake --build --preset windows-tests --parallel 4` → exit 0 (incremental rebuild after stress-test change).
- `ctest --preset windows-tests --output-on-failure` → 2/2 CTest targets passed.
- `build/windows-tests/RelWithDebInfo/hcs_tests.exe` → `227 tests passed, 2 skipped, 0 failed (229 selected)`; `stress_vulkan_bounded_buffer_churn_stays_under_cap` PASS.
- `cmake --build --preset windows-validation --parallel 4` → exit 0; `ctest --preset windows-validation --output-on-failure` → 2/2; `hcs_tests.exe` → `227 passed, 2 skipped, 0 failed (229 selected)`, `VK_LAYER_KHRONOS_validation` enabled, no new validation errors.
- `git diff --check` → clean (no trailing whitespace or blank-line-at-EOF issues).
- Environment: Windows 11 Pro 10.0.26200, Ryzen 7 7735HS, Radeon 680M (UMA), Vulkan 1.4.315, MSVC 19.44 / MSBuild 17.14.40.

### Regressions, unverified effects and failures

- No source regression found; the prior agent's stress test passes in both verified profiles.
- `V9-F-001` (doc drift, classification `SOURCE_REGRESSION`): stale gate/test counts and missing G11–G13; fixed in `V9-028`, regression guard is this checkpoint plus `EVIDENCE_INDEX.md`.
- Unverified: A1 signing, A2 clean disposable VM, A3 physical Intel/NVIDIA hardware; temporary UI screenshot, versioned V9 screenshot gallery (G13), V9-specific soak (G12).

### Next single work item

`V9-029`: version and capture a commit-linked V9 Studio screenshot set (1440x900, 1280x800) into `artifacts/v9/<commit>/screenshots/`, visually inspect it, and update `UI_TEST_MATRIX.md` / G13 only after inspection. Do not claim accessibility conformance without a keyboard/contrast sweep.

### Blockers and remaining independent work

- External blockers A1–A3 remain owner-only; no mock, virtual GPU or fabricated certificate was used as a substitute.
- Independent work remains possible: screenshot versioning and visual review, HCSIR/CUDA negative fixtures, kernel contract manifests, documentation drift checks, and bounded reliability tests.
- Commit policy: changes are left uncommitted because the owner did not explicitly authorize a commit in this session; the tree is clean under `git diff --check` and ready for a focused commit on request.

## Checkpoint `v10.2.0-rc.2` — fmt-fixed main, full sweep, MCP stack repaired (2026-12-07, Europe/Berlin)

- **Git:** branch `main`, parent `f0ea439` (`style(v20-011): cargo fmt parser.rs` — fixed the only failing ubuntu CI `cargo fmt` job; CI run `47520416192` success on `f0ea439`).
- **Work item:** release-candidate refresh where everything is provable: version bump to `10.2.0-rc.2` (header/pyproject/`__init__`/Cargo workspace), fresh 6-preset sweep, fresh raw benchmark JSON, rebuilt dual installers + wheel, SBOM/SHA256SUMS, doc gates green, local OpenCode MCP stack fully repaired (33/33 servers connected).
- **Tests/builds actually run (all exit 0):** `windows-tests` 7/7 (256/256), `windows-validation` 7/7, `windows-release` 7/7, `windows-analyze` 7/7 (Debug /analyze), `windows-cpu-only` 7/7, `linux-cpu` 2/2 (224 tests, GCC/WSL). UI suites pass serially (`hcs_ui_routes`/`hcs_ui_keyboard` are parallel-browser flaky only). Rust 48 tests green, clippy/fmt clean. Live REST: `OPENAPI_LIVE_ROUTES_PASS covered=37/37` + framing/MCP/translation/LoopCD/adapter-parity/phone-status PASS. Wheels: `WHEEL_SMOKE_PASS 10.2.0-rc.2` in a clean venv. Installers: `SETUP_EXE_PASS` Vulkan `05243c5a…` and CPU `c4d2350a…` (`desktop_shortcuts=4`, `user_data_preserved=true`, system files unchanged). Fresh benchmarks: `radeon680m-2026-12-07-v10rc2.json` + `ryzen7735hs-cpu-2026-12-07-v10rc2.json` (30 raw samples/row); `BENCH_TABLE_PASS rows=8`; README table regenerated from the new JSON. Gates: `VERSION_MANIFEST_PASS`, `DOC_CONSISTENCY_PASS`, `OPENAPI_PASS (37 paths)`, `SECRET_SCAN_PASS (516 files)`, `git diff --check` clean.
- **MCP repair (host tooling, outside the repo):** rebuilt four dead servers whose source dirs were deleted (`C:\LocalAIBACKEND`, `C:\qwen-hybrid-infra`): `localai-gateway`, `rsi-capture` (new Node CJS servers under `~/.config/opencode/servers/`), `qwen-colab` (new stdio server) and `ultra-browser` (new CJS server). Pinned `colab_mcp` deps (`fastmcp==2.14.5` + `mcp==1.30.0` with documented shims), set `PYTHONUTF8=1`/`PYTHONIOENCODING=utf-8` on every Python MCP server — this fixed the CP850-exit-255 class. `opencode mcp list`: **33/33 connected**.
- **Failures fixed:** none new in-repo; the two UI ctest flake cases were reproduced once and pass serially (parallel-browser contention, no product defect).
- **Honest scope:** A1 (unsigned installers), A2 (clean VM), A3 (Intel/NVIDIA), physical Android device remain open. No stable tag.
- **Next single work item:** publish the `v10.2.0-rc.2` prerelease, then start the V21 roadmap work items.

## Checkpoint `V21-002` — setup endpoints + GGUF tensor-table wrapper (2026-12-07 21:15 UTC+1 / Europe/Berlin)

- **Git:** branch `main`, parent `8330f77` (V21 masterplan), HEAD `95bea81`. CI on the release commit `10134a5` initially FAILED in 3 jobs: committed test expected the new `setup/status` ok-semantics while the handler change was left uncommitted — resolved by committing the paired slice `95bea81`.
- **Work items:** V21-002 (`GET /api/v1/setup/status` real component probes + `POST /api/v1/setup/run` safe repair + Studio Local Setup section + OpenAPI) and V21-001 first slice (adapter-side GGUF tensor-table reader as a thin, fail-closed wrapper over the verified `gguf_editor` parser — no duplicate parser, per ADR-worthy reuse decision).
- **Tests actually run (exit 0):** unit suite `258 passed, 3 skipped, 0 failed (261 selected)` incl. new `gguf_tensor_table_wrapper_returns_verified_map`; focused `rest_setup_status_and_run` PASS locally (the CI failure class reproduced on HEAD, fixed by the paired commit). `V21 masterplan` committed with 3 documented web-research rounds (ZLUDA/SCALE/chipStar; llama.cpp-Vulkan RDNA3 1.44x + hidden-size collapse caveat; DMCA §1201(f)/EU Art. 6 clean-room frame).
- **Files:** `src/api/rest/rest_server.cpp` (+setup endpoints, ready-semantics), `studio/{index.html,app.js}`, `docs/api/openapi.json` (45 lines), `src/inference/gguf_adapter/{h,cpp}`, `tests/unit/test_gguf_adapter.cpp`, `docs/v21/V21_MASTERPLAN.md`.
- **Next single work item:** V21-002 dequant kernels (Q8_0/F16→F32) per masterplan §1, after CI on `95bea81` is green.

## Checkpoint `V21-003/007` — fused Q8_0 GEMV + dequant + download pipeline (2026-12-07 ~22:30 UTC+1)

- **Git:** branch `main`; `a92b4d9` (dequant_q8_0 kernel, CI green), `cb192b7` (dequant_f16, CI green), `ec0bd00` (fused gemv — CI red due to an inconsistent `git add -A` sweep that paired rest_server references with an uncommitted header; resolved by pushing `2bff91e`/`179e88a`), `54a4b34` (hcsbench gemv case + download_jobs fixes), `aae47a8` (dequant bench case).
- **Measured on Radeon 680M (verified rows):** `gemv_q8_0_f32 256x1024` median **0.218 ms**; `dequant_q8_0_f32 n=1Mi` median **0.276 ms**; both `verified:true` against CPU oracles.
- **Tests:** 265 unit tests passed, 0 failed (268 selected); CTest 7/7; SHADER_COVERAGE 29/29; SECRET_SCAN 532 files.
- **Fixes during slice:** shader byte-alignment (34-byte blocks), word-aligned row strides, `bInheritHandle` → `bInheritHandle` struct field, shared_ptr cancel flag for copyable list entries.
- **Next:** F16-GEMV + fit/docs checkpoint, V21-005 ZLUDA ADR, dequant/GEMV bench table regeneration.

## Checkpoint `V21-003c/006` — CI restored green, F16 GEMV, agent-bench hardening (2026-12-07 ~23:20 UTC+1)

- **Git:** `main`; `1b5370d` (python resolver), `33f5bd1` (gemv_f16_f32), `7fb38f4` (pytest-free selftest). CI **success** run `47928301329` on `7fb38f4` — first fully green hosted run since the V21 kernel wave started.
- **New kernels (all verified vs CPU oracles, 30-kernel registry):** `dequant_q8_0_f32` (byte-aligned ggml blocks), `dequant_f16_f32` (bit-exact binary16 widening incl. subnormal/inf/NaN), `gemv_q8_0_f32` (fused, measured **0.218 ms** 256x1024 on 680M), `gemv_f16_f32` (fused, odd-tail tested). SHADER_COVERAGE 30/30; 266 unit tests 0 failed; CTest 7/7 serial.
- **Root-caused CI failures this wave:** (1) download-jobs worker busy-spin when only terminal entries exist — wait predicate now requires a queued job, lazy spawn with EPERM guard, POSIX fail-transition keeps lock; (2) agent-bench selftest assumed pytest on runners + WSL python shims exit 127 — pytest-free oracle + probing interpreter resolver. Both repro'd locally before fixing (V9 §3.2).
- **Honest scope:** no CUDA-binary claims; gemv numbers are submit+wait wall-clock on one device, not device-timestamp time; Linux download lane is unsupported-by-design and marked failed honestly.
- **Next:** V21-008 closed-format protocol doc (no-op gate), V21-009 mobile GGUF catalog slice, then bench-table regeneration + claims ledger refresh.

## Checkpoint `V21.1` — split GEMV family + Q4_0 dequant (2026-12-08)

- **Git:** `main`; commits `d8c9343` (split kernel), `fda3bbc` (A/B probe), `afd58f1` (tuning matrix), `3e1e0c4`/`468f764` (bench cases), `18e204d`/`b43bbe0` (program-path tests + F16 split kernel), `b9d9e73` (Q4_0 dequant). CI **success** on every push — 32-commit green streak since `7fb38f4`.
- **Measured (Radeon 680M, verified vs CPU oracles):** gemv_q8_0_split **0.1205 ms** (1.66x vs simple), gemv_f16_split **0.1697 ms** (2.33x), bench-verified 0.146/0.179 ms; dequant_q8_0 0.180 ms, dequant_f16 0.218 ms; tuning matrix kSplits 4/8/16/32 all oracle-checked.
- **Registry:** 33 kernels, all manifests, SHADER_COVERAGE 33/33; `/api/v1/kernels` + Studio table expose them (future-proof count test).
- **Key lesson recorded:** the CPU-oracle Q4_0 layout (low/high nibble pairs, −8 offset) differs from naive ggml reading — caught by the 1e-6 exact test, fixed before landing.
- **Next:** continue loop; stable-tag position unchanged (A1–A3 owner-blocked).
