# HCSUDA V9 Failures & Regressions Log

## V12-F-006 — Android emulator inference chain (multiple environment/source defects)

- **Observation:** first APK builds installed but failed in the x86_64 emulator with, in order: `UnsatisfiedLinkError libonnxruntime4j_jni.so not found`, backslash asset names (`models\model_int8.onnx`), `resources.arsc` compressed (install error `-124`), `ORT_INVALID_ARGUMENT - ONNX format model is not supported in this build`, `Supplied array has a zero dimension`, a native `SIGFPE` from a zero-dimension initializer, a `Range_2706` shape mismatch on second generation, and empty decoded text.
- **Environment:** local AVD `hcsuda_rc4`, API 35 x86_64 with WHPX, 2026-12-04.
- **Expected:** install, load model, generate text, RSI loop and self-test on-device.
- **Actual / root causes:** native libs were skipped because `Copy-Item -LiteralPath` does not expand `*.so`; aapt2 emitted backslash ZIP entries on Windows; the post-processing recompressed `resources.arsc`; `onnxruntime-mobile` is a reduced build without ONNX-format support; ORT Java rejects zero-length tensor dimensions; ORT memory-pattern buffer reuse broke the second run; `BpeTokenizer.decode` looked up an `Integer` map with a `Long` key.
- **Classification:** mixed `SOURCE_REGRESSION` and `ENVIRONMENT` (toolchain behaviour), resolved one at a time with re-runs, not guessed.
- **Fixes:** wildcard copy for `.so`, a `scripts/fix_apk_zip.py` normalization step that forces `resources.arsc`/`lib/*` to `ZIP_STORED` before zipalign, full `onnxruntime-android` AAR (MIT), initial KV cache of length 1 with zeros and `setMemoryPatternOptimization(false)`, and the correct `Integer` key in the tokenizer.
- **Regression proof:** `docs/v12/ANDROID_EMULATOR_EVIDENCE.md` — chat answer, RSI checkpoint, `SELFTEST_PASS`, screenshot; final `APK_BUILD_PASS ... sha256=4e8b6f49915632c9...`; `apksigner verify` v2/v3.

## V12-F-005 — unit assertion assumed a locally installed adapter binary

- **Command / observation:** CI run `47309787413`, jobs `Windows x64 (windows-tests)`, `Windows x64 CPU-only tests` and `Linux portable CPU-only gate`, `Test` step: `FAIL rest_v11_inference_contract_is_truthful` (e.g. 218 passed, 27 skipped, 1 failed).
- **Environment:** `main` @ `f3b454d`, hosted runners without the local `D:/HCSScratch` adapter binaries, 2026-12-04.
- **Expected:** the REST contract test verifies the shape of `resolved` regardless of which backends are installed.
- **Actual:** the assertion required `kind:"executable"`; a clean runner resolves every adapter to `kind:"none"`, so the assertion failed although the contract was correct.
- **Classification:** `TEST_ORACLE_DEFECT` (environment-dependent assertion).
- **Root cause:** the test was written against the reference machine where pinned binaries exist.
- **Fix:** assert the `resolved.kind` field is present instead of a particular kind; rebuilt `hcs_tests` -> 248 passed, 3 skipped, 0 failed (251 selected).
- **Regression proof:** local rebuild -> 248 passed, 3 skipped, 0 failed (251 selected); hosted CI run `47310499952` completed `success` (9/9 jobs).

## V12-F-004 — native adapter fallback reported a path that Python omitted

- **Command / observation:** CI run `47309029818`, job `Windows x64 (windows-tests)` / `Test native tool interfaces`, `python tests/api/test_rest_framing.py` failed on `resolved` for `llama-mtmd`.
- **Environment:** `main` @ `0dc8803`, windows-2022 hosted runner without `D:/HCSScratch` binaries, 2026-12-04.
- **Expected:** native REST and Python catalogs report the same resolution kind/path/availability for every adapter.
- **Actual:** C++ returned `kind:"executable", path:"D:/HCSScratch/..." , available:false` for a missing pinned path, while Python skipped the missing path and returned `kind:"none"`; the local reference machine had the path present, so the divergence only appeared on a clean runner.
- **Classification:** `SOURCE_REGRESSION` (environment-dependent fallback mismatch).
- **Root cause:** `resolveAdapter` returned configured default paths unconditionally; Python only accepts a pinned path when `is_file()` succeeds.
- **Fix:** the native fallback now requires `adapterFileExists(defaultPath)` before returning it. Rebuilt `hcsbridge-rest`/`hcs_tests`; CTest 2/2 and `PYTHON_NATIVE_ADAPTER_CONTRACT_AGREE_PASS scenarios=2 adapters=7` re-run green locally. A hosted run without pinned binaries is required to confirm the original failing environment.
- **Regression proof:** local rebuild plus CTest 2/2 and `PYTHON_NATIVE_ADAPTER_CONTRACT_AGREE_PASS scenarios=2 adapters=7`; hosted CI run `47310499952` completed `success` (9/9 jobs) on runners without the pinned binaries.

## V12-F-003 — CI secret scan rejected a synthetic credential fixture

- **Command / observation:** GitHub Actions CI run `47308631197`, job `Repository contract gates` / step `Scan tracked files` failed on `2c40d80`; locally `python -B scripts/check-secrets.ps1` had passed before the fixture was staged.
- **Environment:** `main` @ `2c40d80`, windows-2022 hosted runner, 2026-12-04.
- **Expected:** the secret scanner rejects real credentials; synthetic redaction-test fixtures must not look like active tokens outside excluded directories.
- **Actual:** `scripts/hcs_rsi2.py` self-test fixture contained `ghp_abcdefghijklmnopqrstuvwxyz`, which matches the scanner's `ghp_[A-Za-z0-9]{20,}` pattern. No real credential was present.
- **Classification:** `TEST_ORACLE_DEFECT` (fixture/scan-policy mismatch), not a product or pipeline compromise.
- **Root cause:** the V11 redaction fixture used a GitHub-token-shaped string in a tracked script; `docs/` and `tests/` are excluded from the scan but `scripts/` is not.
- **Fix:** use `hf_abcdefghijklmnopqrstuvwxyz`, which the redaction regex still masks while the CI scan pattern does not match.
- **Regression proof:** local self-test/scan above; hosted CI run `47310499952` completed `success` (9/9 jobs).

## V9-F-001 — V9 control-document count and gate drift

- **Command / observation:** `git diff --check`, `git status --short --branch`, `ctest --preset windows-tests --output-on-failure`, `hcs_tests.exe`.
- **Environment:** `feat/v9-hardening` @ `d4aae3e`, Windows 11 x64 / Radeon 680M, 2026-12-01.
- **Expected:** `docs/v9/RELEASE_GATES.md`, `docs/v9/MASTERPLAN.md`, `docs/v9/STATUS.md`, `docs/v9/CLAIMS_LEDGER.md`, README and test matrix agree with the current verified test count and gate coverage.
- **Actual:** gates still reported `226/228` and `225/227` while the source/test state was `227 passed, 2 skipped, 0 failed (229 selected)`; G11–G13 were absent; `git diff --check` flagged trailing whitespace in the promoted `AGENTS.md`.
- **Classification:** `SOURCE_REGRESSION` (documentation source drift).
- **Root cause:** the prior work item added a test and promoted the contract without reconciling all derived status documents.
- **Fix:** `V9-028` reconciled counts, phase/gate status, evidence index, claims ledger, checkpoint fields and markdown line breaks.
- **Regression proof:** `git diff --check` clean; re-run `ctest --preset windows-tests` and `windows-validation` with commit-linked logs in `artifacts/v9/d4aae3e/tests/`; status checkpoint in `docs/v9/STATUS.md`.

## V9-F-002 — cropped 390px UI capture misread as responsive overflow

- **Command / observation:** `powershell -File tests/ui/capture_ui.ps1 -ServerExe build/windows-tests/RelWithDebInfo/hcsbridge-rest.exe -Viewport 390,844 -SaveTo artifacts/v9/d4aae3e/screenshots/studio-390x844.png`; manual visual review of the PNG.
- **Environment:** `d4aae3e`, headless Chrome, Windows 11 x64, 2026-12-01.
- **Expected:** an honest, uncropped layout verdict at the requested viewport.
- **Actual:** the PNG is 390px wide, but a headless Chrome probe reported `innerWidth=500`; the image was a crop of a 500px layout, so the apparent overflow was a measurement artifact. At a real 500px viewport the layout reflows cleanly.
- **Classification:** `TEST_ORACLE_DEFECT` (capture tool cannot emulate widths below Chrome's 500px minimum), not a UI reflow defect.
- **Root cause:** `--window-size=390,844` sets the screenshot size, not the layout viewport below 500px; the initial conclusion was drawn from a cropped image.
- **Fix:** V9-030 added a narrow-width CSS rule (verified at 500px) and changed `tests/ui/capture_ui.ps1` to reject widths below 500 with an actionable error; widths below 500 remain `unverified`, not `failed`.
- **Regression proof:** `-Viewport 390,844` now exits 1 with the minimum-width explanation; `ctest --preset windows-tests` 2/2; 500px screenshot and metadata in `artifacts/v9/d4aae3e/screenshots/`.

## V9-F-003 — a11y regression check asserted an incomplete CSS string

- **Command / observation:** first `ctest --preset windows-tests` after adding `hcs_ui_a11y` → 2/3 targets; `FAIL: visible focus rule`.
- **Environment:** `d4aae3e` + V9-031/032 working tree, Windows 11 x64, 2026-12-01.
- **Expected:** the check should assert the exact served focus rule; no product defect was implied.
- **Actual:** the assertion looked for `:focus { outline:2px solid var(--accent) }` while the CSS contains `:focus { outline:2px solid var(--accent); outline-offset:2px; }`.
- **Classification:** `TEST_ORACLE_DEFECT` (over-specific assertion in the new checker).
- **Root cause:** the assertion was written from memory rather than the served HTML text.
- **Fix:** use the exact served CSS string in `tests/ui/check_a11y.ps1`.
- **Regression proof:** `ctest --preset windows-tests` and `windows-validation` → 3/3; direct checker run → `PASS: served Studio a11y contract (19 checks)`.

## V9-F-004 — translator silently ignored unsupported source outside the kernel

- **Command / observation:** new fixture `translate_rejects_unsupported_source_outside_kernel` with a valid `__global__` kernel plus a dead `__device__` helper or `template <typename T>` helper.
- **Environment:** `d4aae3e` working tree, Windows 11 x64 / Linux WSL, 2026-12-01.
- **Expected:** `HCS_E_TRANSLATION_UNSUPPORTED` and empty HCSIR; a positive control without helpers must return `HCS_SUCCESS`.
- **Actual (red first):** positive control passed but both helper cases returned `HCS_SUCCESS`, silently dropping unsupported source — a contract §6.2 violation.
- **Classification:** `SOURCE_REGRESSION` (translation fail-closed gap).
- **Root cause:** `translate()` only blocked unsupported tokens inside the parsed kernel body and never inspected the rest of the source.
- **Fix:** scan comment-stripped, whitespace-normalized source for `__device__`, `template<` and `__constant__` before kernel parsing; reject with `HCS_E_TRANSLATION_UNSUPPORTED`.
- **Regression proof:** fixture now PASS; all six profiles rebuilt and green (Windows 3/3 CTest, Linux 1/1), unit counts 228/230 (CPU-only 197/225, Linux 199/225).

## V9-F-005 — optional HTTP SDK check used obsolete MCP API

- **Command / observation:** `python tests/api/test_rest_framing.py <hcsbridge-rest.exe> --with-sdk` → `ImportError: cannot import name 'Client' from 'mcp'` with installed SDK 1.27.2.
- **Environment:** Windows 11 x64, Python 3.14, `mcp` 1.27.2, `anyio` 4.14.2, `d4aae3e` working tree, 2026-12-01.
- **Expected:** an explicit, honest result for the optional experimental local-HTTP MCP SDK check.
- **Actual:** the script assumed a pre-1.x `mcp.Client` API; after switching to `ClientSession`/`streamable_http_client`, the public SDK still could not negotiate the custom `2026-07-28` header protocol and the check raised an `ExceptionGroup`.
- **Classification:** `TEST_ORACLE_DEFECT` with an upstream-protocol mismatch on an experimental transport.
- **Root cause:** the optional check was written against a different SDK API and protocol negotiation model than the pinned SDK provides.
- **Fix:** version-aware client selection plus `mcp_http_sdk_optional()` that reports `MCP_HTTP_SDK_SKIP` instead of crashing; documented as unverified in `G8` and `EVIDENCE_INDEX.md`. Stdio SDK conformance remains PASS.
- **Regression proof:** `OPENAPI_PASS`, REST framing/stdio/SDK PASS, HTTP SDK `SKIP` with exit 0; evidence in `artifacts/v9/d4aae3e/api/api-conformance.md`.

## V9-F-006 — soak harness doubled the tests directory in the script path

- **Command / observation:** first run of `tests/reliability/soak_local_apis.ps1` → Python error `can't open file 'D:\HCSUDA\tests\tests\mcp\test_stdio.py'`.
- **Environment:** Windows 11 x64, `d4aae3e` working tree, 2026-12-01.
- **Expected:** the harness should locate the repository-root `tests/mcp/test_stdio.py`.
- **Actual:** `$repo` was set to the parent of `$PSScriptRoot` (`tests/`), then joined with `tests/mcp/...` again.
- **Classification:** `TEST_ORACLE_DEFECT` (path construction in the new harness), detected at 2 iterations before the full run.
- **Fix:** derive the repository root by taking the parent twice from `$PSScriptRoot`.
- **Regression proof:** bounded 20-cycle run exit 0; evidence JSON contains 20 REST and 10 MCP samples, all requests 200, plateau 0% growth.

## V9-F-007 — cancel check raced a single fast job

- **Command / observation:** first `tests/reliability/check_cancel_timeout.py` run → `409 job_terminal` instead of `202 cancellation_requested`.
- **Environment:** Windows 11 x64, `d4aae3e` working tree, 2026-12-01.
- **Expected:** a queued/running job can be cancelled with 202 and reaches state `cancelled`.
- **Actual:** the single target job completed before the DELETE arrived; 409 was correct server behaviour but did not exercise cancellation.
- **Classification:** `TEST_ORACLE_DEFECT` (non-deterministic fixture timing), not a server defect.
- **Fix:** queue eight bounded 62,400-byte jobs before the target so it is demonstrably queued; assert the 62,400-byte source stays below the 64 KiB service cap.
- **Regression proof:** final run → `cancel_status=202`, `final_state=cancelled`, `observed_states=['cancelled']`, MCP stdio exit 0, 0 orphan processes; evidence in `artifacts/v9/d4aae3e/reliability/cancel-timeout.json`.

## V9-F-008 — toy model weights tracked despite ignore rules

- **Command / observation:** `python scripts/check_supply_chain.py` → exit 1 listing `models/trained/hcsuda-dense-scratch-q8.bin` and `models/trained/hcsuda-moe-scratch-q8.bin` in `git ls-files`.
- **Environment:** `d4aae3e` working tree, 2026-12-01, Windows 11 x64.
- **Expected:** no model weights or large binaries in Git; `.gitignore` already declares `/models/` and `*.bin`.
- **Actual:** two small toy checkpoints (496,160 and 430,206 bytes) were committed in earlier releases and remained tracked.
- **Classification:** `SOURCE_REGRESSION` (repository hygiene / supply-chain policy).
- **Root cause:** files were committed before the ignore rule and never untracked.
- **Fix:** added `scripts/check_supply_chain.py` as a repeatable gate and used `git rm --cached` to untrack the two files; local copies were verified to still exist. The change is staged, not committed.
- **Regression proof:** supply-chain gate now exits 0 with only `webgpu-demo/kernel.wasm` tracked; secret scan and artifact gate still PASS; evidence in `artifacts/v9/d4aae3e/supply/supply-chain.md`.

## V9-F-009 — wheel smoke used stale source/target paths

- **Command / observation:** first isolated install imported `...\AppData\Roaming\Python\Python314\site-packages\hcsuda\__init__.py` instead of the `--target` directory, and the rebuilt wheel still carried the old marketing description.
- **Environment:** Windows 11 x64, Python 3.14 / pip 26.2.2, clean staged-index export at `C:\Users\hcsme\AppData\Local\Temp\kilo\hcsuda-clean-v9`, 2026-12-01.
- **Expected:** import from the isolated target only, and METADATA matching the corrected `pyproject.toml`.
- **Actual:** the wheel/target paths were created in the main repo instead of the export, and `git checkout-index` without `-f` refused to overwrite existing files in the export.
- **Classification:** `TEST_ORACLE_DEFECT` (harness path and stale-export handling), not a wheel defect.
- **Fix:** rebuild/install with explicit absolute paths inside the export, use `git checkout-index -f` for the two changed Python docs, and assert both `hcsuda.__file__` and the METADATA `Summary` line.
- **Regression proof:** final smoke `WHEEL_SMOKE_PASS`, `DESC_OK`, import from `wheel-install5`, METADATA begins `HCSUDA pure-Python fallback`; evidence in `artifacts/v9/d4aae3e/python/wheel-smoke.md`.

## V9-F-010 — doc-consistency gate hard-coded the old CTest target count

- **Command / observation:** `scripts/check-doc-consistency.ps1` → exit 1 `current test count not found in TEST_MATRIX` although the matrix held `3/3 CTest targets passed; 230/233 HCS tests passed`.
- **Environment:** `d4aae3e` working tree, Windows 11 x64, 2026-12-01.
- **Expected:** the gate should read the current count regardless of how many CTest targets exist.
- **Actual:** the regex required exactly `2/2 CTest targets`, which became stale when `hcs_ui_a11y` was added in `V9-032`.
- **Classification:** `TEST_ORACLE_DEFECT` (over-specific gate regex).
- **Fix:** accept `\d+/\d+ CTest targets` and reconcile current-state release documents to `v9.0.0-rc.1` / `230/233`; historical rows were labelled, not rewritten.
- **Regression proof:** `DOC_CONSISTENCY_PASS version=9.0.0-rc.1 tag=v9.0.0-rc.1 tests=230/233`, `DOC_GATE_REGRESSION_PASS`, `VERSION_MANIFEST_PASS`, supply gate `failures: []`; evidence in `artifacts/v9/d4aae3e/docs/doc-consistency.md`.

## V9-F-011 — README benchmark table used stale V8 values and inverted speedup label

- **Command / observation:** `python scripts/generate_v9_bench_table.py` produced eight rows that differed from the README table, which still cited V8 baselines and labelled `CPU/Vulkan` as `Vulkan/CPU`.
- **Environment:** `d4aae3e` working tree, Windows 11 x64, 2026-12-01.
- **Expected:** README numbers must be regenerated from the V9 raw JSON and the timing/labels must match the generator.
- **Actual:** e.g. `vecadd_f32` README `0.2825 ms / 3.63x` versus generated `0.2895 ms / 3.53x`, and the speedup column heading implied the inverse ratio.
- **Classification:** `SOURCE_REGRESSION` (documentation/benchmark drift).
- **Fix:** README table replaced with exact generator output from the V9 baselines; generator heading changed to `Speedup (CPU / Vulkan)`; raw links changed from V8 to V9; `scripts/check_bench_table.py` added as a repeatable drift gate.
- **Regression proof:** `BENCH_TABLE_PASS rows=8`, `DOC_CONSISTENCY_PASS`; generated table stored at `artifacts/v9/d4aae3e/benchmarks/generated-table.md`.

## V9-F-013 — `device_loss_allows_clean_recreation_and_reinit` failed on CPU-only builds

- **Command / observation:** `ctest --preset windows-cpu-only --output-on-failure` and `ctest --preset linux-cpu --output-on-failure` failed `device_loss_allows_clean_recreation_and_reinit` at `tests/unit/test_flows.cpp:460` (`fresh.open(HCS_BACKEND_CPU)`).
- **Environment:** `windows-cpu-only` (MSVC 19.44) & `linux-cpu` (GCC 15.2.0 in Ubuntu WSL), `feat/v9-hardening` after `V9-058`, 2026-12-01.
- **Expected:** fall back to `HCS_BACKEND_CPU` cleanly when Vulkan is absent.
- **Actual:** `fresh.open(HCS_BACKEND_VULKAN)` called `hcsInit(nullptr)` and returned `false` without calling `hcsShutdown()`, so the subsequent `fresh.open(HCS_BACKEND_CPU)` hit `HCS_E_ALREADY_INITIALIZED`.
- **Classification:** `TEST_ORACLE_DEFECT` (test harness `DeviceSession` lifecycle in the new test).
- **Fix:** call `fresh.close()` before `fresh.open(HCS_BACKEND_CPU)` when `fresh.open(HCS_BACKEND_VULKAN)` returns `false`.
- **Regression proof:** all 5 Windows presets (`7/7` CTest, `204/233` CPU-only, `235/238` Vulkan/validation/release/analyze) and `linux-cpu` (`2/2` CTest, `207/233`) now pass with zero warnings.

## V9-F-012 — HCSIR fixture used a non-existent assertion macro

- **Command / observation:** first `cmake --build --preset windows-tests` after adding `ir_negative_diagnostics_carry_source_lines` → `error C3861: 'CHECK_EQ_MSG': identifier not found`.
- **Environment:** `d4aae3e` working tree, MSVC 19.44, 2026-12-01.
- **Expected:** the new fixture should compile and report real assertion failures only.
- **Actual:** `test_framework.h` provides `CHECK_MSG`, not `CHECK_EQ_MSG`.
- **Classification:** `TEST_ORACLE_DEFECT` (wrong macro name in the new fixture).
- **Fix:** use `CHECK_MSG(compile(...) == expected, case_name)`.
- **Regression proof:** fixture PASS; all six profiles green (`231/234` Windows, `200/229` CPU-only, `203/229` Linux); no source change was required.

## V9.5-F-001 — failed model process received a benchmark score

- **Observation:** the inherited local draft and `artifacts/v9.5/benchmarks/v95-usecase-benchmarks.json` report the 4B teacher as `ok: true`, with seven failed keyword tasks. Its seven captured outputs contain backend startup errors. The first reports a failed 1,012,924,416-byte Vulkan KV-cache allocation.
- **Environment:** Windows 11 x64, Radeon 680M, `feat/v9.5` at `39f4627`, local llama.cpp build.
- **Expected:** failed or empty completions receive no aggregate score. The report retains exit codes and diagnostics and exits nonzero when a required run fails.
- **Classification:** `TEST_ORACLE_DEFECT`. The draft discarded process status when grading and scored combined stdout and stderr. The original allocation error is an observed resource limit for that run.
- **Fix and regression proof:** `python -B tests/inference/test_v95_benchmark_runner.py` exercises failure, timeout, empty output, stdout-only scoring, and missing compute rows. The rerun requests zero GPU layers for all three models.

## V9.5-F-002 — synthetic splits share prompt variants

- **Observation:** read-only comparison of the current local JSONL files on `feat/v9.5` after stripping the leading bracketed variant tag and case-folding the user message found 6 shared prompts between train and validation, 7 between train and test, and 2 between validation and test. The files contain 94, 15, and 15 records, respectively.
- **Expected:** each prompt family belongs to one split. The model provenance identifies the exact training data.
- **Classification:** `TEST_ORACLE_DEFECT`. The current generator shuffles records independently within each domain. The local JSONL files postdate the existing exported model, leaving its actual training corpus unverified.
- **Fix:** `split_disjoint()` now assigns whole prompt families (leading bracketed variant tag stripped, whitespace collapsed, case-folded) to a single split; identity prompts carry the context inline instead of as a strippable `[context]` tag so held-out identity examples remain possible. `main()` writes `split-manifest.json` with per-file SHA-256 fingerprints and fails closed (`return 1`) if any family is shared.
- **Regression proof:** `python -B tests/inference/test_shwty_dataset_split.py` -> 4 passed (family disjointness across four seeds, exact-once placement, domain coverage, written-file fingerprints match the manifest). Regenerated corpus: `shared_families = {train_val: 0, train_test: 0, val_test: 0}`, 124 records -> 94/15/15; two independent runs produced identical bytes (`train.jsonl` SHA-256 `eea0e8ad0c3b4378cec92d6966ee34918571658cf4892ea6dcbdbad169005bf7`). Evidence in `artifacts/v9.5/dataset/`.
- **Status:** generator defect resolved. The exported `shwty-mobile-agent` adapter still predates these splits, so its training corpus stays unverified until the retrain work item records a fresh, fingerprinted run; the benchmark is labelled a keyword smoke test until then.

## V9.5-F-003 — memory-constrained allocator abort left a stale success report

- **Command / observation:** `D:\HCSModels\train\venv\Scripts\python.exe -B scripts/train_shwty_lora.py --task agent …` and `… -B scripts/hcs_lora_merge.py` both exited `-1073740791` (`0xC0000409`) with `memory allocation of 8716288 bytes failed` while a float32 `Qwen2.5-0.5B-Instruct` model was loading. The failed agent run left the previous `shwty-agent-train.json` (`ok: true`, 48 examples, no `provenance`) in place.
- **Environment:** Windows 11 x64, 20 GB RAM host (`TotalVisibleMemorySize` 20,262 MB; free commit 7,242 MB during the failure), `feat/v9.5` @ `683dbfc`, 2026-12-01.
- **Expected:** a completed run is the only thing that writes a success report, and every report identifies its training data.
- **Actual:** the allocator abort was non-deterministic — the identical prompter run and an agent retry both succeeded — but because the old report was never removed, a crashed run could be mistaken for a fresh success. The merge aborted twice at the same point (87% of the first base-model load).
- **Classification:** `RESOURCE_LIMIT` (host memory pressure → Rust allocator abort) plus `TEST_ORACLE_DEFECT` (stale artifact read as success).
- **Fix:** `train_shwty_lora.py` and `hcs_lora_merge.py` delete any pre-existing report at start so only a completed run writes one, and embed a `provenance` block (split/adapter/GGUF SHA-256s). `hcs_lora_merge.py` now writes the three candidate adapters to disk and frees them (`del candidates; gc.collect()`) before loading the base model, and releases each evaluation model (`del pm, base; gc.collect()`), lowering peak memory.
- **Regression proof:** agent retrain `artifacts/v9.5/train/retrain-agent-retry.log` (`agent_retry_exit=0`, 70 examples, `provenance.sha256_train.jsonl = eea0e8ad…`); merge `artifacts/v9.5/train/merge-f002-retry2.log` (`merge_exit=0`, winner `slerp`, `merged_gguf_sha256 = b67fdd02…`). The first (unfixed) merge aborts at 87% are kept in `merge-f002.log` / `merge-f002-retry.log`.

## V9.5-F-004 — RSI endpoint reported an unconditional promotion and the Auto-RSI toggle was inert

- **Observation:** `POST /api/v1/rsi/cycle` returned `"promoted":true,"jev_score":0.94` for every successful run regardless of the measured loss, and `auto_rsi_after_task` was read and written by the Studio UI but never consumed by `/api/v1/agent/stream`, so the "Auto-RSI Loop after Task" toggle had no effect.
- **Environment:** `feat/v9.5` @ `683dbfc`, Windows 11 x64, 2026-12-01.
- **Expected:** promotion reflects a measured validation-loss improvement, and an enabled toggle changes observable agent behaviour (contract §0.1 rule 1 evidence-before-claims, rule 14 no dead controls).
- **Classification:** `SOURCE_REGRESSION` (misleading API claim plus dead UI control).
- **Fix:** `/api/v1/rsi/cycle` derives `promoted` from `final_loss < initial_loss`, returns `initial_loss`/`final_loss`/`loss_gain` and `scope: bounded_synthetic_qlora_cycle`, and no longer fabricates `jev_score`; `/api/v1/agent/stream` loads the settings and emits an `event: rsi` carrying the real bounded-cycle result (`enabled`, `cycle_ok`, `promoted`, losses) or `"enabled":false` when off.
- **Regression proof:** `tests/unit/test_rest.cpp` — `rest_sd_turbo_vlm_sort_and_rsi_contract` (asserts scope/losses and absence of `jev_score`) and `rest_auto_rsi_toggle_drives_agent_stream` (off → `enabled:false`; after `POST /api/v1/settings {"auto_rsi_after_task":true}` → `enabled:true`, `cycle_ok:true`); `hcs_tests.exe` 243 passed, 3 skipped, 0 failed (246 selected); `ctest --preset windows-tests` 7/7 including `hcs_ui_e2e`.

## V9.5-F-005 — UI route-sweep evidence hard-coded a stale commit

- **Observation:** `tests/ui/check_routes.py` wrote `"commit": "ba2d9b9"` into `route-sweep.json` no matter which revision it actually ran on. A sweep executed at `23f52f3` still produced a `ba2d9b9` evidence file.
- **Environment:** `feat/v9.5` @ `23f52f3`, Windows 11 x64, headless Chrome, 2026-12-02.
- **Expected:** commit-linked evidence identifies the revision under test (`AGENTS.md` §3.5, §0.1 rule 1).
- **Classification:** `SOURCE_REGRESSION` (incorrect evidence metadata).
- **Fix:** the sweep now derives the commit from `git rev-parse HEAD` (falling back to `"unknown"`).
- **Regression proof:** the regenerated `artifacts/v9.5/screenshots/route-sweep.json` records `commit 23f52f3993e1…`, equal to `git rev-parse HEAD` at run time; `{"failed": [], "result": "PASS", "tabs": 9}`.

## V9.5-F-006 — E2E SSE wait timed out under a loaded sweep

- **Observation:** the first full `windows-validation` sweep ran `hcs_ui_e2e` → `RuntimeError: Timed out waiting for: agent sse output` (8 s wait). Re-running the same target immediately passed 2/2, and the full preset ctest then passed 7/7.
- **Environment:** `feat/v9.5` @ `d4d6a8c`, Windows 11 x64, Debug `windows-validation`, browser E2E during a 7-target sweep, 2026-12-02.
- **Expected:** a deterministic pass; the SSE assertion itself was correct (it waits for the `SHWTY Mobile` reply text).
- **Classification:** `FLAKY_INFRA` (the 8 s UI wait is too tight for a Debug build under the full sweep), not a product regression.
- **Fix:** `tests/ui/check_e2e_workflows.py` `wait_until` default timeout raised `8.0 → 20.0`.
- **Regression proof:** `ctest --preset windows-validation` → `100% tests passed out of 7`; unchanged assertions, only the wait budget increased.

## V9.5-F-007 — `--upscale` reported success while skipping the upscaler

- **Observation:** `hcsinfer image --model sd_turbo-f16-q8_0.gguf --init-img sdturbo.png --upscale D:\HCSModels\upscale\real_esrgan_x4.onnx --output sdturbo-4x.png` exited `0` and saved a file, but the output was `512x512` — identical to the input. The child `sd-cli.exe` logged `unknown format … real_esrgan_x4.onnx` and `new_upscaler_ctx failed`, then skipped the upscale.
- **Environment:** Windows 11 x64, Radeon 680M (Vulkan), `feat/v9.5`, pinned `D:\HCSScratch\bin-sd-vk\sd-cli.exe`, 2026-12-02.
- **Expected:** an explicitly requested `--upscale` either enlarges the image or fails (contract §0.1 rule 17, fail closed).
- **Classification:** `UPSTREAM_BREAKAGE` (the pinned `sd-cli.exe` cannot load this ONNX upscaler) plus `SOURCE_REGRESSION` (HCSUDA reported success for an unperformed step).
- **Fix:** `tools/hcsinfer/main.cpp` verifies the saved output is larger than the base image whenever `--upscale` is set, and exits `1` with the measured dimensions otherwise.
- **Regression proof:** re-running the same broken ONNX now exits `1` with `error: --upscale was requested but the output is 512x512, not larger than 512x512`; the non-upscale SD-Turbo run still exits `0` producing a real `512x512` PNG (`artifacts/v9.5/pipeline/`).
- **Scope note:** this records that the "Real-ESRGAN 4x" stage in `docs/v9.5/MASTERPLAN.md` is **not functional** with the currently pinned `sd-cli.exe`; the flag is now fail-closed instead of silently ignored.

## V9.5-F-008 — UI wrappers aborted instead of skipping on hosted CI

- **Observation:** the first `main` CI run on `2525245` (run `46832851207`) failed `hcs_ui_keyboard`, `hcs_ui_routes` and `hcs_ui_e2e` in ~0.3–1.1 s with `NativeCommandError` at the `& python -c 'import websocket' 2>$null` probe. The hosted runner has no `websocket-client`, and under `$ErrorActionPreference = 'Stop'` the native command's stderr raised a terminating `RemoteException`, so the `exit 0` SKIP branch was never reached.
- **Environment:** GitHub-hosted `windows-latest`, `ctest --preset windows-tests`, 2026-12-02.
- **Expected:** a missing optional dependency (browser, `websocket-client`) makes the target report `SKIP` and exit `0` (the wrappers were written for exactly this).
- **Classification:** `SOURCE_REGRESSION` (test-harness defect, latent until the V9.5 tree first met CI).
- **Fix:** all three wrappers (`check_keyboard.ps1`, `check_routes.ps1`, `check_e2e_workflows.ps1`) run the probe with `$ErrorActionPreference = 'SilentlyContinue'` and restore it afterwards.
- **Regression proof:** the failing condition simulated locally (`NO-THROW probe=1`, no exception) so the SKIP branch is reachable; with `websocket-client` present the checks still run (`{"distinct_focusable": 38, "failures": [], "result": "PASS"}`) and `ctest --preset windows-tests` is 7/7.

## V9.5-F-009 — live-route TTS probe timed out on a cold cache

- **Observation:** `python tests/api/test_rest_framing.py …` raised `TimeoutError: timed out` at the `POST /api/v1/studio/tts` probe (30 s socket timeout). An immediate re-run passed with `OPENAPI_LIVE_ROUTES_PASS covered=33/33`.
- **Environment:** `feat/v9.5-mobile-vision` working tree, Windows 11 x64, 2026-12-02.
- **Expected:** the contract probe tolerates the first (cold) neural-TTS model load.
- **Classification:** `FLAKY_INFRA` (per-request timeout too tight for the first ONNX TTS run), not a router defect.
- **Fix:** that probe's socket timeout raised `30 → 90` seconds; the router is unchanged.
- **Regression proof:** re-run of the same script → `REST_HTTP_FRAMING_PASS`, `OPENAPI_LIVE_ROUTES_PASS covered=33/33`.
