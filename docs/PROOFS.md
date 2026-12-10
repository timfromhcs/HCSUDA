# HCSUDA — proof index (evidence on disk, 2026-12-10T21:45Z)

| Claim | Evidence path / command | Result |
|---|---|---|
| Published release | `gh release view v16.0.2 --json tagName,isPrerelease,assets` + `gh release download v16.0.2` | stable `prerelease:false`, 5 assets, downloaded SHA-256 values equal `SHA256SUMS-v16.0.2.txt` |
| Release commit | `git rev-list -n 1 v16.0.2`; `git merge-base --is-ancestor` | `73774cbe66a3cb5188e4638e5c9b670db1f57720`, ancestor of `main`; docs-only follow-up may be newer |
| Hosted CI | run `48651425614` (`gh run view`) | `conclusion=success`, all jobs green incl. `linux-cpu` and `windows-tests` |
| Cloud | `vercel_get_alias` + HTTP fetch | `dpl_Jm1wmaxT6Y3HVkAnGKEPT27nymYM` READY, alias `hcsuda-webgpu-demo.vercel.app`, HTTP 200 |
| Final local build | `cmake --build build/mingw-cpu --parallel 4` | EXIT 0 |
| Final CTest | `ctest --test-dir build/mingw-cpu --output-on-failure` | 19/19 targets, 16 passed + 3 explicit Skips, EXIT 0 |
| Repeat build | `SOURCE_DATE_EPOCH=1796938000`, two builds | installer SHA-256 `796ebd9e56aca8255c8646b3563f61e9a3ef3d0393a94613a1b77b5f973770e4` twice |
| Version/doc gates | `check-version-manifest.ps1`, `check-doc-consistency.ps1` | `base=16.0.2`, `version=16.0.2 tag=v16.0.2` |
| Other repo gates | secret, openapi, shader, bench-table, artifact, supply-chain, ui-keyless | all EXIT 0 |
| Rust | `cargo test --workspace`, `cargo fmt -- --check`, `cargo clippy --workspace --all-targets -- -D warnings` | EXIT 0 (GNU toolchain + MinGW shim) |
| Diffusion runtime | `python scripts/hcs_dlm_runtime_train.py selftest` + `hcs_dlm_runtime_train_test.py` | `DLM_RUNTIME_TRAIN_SELFTEST_PASS` / `_TEST_PASS`; torch-cpu and python-stdlib backends |
| SWE-local | `python tools/agent_bench/swe_local.py selftest` | `SWE_LOCAL_SELFTEST_PASS`, 3 fixtures, gold 3/3 resolved, no-op 0/3 |
| Agent-Bench v2 | `python tools/agent_bench/agent_bench_v2.py selftest` | `AGENT_BENCH_V2_SELFTEST_PASS`, protected 3× replay |
| Memory ledger | `python scripts/hcs_mem_budget.py selftest` | 12/12 |
| dLLM server / canvas | `python tools/hcsdllm/server.py --selftest`; `python tests/scripts/test_hcsdllm.py` | 20/20 and 9/9 |
| RSI / Python package | `python scripts/hcs_rsi2.py --self-test`; `python tests/python/test_hcsuda_py.py` | green; version 16.0.2 |
| Historical benchmarks | `benchmarks/baselines/*2026-12-10-v27.json`; `docs/v27/BENCHMARK_PROOF.md` | P400 24/24 verified, Xeon 18/24 (6 gaps recorded) |
| Historical CUDA probe | `docs/v11.3/evidence/cuda-probe.json` | cc 6.1, FP32 diff `4.57763671875e-05`, 43 °C |
| Known limitations | `docs/v29/FAILURES.md`, `docs/KNOWN_LIMITATIONS.md` | A1/A2/A3, B-006/B-007, R-03, Q-NEW-01, SEO owner action |

No benchmark, build, model training, signing or cloud result is claimed outside these paths.
