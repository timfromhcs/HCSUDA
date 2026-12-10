# HCSUDA — current honest status (2026-12-10T21:45Z)

This is the single source of truth for the **current** state. Older per-version ledgers remain historical evidence; if they contradict this file, this file wins. This document was updated after the v16.0.2 release; the update is documentation-only and changes no code.

## Release

| Item | Value |
|---|---|
| Published stable release | **v16.0.2 hardened Linux CI patch** — `prerelease:false`, published 2026-12-10, [release](https://github.com/timfromhcs/HCSUDA/releases/tag/v16.0.2) |
| Release commit / tag | `73774cbe66a3cb5188e4638e5c9b670db1f57720`; `git rev-list -n 1 v16.0.2` returns the same commit. The tag is on `main`; this documentation-only follow-up commit is newer than the tag. |
| Assets (published, downloaded and hash-verified) | `HCSUDA-v16.0.2-Setup-x64-MinGW-VulkanCPU.exe` SHA-256 `796ebd9e56aca8255c8646b3563f61e9a3ef3d0393a94613a1b77b5f973770e4`; `hcsuda-16.0.2-py3-none-any.whl` SHA-256 `764dbeb5cc12f0994c6edaaf6b2ddf0327cb64a851311f4e2502bb84df58f732`; per-asset `.sha256` + `SHA256SUMS-v16.0.2.txt` |
| Determinism | Two builds with `SOURCE_DATE_EPOCH=1796938000` produced installer SHA-256 `796ebd9e…` in both runs |
| Version | 16.0.0 → 16.0.1 → 16.0.2 patches; 16.0.2 in CMake, header, pyproject, `__init__.py`, Cargo.toml/lock, SBOM, CITATION and README; `VERSION_MANIFEST_PASS base=16.0.2`, `DOC_CONSISTENCY_PASS version=16.0.2 tag=v16.0.2` |
| Cloud | Vercel alias `hcsuda-webgpu-demo.vercel.app` → deployment `dpl_Jm1wmaxT6Y3HVkAnGKEPT27nymYM` **READY**, built from the release commit, HTTP 200 fetch verified. Standalone WebGPU/WASM demo, **not** the native runtime |
| Hosted CI | Workflow run `48651425614` **success** on the release commit: Windows tests, Windows CPU-only, Linux CPU-only, Rust (Windows+Ubuntu), wheels, installer, WebGPU demo, contract gates |
| Historical assets | v16.0.1 installer `cddd6d3b…`, wheel `f9ffe984…`; v16.0.0 installer `7b971527…`, wheel `cd765dbb…`; v15.0.0 installer `916d00d5…`, wheel `040461f3…`. Published tags/assets were never overwritten |

## Verified on the final tree

- MinGW full build EXIT 0; CTest **19/19 targets** (16 passed, 3 explicitly Skipped: `hcs_ui_keyboard`, `hcs_ui_routes`, `hcs_ui_e2e`). `SKIP` is never `PASS`.
- Synthetic CPU diffusion training runtime: real optimizer step; stdlib backend loss 3.392 → 2.144, torch backend 3.537 → 0.442, checkpoint SHA-256 and reload delta 0 — `docs/v28/TRAINING_PROOF.md`. No pretrained model, no download, no 9B/Vulkan run.
- SWE-local and Agent-Bench v2: run_id, F2P/P2P, gold oracle, partial credit, protected 3× replay, persisted trajectories — `docs/v28/BENCH_PROOF.md`. Not comparable to hosted benchmarks.
- Repo gates: `git diff --check`, secret, OpenAPI, doc, version, shader, bench-table, artifact, supply-chain, UI-keyless, hcsdllm 20+9, memory 12, RSI, Python package — all EXIT 0.
- Rust workspace: `cargo test --workspace`, `cargo fmt -- --check`, `cargo clippy --workspace --all-targets -- -D warnings` — EXIT 0 with the GNU toolchain and MinGW shim PATH.
- Memory ledger 12/12; dLLM server 20/20; canvas regression 9/9; RSI selftest green.
- Historical hardware probe: Tesla P4 cc 6.1, torch 2.7.1+cu126 FP32 diff `4.57763671875e-05`, 43 °C — `docs/v11.3/evidence/cuda-probe.json`.

## Honest open items (not PASS)

- **A1** installers unsigned; **A2** no clean-VM run; **A3** no physical Intel/phone QA.
- **B-007** Vulkan full-model/9B halted; **B-006** WSL path test 81/1; **R-03** `cudaLaunchKernel` blocked; **Q-NEW-01** dQwen3.5/llama.cpp diffusion path unverified.
- `SEO_OWNER_ACTION`: social preview image exists (`docs/assets/social-preview.png`) but no verified upload; not claimed as PASS.
- No pretrained DLM training, no model download, no 9B conversion, no Vision DLM, no CUBIN/SASS, no Authenticode, no clean-VM/physical-phone QA, no hosted benchmark score.

## Documentation map

`README.md` · this file · `docs/PROOFS.md` · `docs/v29/{STATUS,EVIDENCE_INDEX,FAILURES,GATES,RELEASE}.md` · `docs/v28/{MASTERPLAN_SELF_HEALING_LOOP_V28,STATUS,GATES,TRAINING_PROOF,BENCH_PROOF,RELEASE}.md` · `docs/v27/*` (historical) · `docs/release/{RELEASE_NOTES,RELEASE_HISTORY,sbom.json}` · `docs/KNOWN_LIMITATIONS.md` · `docs/TEST_MATRIX.md`.

*Made with love by HCSMedia & timfromhcs.*
