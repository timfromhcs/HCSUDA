# HCSUDA V9 Evidence Index

Commit-linked evidence uses `artifacts/v9/<commit>/...` per `AGENTS.md` §3.5.
Statuses distinguish `verified`, `smoke-tested`, `demo/synthetic`, and `externally blocked`.

The [V9.5 benchmark checkpoint](STATUS.md#checkpoint-v95009--benchmark-runner-verification) indexes the local device inventory, CPU/Vulkan compute report, CPU model smoke results, and Windows test log under `artifacts/v9.5/39f4627/`.

The [V9.5-009b split-fix checkpoint](STATUS.md#checkpoint-v95009b--prompt-family-disjoint-splits-v95-f-002-resolved) indexes the prompt-family-disjoint split manifest and determinism evidence under `artifacts/v9.5/dataset/`.

The [V9.5-009c checkpoint](STATUS.md#checkpoint-v95009c--fingerprinted-retrain-slerp-merge-and-held-out-use-case-metrics) indexes the fingerprinted retrain/merge provenance and the held-out use-case benchmark under `artifacts/v9.5/train/` and `artifacts/v9.5/benchmarks/holdout-usecase-v3.json`.

| Artifact | Path | Commit / Date | Status |
|---|---|---|---|
| Kernel contract manifests (25/25) | `tests/fixtures/kernels/*.manifest.json` | `34f13ac`+ / 2026-12-01 | Verified machine-readable JSON for all 25 built-in kernels; `kernel_manifests_match_registry` ties id/dtype (`f32`/`u32`)/local size/CPU+Vulkan test IDs to `hcsEnumerateKernels` (`V9-060`) |
| Prompt-family-disjoint SHWTY splits | `artifacts/v9.5/dataset/split-manifest.json`, `artifacts/v9.5/dataset/dataset-regeneration.md`, `tests/inference/test_shwty_dataset_split.py` | `683dbfc`+ / 2026-12-01 | Verified: 124 records -> 94/15/15 with `shared_families` all zero, byte-stable SHA-256 fingerprints, 4 regression tests; `V9.5-F-002` resolved (`V9.5-009b`) |
| Fingerprinted LoRA retrain + SLERP merge | `artifacts/v9.5/train/{shwty-agent-train,shwty-prompter-train,merge-comparison}.json` | `683dbfc`+ / 2026-12-01 | Verified: both adapters retrained on the disjoint splits (`provenance.sha256_train.jsonl = eea0e8ad…`); SLERP won (`val_loss 1.42079`); merged GGUF Q8_0 `merged_gguf_sha256 = b67fdd02…` (`V9.5-009c`) |
| Held-out use-case benchmark | `artifacts/v9.5/benchmarks/holdout-usecase-v3.json`, `scripts/run_v95_holdout.py`, `scripts/v95_holdout_metrics.py` | `683dbfc`+ / 2026-12-01 | Verified raw replies + aggregates for base/SHWTY/teacher on the fingerprinted `test.jsonl` (tool-call F1, JEV, EN/DE/FR identity, safety proxy, SD-Turbo score); `V9.5-009c` |
| Realistic TTS IPA helper & HF voice inventory | `scripts/hcs_tts_onnx.py`, `scripts/requirements-tts.txt`, `tests/inference/test_tts_helper.py` | `9e24434`+ / 2026-12-01 | Kokoro-82M `model_quantized.onnx` (92.4 MB, Apache-2.0) + 12 voices & Piper High DE/EN (113.9 MB each, MIT) pulled to `D:\HCSModels\tts` (outside Git); `ipa_espeak` phonemization + `hcsinfer tts` verified (`V9-061`) |
| HF compact STT & small LLM round-trip | `artifacts/v9/d4aae3e/ai/hf-voice-stt-llm.json` | `eb0d193` / 2026-12-01 | `whisper-cli.exe` (`ggml-vulkan`, Radeon 680M) built in `D:\HCSScratch\build-whisper-vk`; `ggml-base-q5_1.bin` & `ggml-small-q8_0.bin` (MIT), `SmolLM2-360M-Q8_0` & `Qwen2.5-0.5B-Q4_K_M` (Apache-2.0) pulled outside Git; Kokoro/Piper→Whisper STT round-trip + LLM verified (`V9-062`) |
| V9 Windows test log | `artifacts/v9/d4aae3e/tests/windows-tests.log` | `d4aae3e` / 2026-12-01 | Verified: 231 passed, 3 skips, 0 failed (234 selected); ctest 4/4 including `hcs_ui_a11y`; bounded-cap churn test |
| V9 Vulkan validation log | `artifacts/v9/d4aae3e/tests/windows-validation.log` | `d4aae3e` / 2026-12-01 | Verified on Radeon 680M / Vulkan 1.4.315 with `VK_LAYER_KHRONOS_validation`; 231/234, ctest 4/4, no new validation errors |
| V9 CPU-only test log | `artifacts/v9/d4aae3e/tests/windows-cpu-only.log` | `d4aae3e` / 2026-12-01 | Verified: ctest 4/4, 200 passed, 29 skips, 0 failed (229 selected), Vulkan backend OFF |
| V9 Release test log | `artifacts/v9/d4aae3e/tests/windows-release.log` | `d4aae3e` / 2026-12-01 | Verified: ctest 4/4, 231/234, 0 failures |
| V9 Analyze logs | `artifacts/v9/d4aae3e/tests/windows-analyze-configure.log`, `.../windows-analyze-build.log`, `.../windows-analyze-ctest.log` | `d4aae3e` / 2026-12-01 | Configure/build exit 0, ctest -C Debug 3/3, 231/234; C4996 warning resolved in V9-034 |
| V9 build logs (5 Windows presets) | `artifacts/v9/d4aae3e/tests/windows-{tests,validation,cpu-only,release,analyze}-build.log` | `d4aae3e` / 2026-12-01 | Configure/build exit 0, zero MSVC warnings after `V9-034` |
| V9 benchmark table regeneration | `artifacts/v9/d4aae3e/benchmarks/generated-table.md` | `d4aae3e` / 2026-12-01 | Eight rows regenerated from V9 raw JSON; README now matches exactly (`BENCH_TABLE_PASS`), stale V8 numbers removed |
| V9 keyboard traversal | `artifacts/v9/d4aae3e/accessibility/keyboard-traversal.json` | `d4aae3e` / 2026-12-01 | 40 Tab presses, 26 distinct controls, all named with solid focus outlines and in viewport; standalone CDP check, full WCAG not claimed |
| V9 route sweep & 6 tab screenshots | `artifacts/v9/d4aae3e/screenshots/route-sweep.json`, `artifacts/v9/d4aae3e/screenshots/routes/route-*-1280x800.png` | `2bc4c57`+ / 2026-12-01 | 6/6 tabs clicked via CDP (`hcs_ui_routes`), live API hydration, `aria-pressed` + visible panel verified; refreshed after `V9-059` UI heading & 12-tool MCP fixes and visually verified |
| V9 interactive E2E & 200%-zoom reflow | `artifacts/v9/d4aae3e/screenshots/e2e/e2e-workflows.json`, `.../studio-200pct-zoom-640x400.png` | `2bc4c57`+ / 2026-12-01 | 6 interactive workflows (`Refresh`, `autofit`, `image-edit`, `QLoRA`, `TTS`, CUDA positive/job/negative, 12 MCP tools, Settings save/reload/reset) + 200%-zoom reflow (`scrollWidth=640`) verified (`V9-059`) |
| C11 ABI manifest & smoke consumer | `docs/api/c-abi-manifest.json`, `tests/unit/c_abi_smoke.c`, `scripts/check_c_abi_manifest.py` | `9a5cf33`+ | Strict C11 consumer compiled and passed on Windows & Linux (`hcs_c_abi_smoke`); 39 public `hcs*` functions and `HCS_API_VERSION=1` verified (`V9-057`) |
| V9 RC handoff | `docs/v9/RELEASE_CANDIDATE_HANDOFF.md` | `d4aae3e` / 2026-12-01 | Exact baseline, verified matrix, A1–A3, reproduction commands and owner commit/PR decision; not a stable release |
| V9 doc-consistency reconciliation | `artifacts/v9/d4aae3e/docs/doc-consistency.md` | `d4aae3e` / 2026-12-01 | Gate accepts any CTest target count; current docs reconciled to `v9.0.0-rc.1` / 231/234, historical rows labelled; all gates green |
| V9 per-user installer sandbox | `artifacts/v9/d4aae3e/install/per-user-sandbox.md` | `d4aae3e` / 2026-12-01 | Install/reinstall/uninstall in TEMP sandbox, fake vault hash unchanged, sentinel preserved, `vulkan-1.dll` hash unchanged; not a clean VM (A2) |
| V9 Python wheel smoke | `artifacts/v9/d4aae3e/python/wheel-smoke.md` | `d4aae3e` / 2026-12-01 | Built and isolated-installed `hcsuda-9.0.0rc1`, version/platform/Q8_0 PASS, `native_loaded=False`, honest METADATA; no native GPU claim |
| V9 clean staged-index export | `artifacts/v9/d4aae3e/build/clean-export.md` | `d4aae3e` / 2026-12-01 | Configure/build exit 0 in temp export without toy-model binaries, ctest 3/3 at that time (current 4/4), 231/234 identical; MSB8029 path warning only |
| V9 supply-chain checks | `artifacts/v9/d4aae3e/supply/supply-chain.md` | `d4aae3e` / 2026-12-01 | Secret scan PASS, artifact digest/import scan PASS, SBOM 5 components and notices present; two tracked toy-model binaries untracked (local files kept); installer still unsigned |
| V9 model-vault path safety | `artifacts/v9/d4aae3e/security/model-vault-paths.md` | `d4aae3e` / 2026-12-01 | `..` traversal dropped on Windows and Linux; symlink variant passed on Linux, skipped on Windows filesystem; no sandbox file deleted outside test root |
| V9 cancel/timeout evidence | `artifacts/v9/d4aae3e/reliability/cancel-timeout.json` | `d4aae3e` / 2026-12-01 | 8 queued jobs + target job cancelled (202, state `cancelled`), MCP stdio exit 0, 0 orphan processes, 5s socket timeout |
| V9 local API soak | `artifacts/v9/d4aae3e/reliability/local-api-soak.json` | `d4aae3e` / 2026-12-01 | 20 REST lifecycles, 10 MCP stdio sessions, all requests 200, plateau rule passed with 0% growth |
| V9 REST/MCP conformance | `artifacts/v9/d4aae3e/api/api-conformance.md`, `tests/api/test_rest_framing.py` | `654a748`+ / 2026-12-01 | OpenAPI 22 paths (`OPENAPI_LIVE_ROUTES_PASS covered=22/22`), REST framing PASS, local header-conformant HTTP MCP client PASS, MCP stdio SDK 1.27.2 PASS; official HTTP SDK remains SKIP (`V9-064`) |
| V9 Linux CPU log | `artifacts/v9/d4aae3e/tests/linux-cpu.log` | `d4aae3e` / 2026-12-01 | Verified in Ubuntu WSL (CMake 4.2.3, GCC 15.2.0): configure/build exit 0, ctest 1/1, 203 passed, 26 skips, zero compiler warnings |
| V9 Vulkan benchmark JSON | `benchmarks/baselines/radeon680m-2026-12-01-v9.json` | `9ed4e1a` / 2026-12-01 | Verified `wall_clock_submit_and_wait`; not device-timestamp GPU time |
| V9 CPU benchmark JSON | `benchmarks/baselines/ryzen7735hs-cpu-2026-12-01-v9.json` | `9ed4e1a` / 2026-12-01 | Verified CPU baseline; separate backend record |
| V8 Vulkan benchmark JSON | `benchmarks/baselines/radeon680m-2026-12-01-v8.json` | `c08b537` / 2026-12-01 | Verified historical baseline (wall-clock submit+wait) |
| V8 CPU benchmark JSON | `benchmarks/baselines/ryzen7735hs-cpu-2026-12-01-v8.json` | `c08b537` / 2026-12-01 | Verified historical CPU baseline (AVX2/FMA) |
| Toy-model evaluation script | `scripts/eval_v8_models.py` | `1770a45` / 2026-12-01 | Demo: record-level split for toy models; no general-purpose model-quality claim |
| V8 toy eval gate JSON | `benchmarks/baselines/v8-eval-gate.json` | `c08b537` / 2026-12-01 | Demo / synthetic baseline, superseded by record-level split |
| V9 accessibility checks | `artifacts/v9/d4aae3e/accessibility/a11y-checks.md` | `d4aae3e` / 2026-12-01 | Scoped verification: served-DOM assertions, 7 contrast pairs >=4.5:1, screenshot review; not a full WCAG audit |
| V9 Studio 1440x900 after a11y fixes | `artifacts/v9/d4aae3e/screenshots/studio-1440x900-after-a11y.png` | `d4aae3e` / 2026-12-01 | Visually reviewed: no layout regression, explicit Width/Height labels |
| V9 Studio 1440x900 | `artifacts/v9/d4aae3e/screenshots/studio-1440x900.png` | `d4aae3e` / 2026-12-01 | Verified: live RC1 UI, visually reviewed, no clipping |
| V9 Studio 1280x800 | `artifacts/v9/d4aae3e/screenshots/studio-1280x800.png` | `d4aae3e` / 2026-12-01 | Verified: live RC1 UI, visually reviewed, no clipping |
| V9 Studio 500x844 (minimum emulated width) | `artifacts/v9/d4aae3e/screenshots/studio-500x844-viewport-probe.png` | `d4aae3e` / 2026-12-01 | Verified after V9-030 CSS rule: navigation wraps, tables and status badge fit |
| V9 Studio 390x844 (cropped capture) | `artifacts/v9/d4aae3e/screenshots/studio-390x844.png` | `d4aae3e` / 2026-12-01 | Test-oracle defect `V9-F-002`: Chrome layout width is 500, PNG is cropped to 390; not a UI failure, width 390 remains unverified |
| V9 Studio 390x844 after CSS change | `artifacts/v9/d4aae3e/screenshots/studio-390x844-after-fix.png` | `d4aae3e` / 2026-12-01 | Retained to show the same cropping artifact; tool now rejects widths below 500 |
| V9 screenshot metadata | `artifacts/v9/d4aae3e/screenshots/metadata.json` | `d4aae3e` / 2026-12-01 | Commit, browser, environment, per-viewport observations, Chrome 500px limit and honest status |
| Live UI capture (CTest) | produced by `tests/ui/capture_ui.ps1` into a temp directory | `d4aae3e` / 2026-12-01 | Smoke-tested: default 1280,900 capture passes after viewport parameterization; invalid viewport rejected |
| Historical Studio screenshot | `docs/screenshots/ui-dashboard.png` | 2026-12-01 (pre-RC) | Historical baseline; predates the current RC capture, not proof of current UI |
| SD-Turbo local render | `docs/screenshots/v8-sdturbo.png` | `c08b537` / 2026-12-01 | Verified with external `sd-cli.exe` adapter on Radeon 680M |
| Flux-distilled toy image | `docs/screenshots/v8-scratch-image-gen.png` | `c08b537` / 2026-12-01 | Demo / educational (two teacher images) |
| RC1 Windows installer | `artifacts/HCSUDA-Setup-x64.exe` | `4e7af43` / 2026-12-01 | Unsigned; install/upgrade smoke-tested; Authenticode signing blocked (A1) |
| RC1 installer SHA-256 | `artifacts/HCSUDA-Setup-x64.exe.sha256` | `4e7af43` / 2026-12-01 | Checksum verified; not a signature |
| RC1 Python wheel | `artifacts/wheels/hcsuda-9.0.0rc1-py3-none-any.whl` | `4e7af43` / 2026-12-01 | Built and import-checked; thin binding, not a full native runtime binding |
| Older soak log | `artifacts/soak.log` | 2025-11-25 | Historical (pre-V9); not V9 reliability evidence (G12 partial) |
