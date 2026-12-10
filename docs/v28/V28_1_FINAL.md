# V28.1 final handoff — honest record (2026-12-10T22:20Z)

Goal: bring `AGENTS_HCSUDA_V28.md` to its final handoff state on D:\HCSUDA. Status: **achieved**, with owner-only/research blocks explicitly recorded.

## Gate ledger

| Gate | Status | Evidence |
|---|---|---|
| G20 authority reconciled | GREEN | `AGENTS.md:4,6,8` now name the V28.1 plan, the published v16.0.2 truth and the current ledger; stale v16.0.1 patch pointer removed |
| G21 model-artifact truth | GREEN | `docs/dlm/MODEL_CONTRACT.md` `local_verification.downloaded=false` for GGUF/student; `docs/dlm/FAILURES.md` B-001 now OPEN/ABSENT; `docs/dlm/STATUS.md` checkpoint updated; vocab 248320 authoritative |
| G22 six audit artefacts | GREEN | `docs/v28/{HARDWARE_PROFILE.json,UI_UX_AUDIT.md,VISUAL_QA.md,CUDA_COMPATIBILITY.md,BENCHMARKS.md,RELEASE_CHECKLIST.md}` plus `UNSUPPORTED_CATALOGUE.md`, all with `last_reviewed`/`commit` |
| G23 local gates | GREEN | MinGW build EXIT 0; CTest **20/20** (17 passed, 3 explicit Skips); Rust test/fmt/clippy EXIT 0; all repo gates EXIT 0 incl. `UNSUPPORTED_CATALOGUE_TEST_PASS` |
| G24 visual/a11y truthful | GREEN | six current browser shots + three ARIA snapshots with byte sizes and SHA-256 prefixes; WCAG 2.2 severity list; volatile ARIA values and missing `--check` comparator explicitly recorded |
| G25 CUDA honesty | GREEN | `sm_61` textual only, CUDA 13/Pascal ceiling, no CUBIN/ZLUDA/HIPIFY integration, R-03 remains BLOCKED |
| G26 benchmarks | GREEN | raw JSON paths, 30 reps/5 warmups, 24/24 and 18/24 verified, wall-clock timing and non-comparability recorded |
| G27 release checklist | GREEN | v16.0.2 stable, 5 assets, SHA256SUMS, tag `73774cb`, rollback to v16.0.1, assets downloaded and hash-verified |
| G28 cloud | GREEN | alias `dpl_Jm1wmaxT6Y3HVkAnGKEPT27nymYM`, built from release commit, HTTP 200 |
| G29 honesty | GREEN | A1/A2/A3, B-006/B-007, R-03, Q-NEW-01, SEO_OWNER_ACTION, three UI SKIPs and non-comparable bench labels visible |
| G30 goal report | GREEN | this file + goal_report |

## Code changes in this goal

- `crates/hcsuda-rt/tests/ffi_smoke.rs`: version assertion now reads `HCS_VERSION_STRING` from the header instead of hard-coded `15.0.0`.
- `.github/workflows/ci.yml`: Rust job now also runs `cargo test -p hcsuda-dlm` and `-p hcsuda-rt` (honest SKIP without shim).
- `tools/agent_bench/agent_bench_v2.py`: `proposer_diff()` wired in; evaluator-plane edits and simulated gate edits are blocked.
- `tests/scripts/test_unsupported_catalogue.py` + CTest target `hcs_unsupported_catalogue`.

## Honest residual blockers (not PASS)

- **A1/A2/A3**: unsigned installers, no clean-VM run, no physical Intel/phone QA — owner-only.
- **B-007**: Vulkan 9B/full-model halted after OOM protect crash; no memory plan or owner approval.
- **B-006**: DiffusionLLM WSL path test 81/1, exit 127; not relabelled.
- **R-03**: no `cudaLaunchKernel`; sync/get-last-error stubs remain; needs dispatch mapping and negative FFI tests.
- **Q-NEW-01**: no proof llama.cpp recognises dQwen3.5 GGUF as a diffusion model.
- **SEO_OWNER_ACTION**: social-preview image exists, upload not verified.
- No model files on disk: no pretrained DLM training, no download, no 9B conversion, no Vision DLM.
- Local installer rebuilt during this work hashes `286b89b0…`; the **published v16.0.2 asset** is `796ebd9e…`. The V28.1 work is not published as a new asset and the published tag was not moved.

`last_reviewed: 2026-12-10T22:20Z` · `commit: to be set by the final handoff commit` · `next_single_action: owner decision on A1/A2/A3 and R-03`
