# V31 Evidence index — commands, exit codes, UTC, hashes

## E-01 · 2026-12-11T14:45Z · V31-000 baseline

Command: `git status --short; git branch --show-current; git rev-parse HEAD; git log --oneline -5; git diff --check`
Workdir: `D:\HCSUDA`. Exit: 0 for git commands; `DIFFCHECK_EXIT=0`.
Result: untracked `AGENTS_HCSUDA_V31.md`; branch `feat/v29-platform-lane`; HEAD `3933d7585ac60165d32ef82640298f4b8fa73813`; last commit `feat(v29): platform lane with app shell, HF contract and agentic studio`. `docs/v31/` created. No file modified outside the new plan and this ledger.

## E-02 · 2026-12-11T14:46Z · V31-000 ledger created

Command: create `docs/v31/{STATUS,EVIDENCE_INDEX,FAILURES,DECISIONS,GATES,CONSENT,RESEARCH_SOURCES,RELEASE}.md`. Exit: 0.
Result: eight ledger files exist; all packages except V31-000 are PENDING; inherited halts B-007/R-03/Q-NEW-01, absent weights, consent gate, SSE buffering, missing authorization gate, static MCP table, absent Android copy/icon resources and release confirmation are recorded as open. No research claim is marked verified; no asset is approved for download.

## E-03 · 2026-12-11T14:50Z · V31-001 research source ledger

Commands: `fetch_fetch` on arxiv 2412.07986, 2505.22438, eprint 2026/3020, 2026/3145, 2026/3187, Lean FRO RH blog, Android adaptive-icon doc; GitHub MCP `get_file_contents` on `anthropics/formal-math` path `vp-vnp/README.md` and `openai/math` path `README.md`; `websearch` for correct mobile-training IDs. Exit: fetch 6/8 with usable content, 1 robots.txt block (GitHub HTML), 1 source mismatch; MCP 2/2.
Result: two plan §2 arXiv IDs were wrong and are corrected in `RESEARCH_SOURCES.md` (MobileFineTuner 2512.08211; MLCOST++ unverified, replaced by MeBP 2510.03425 and MeSP 2602.13069). GitHub HTML fetch is blocked by robots.txt (`SOURCE_BLOCKED`); MCP delivered the two README texts with SHA-256 `20bb96a8…` and `4b785842…`. All crypto/math rows carry the no-break/no-settled caveat. No third-party file was committed.

## E-04 · 2026-12-11T14:52Z · V31-002 consent gate

Command: `git check-ignore -v artifacts/SHWTY-Mobile-v17.0.0.apk artifacts/android-models/onnx/model_int8.onnx models/Qwen3.5-0.8B-Base/model.safetensors artifacts/research/test.pdf`. Exit: 0.
Result: all four paths are ignored (`.gitignore:6:/artifacts/` and `.gitignore:18:/models/`). `docs/v31/CONSENT.md` has no OWNER_APPROVED row, so no V31 asset was downloaded; V31-003 real-weight readiness is BLOCKED with `CONSENT_NOT_APPROVED` / `WEIGHTS_NOT_AVAILABLE`. Synthetic-fixture and metadata packages may proceed.

## E-05 · 2026-12-11T14:55–15:00Z · V31-004/005 ADR-010 and model vault

Commands: write `docs/v31/adr/ADR-010.md`; add `showModelVault()` and a `Models` action chip in `MainActivity.java`; `scripts\build_android_apk.ps1`; `adb install -r`; `adb shell am force-stop/start`; `uiautomator dump`; `input swipe`/`input tap`; `adb exec-out screencap -p`. Exit: build 0, install 0, taps 0, screenshot 0.
Result: rebuilt debug APK SHA-256 `6cd69703b22c790a…` (supersedes `fdee52a5…`). ADR-010 selects option C (metadata-only) first; A/B stay gated by owner consent and the 600 MB memory plan; no 9B under B-007. The `Models` dialog shows repo `lukey03/Qwen3.5-9B-abliterated-GGUF`, revision `dac35c638…`, 5,627,044,704 B, LFS SHA `dba64d0e…c4695`, licence Apache-2.0, `installed:false`, `loaded by chat:false`, and the read-only local GGUF catalog JSON. UI dump contains "vault"; screenshot `docs/screenshots/v31/V31-005-model-vault.png` 480,006 B. No network request and no weights loaded by this screen.

## E-06 · 2026-12-11T15:00–16:10Z · V31-006 native micro-step bridge

Commands: add `android/shwty-mobile/jni/train_bridge.cpp`; extend `scripts/build_android_apk.ps1` with NDK clang build for `arm64-v8a`/`x86_64`; add `LocalTools.trainNative()` + `/train-native` chip/handler; rebuild; `adb install -r`; AVD taps; `run-as ... cat files/transcript.jsonl`; `adb logcat -d`. Exit: build 0, install 0, taps 0, proof reads 0.
Result: first build attempt with C++ STL failed at runtime (`UnsatisfiedLinkError: libc++_shared.so`); repaired by pure-C bridge with `clang -x c`, recorded in `ADR-011.md`. Final debug APK 160,662,897 B, SHA-256 `d8c04622d9a31a1a…`. Transcript proof: `{"ok":true,"synthetic":true,"weight_update":false,"label":"bounded synthetic NDK micro-step, not a trained model","steps":1,"n":8,"digest":"8923b0d9d9f1cd463f2ebe02063ce91b9006470cb285e9d1868f7958104c3e99"}`. No UnsatisfiedLinkError/FATAL after repair. Screenshot `docs/screenshots/v31/V31-006-native-step.png` 523,946 B. No real weights, no transformer kernel, no quality claim.

## E-07 · 2026-12-11T16:15Z · V31-017/018 research ledgers

Commands: write `docs/v31/research/{ELLIPTIC_CURVE,SHA256_STATUS,AI_MATH_LEAN}.md` and `scripts/check_research_ledger.py`; `python -B scripts\check_research_ledger.py`. Exit: 0.
Result: `RESEARCH_LEDGER_PASS` with 5/6/7 table rows and the mandatory caveat string in all three files; 13 source rows in `RESEARCH_SOURCES.md`. ECC ledger states Pollard rho remains the best practical attack and no deployed curve is broken; SHA-256 ledger separates SHA-1 from SHA-2 and states no practical SHA-256 break; Lean tracker levels RH as community-certified, Anthropic VP≠VNP as lab-CI machine-checked with no human check, and OpenAI math as partial Lean/raw research data. No `*.lean` file was added and no crypto-break or settled-proof claim was made.

## E-08 · 2026-12-11T16:20Z · V31-014 offline local guide (partial)

Commands: add `showOfflineGuide()` and a `Guide` action chip, `/guide` handler and an honest composer hint in `MainActivity.java`; rebuild; `adb install -r`; AVD scroll/tap; `uiautomator dump`; screenshot. Exit: build 0, install 0, tap 0, screenshot 0.
Result: rebuilt debug APK 160,679,281 B, SHA-256 `67a14a4604f57397…`. The guide sheet contains four sections (what works offline, models and consent, data stays here, recovery) and four task-named starter prompts. UI dump contains "Offline local guide"; screenshot `docs/screenshots/v31/V31-014-offline-guide.png` 486,014 B. Copy is still hardcoded in Java; `strings.xml` migration and the chip reduction to four primary controls remain PENDING under V31-014, so gate G14 is PARTIAL, not PASS.

## E-09 · 2026-12-11T16:25Z · V31-011 skills in Studio + CI

Commands: add `<select id="ideSkillSelect">` to `index.html`; add `loadSkills()` fetching `GET /api/v1/skills` in `app.js`; register `hcs_skills_registry` and `hcs_research_ledger` CTests in `CMakeLists.txt`; add both validators to `.github/workflows/ci.yml`; `node --check`; `cmake -S/-B`; `cmake --build`; `ctest`; Playwright open `http://127.0.0.1:8712/ui/` and find `hcsuda-core`. Exit: 0 for all commands.
Result: `node --check` 0; CMake configure/build 0; CTest `100% tests passed out of 22` with 3 browser tests explicitly Skipped (20/19 counts: 19 passed, 3 skipped). Browser combobox "Local skill" lists both `hcsuda-app-shell` and `hcsuda-core` with their descriptions from the live endpoint. Screenshot `docs/screenshots/v31/V31-011-skills-picker.png`. Local REST server and browser were stopped after the check.

## E-10 · 2026-12-11T16:30Z · V31-008/009 blocked by response architecture

Command: inspect `src/api/rest/rest_server.cpp:504-513,2382` and `tools/hcsbridge-rest/main.cpp:57-66`. Exit: 0.
Result: `sseResponse()` builds the complete body including `Content-Length`, `handleRequest()` returns one string, and `sendAll()` writes that string after the handler completes. There is no socket callback from the handler, so "first event before completion" cannot be measured without changing the REST transport signature. V31-008 and V31-009 are BLOCKED with `SSE_BUFFERED_NOT_STREAMED` / `AUTHORIZATION_GATE_MISSING`; no fake streaming or approval control is added. Existing client-side incremental parsing (E-14 in v30) remains true but is not server-side streaming.

## E-12 · 2026-12-11T16:35Z · V31-013 harness-revision RSI

Commands: write `scripts/hcs_v31_rsi.py` and `docs/v31/adr/ADR-014.md`; register `hcs_v31_rsi` in `CMakeLists.txt`; `cmake -S/-B`, `cmake --build`, `ctest -R "hcs_v31_rsi|hcs_skills_registry|hcs_research_ledger"`. Exit: 0 for all commands.
Result: `RSI_HARNESS_PASS`, `model_training:false`, `promotion:false`, external safety verdict true, three bounded revisions with digests `8443f5c0…`, `6f57fc19…`, `0f1482db…`; lineage written to gitignored `artifacts/v31_rsi/lineage.json`. CTest 3/3 passed. No model weights, no hidden-test feedback to the proposer, no self-promotion.

## E-13 · 2026-12-11T16:40–16:50Z · V31-019/020/021 documentation and final gates

Commands: write `docs/v31/{FINAL_GATES.md,RELEASE.md}`; update `docs/v31/STATUS.md` and `README.md`; run the four repository gates, CTest, three Python validators and `git diff --check`. Exit: 0 for every gate; `git diff --check` exit 0 with only an LF→CRLF notice for `index.html`.
Result: `FINAL_GATES.md` records DOC_CONSISTENCY_PASS (v16.0.2), VERSION_MANIFEST_PASS, SECRET_SCAN_PASS (761 files), OPENAPI_PASS (47 paths), CTest `100% tests passed out of 23` with 3 browser tests Skipped, `SKILLS_REGISTRY_PASS`, `RESEARCH_LEDGER_PASS`, `RSI_HARNESS_PASS`, APK build and AVD proof screenshots. `RELEASE.md` lists the owner-only consent, release, signing, physical-QA, B-007, Termux and transport decisions. No push, tag, release or cloud deploy was performed.
