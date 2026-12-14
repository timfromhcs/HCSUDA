# HCSUDA — current honest status (2026-12-14)

This is the single source of truth for the **current** state. Older per-version ledgers remain historical evidence; if they contradict this file, this file wins.

## Release

| Item | Value |
|---|---|
| Published stable release | **v17.0.2** — published 2026-12-14, [release](https://github.com/timfromhcs/HCSUDA/releases/tag/v17.0.2) (tag on merge commit `e35f5ca13273456ac23a2ba6b787581334ba10ec`, PRs #7/#8/#11/#12/#17/#18). Previous: v17.0.1 (signed, `c44d677`), v17.0.0 (tag `2e22fae`) |
| Assets (published, downloaded and hash-verified) | **Signed** `HCSUDA-Setup-x64.exe` (6,980,864 B) SHA-256 `20788e1b0b075010fc287cdc03362a462a46cf443a2cb9bea913a00cca269539`, Authenticode self-signed `CN=HCSUDA Self-Built` (Status UnknownError/untrusted chain — integrity real, trust chain open, see `docs/v38/SIGNING_OPTIONS.md`); silent-install test PASS on the signed file; `hcsuda-17.0.2-py3-none-any.whl` `16e2199d1a926342f37164343a24e8f6c6cebd16bff8760757578ba94f6e060c`; `sbom.json` `ce6b435d…`; `SHA256SUMS.txt` re-download-verified after signing. v17.0.1 assets: installer `18814d56…`, wheel `fa6691b6…`; v17.0.0: installer `fa0a5c4f…`, wheel `67fba77e…` |
| Version | 17.0.2 in CMake, header, pyproject, `__init__.py`, Cargo.toml/lock, SBOM, CITATION and README; `VERSION_MANIFEST_PASS base=17.0.2`, `DOC_CONSISTENCY_PASS version=17.0.2 tag=v17.0.2 tests=281` |
| Cloud | Vercel alias `hcsuda-webgpu-demo.vercel.app` HTTP 200 serving deployment `dpl_79gjB7GHsBpBpGbzcwpPUFTNmji5` (commit `446866a`, PR #13) — includes the native-parity section; standalone WebGPU/WASM demo, **not** the native runtime. Note: two Vercel projects exist (`webgpu-demo` Git-auto-deploy, SSO-gated domains; `hcsuda-webgpu-demo` public alias) — production content is deployed to the latter via promoted deployment `dpl_79gj…`. Caveat found 2026-12-14: Git auto-deploys initially landed in the repo root (404 at the alias); fixed same day by setting the project `rootDirectory=webgpu-demo` via API and redeploying (`dpl_HsY1AYjP…`, commit `d9d414a`) — alias verified HTTP 200 serving the parity section |
| Hosted CI | PR #7 run `49284021452` **success** (all 11 jobs incl. Rust Ubuntu — the previously red job); PR #8 run `49285200136` success; `main` runs after merges success; Release workflow run `49285863414` success |
| Historical assets | v16.0.2 installer `796ebd9e…`, wheel `764dbeb5…` (2026-12-10); v16.0.1 `cddd6d3b…`/`f9ffe984…`; earlier tags/assets never overwritten |

## Verified on the v17.0.0 final tree (2026-12-14)

- MSVC `windows-release` CTest **23/23 targets**; `hcs_tests` **281 passed, 4 skipped, 0 failed** (285 selected). `windows-cpu-only` 22/22. `SKIP` is never `PASS`.
- Rust workspace green in both shim modes (real Vulkan FFI pass with shim; honest SKIP stub without, `HCSUDA_NO_SHIM_LINK=1`). MSVC delay-load stages `hcsuda_shim.dll` correctly.
- Fresh benchmarks (30 reps): [`docs/v30s/BENCHMARKS.md`](v30s/BENCHMARKS.md). Fresh screenshots + AVD proofs: [`docs/v30s/SCREENSHOTS.md`](v30s/SCREENSHOTS.md).
- Own measured training: best held-out NLL **1.128787** (slice delta, HF `v36/adapter.pt` read-back verified); LoRA loop and masked post-training proven with reload identity; GGUF F16/Q8_0 conversion verified — ledgers `docs/v34/` … `docs/v37/`.
- Still open (not PASS): A1 unsigned, A2 clean-VM, A3 physical QA, B-007 9B halt, R-03 narrowed by CUDA-RE probe, Docker GPU passthrough (NVML), Termux licence decision, sampling exact-match of slice model 0.0 (structural).

## Historical verification (v16.0.2 era, kept for provenance)

- MinGW full build EXIT 0; CTest **19/19 targets** (16 passed, 3 explicitly Skipped). `SKIP` is never `PASS`.
- Synthetic CPU diffusion training runtime: stdlib backend loss 3.392 → 2.144, torch backend 3.537 → 0.442, reload delta 0 — `docs/v28/TRAINING_PROOF.md`.
- SWE-local and Agent-Bench v2 selftests green — `docs/v28/BENCH_PROOF.md`. Not comparable to hosted benchmarks.
- Historical hardware probe: Tesla P4 cc 6.1, torch 2.7.1+cu126 FP32 diff `4.57763671875e-05` — `docs/v11.3/evidence/cuda-probe.json`.

## Honest open items (not PASS)

- **A1** installers unsigned; **A2** no clean-VM run; **A3** no physical Intel/phone QA.
- **B-007** Vulkan full-model/9B halted; **B-006** WSL path test 81/1; **R-03** `cudaLaunchKernel` blocked; **Q-NEW-01** dQwen3.5/llama.cpp diffusion path unverified.
- `SEO_OWNER_ACTION`: social preview image exists (`docs/assets/social-preview.png`) but no verified upload; not claimed as PASS.
- No pretrained DLM training, no model download, no 9B conversion, no Vision DLM, no CUBIN/SASS, no Authenticode, no clean-VM/physical-phone QA, no hosted benchmark score.

## Documentation map

`README.md` · this file · `docs/PROOFS.md` · `docs/v29/{STATUS,EVIDENCE_INDEX,FAILURES,GATES,RELEASE}.md` · `docs/v28/{MASTERPLAN_SELF_HEALING_LOOP_V28,STATUS,GATES,TRAINING_PROOF,BENCH_PROOF,RELEASE}.md` · `docs/v27/*` (historical) · `docs/release/{RELEASE_NOTES,RELEASE_HISTORY,sbom.json}` · `docs/KNOWN_LIMITATIONS.md` · `docs/TEST_MATRIX.md`.

*Made with love by HCSMedia & timfromhcs.*
