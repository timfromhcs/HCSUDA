# HCSUDA — proof index (evidence on disk, 2026-12-10)

| Claim | Evidence path | Result |
|---|---|---|
| Release identity | V29 Linux CI patch target `v16.0.2` (pending); previous stable `v16.0.1` with 5 assets + SHA-256 | GitHub release `v16.0.1`, `SHA256SUMS-v16.0.1.txt` | stable, assets + SHA-256 per `docs/STATUS_CURRENT.md` |
| main commit | `git rev-parse HEAD origin/main` | V27 base `567b06b6554e67b6af1aacd84f2292d5e805b79f`; `51ba2d9…` historisch; lokaler `main`-Ref `120d10e` veraltet |
| Cloud deployment | Vercel `dpl_8PuJc9vC3QtDwUr3gJ4k1bcjvZk5` (live `get_alias`) | READY, alias `hcsuda-webgpu-demo.vercel.app`; HTTP 200 im V27-Gate neu messen |
| Native CPU build/tests | MSVC `windows-cpu-only` + MinGW 2026-12-10 | 14/14 MSVC; MinGW 15/15 nach FIX-001/FIX-003 |
| Native Vulkan build/tests | MSVC `windows-release` | 15/15, exit 0 |
| MinGW full build 2026-12-10 | `cmake --build build/mingw-cpu --parallel 4` | EXIT=0, inkl. `HCSUDA-Setup-x64.exe` |
| MinGW unit tests | `hcs_tests.exe` mit MSYS2-PATH | 279 passed / 4 skipped / 0 failed (283 selected), EXIT=0 |
| Android VM screenshots | AVD `hcsuda_v26`, `adb screencap` | `docs/v26/VISUAL_QA.md`, 2 PNGs, `sys.boot_completed=1`, SDK 35 |
| Fresh benchmarks | `hcsbench --json --reps 30 --warmup 5` | `docs/v26/BENCHMARK_PROOF.md`; P400 24/24 verified, CPU 18/24 (gaps recorded) |
| Real CPU benchmark | `docs/v12/evidence/bench-cpu-device0.json` | 8 kernels, 30 reps, wall clock, verified |
| Real Vulkan benchmark | `docs/v12/evidence/bench-vulkan-device0.json` | 8 kernels, 30 reps, `gpu_timestamp`, verified |
| Benchmark values | `docs/v12/evidence/BENCH_SUMMARY.md` | medians for 8 kernels |
| CUDA on P4 | `docs/v11.3/evidence/cuda-probe.json` | cc 6.1, FP32 diff 4.57763671875e-05, 43 °C, passed |
| Memory ledger | `python scripts/hcs_mem_budget.py selftest` | 12/12 |
| dLLM server | `python tools/hcsdllm/server.py --selftest` | 20/20 |
| Canvas regression | `python tests/scripts/test_hcsdllm.py` | 9/9 |
| RSI harness | `python scripts/hcs_rsi2.py --self-test` | green, splits 0.8/0.1/0.1 |
| HF client | `python tools/hcshf/client.py --selftest` | 10/10 |
| Converter manifest | `python scripts/hcs_convert.py --selftest` | 10/10 |
| Train skeleton | `python scripts/hcs_train.py --selftest` | 5/5 (fixture) |
| Agent core | `python tools/hcsagent/core.py --selftest` | 10/10 |
| Doc/version/secret gates | `scripts/check-*.ps1` | PASS |
| CVE pin audit | `docs/v11/PIN_AUDIT.md` | b13099 > fixed b12556 |
| Hardware reality | `docs/v11/evidence/backend-llama-b13095.json` | Vulkan sees P400 only, P4 is TCC |
| Known limitations | `docs/KNOWN_LIMITATIONS.md` + `docs/STATUS_CURRENT.md` | honest, unresolved gates listed |
| v14 blockers | `docs/STATUS_CURRENT.md` + `docs/v26/STATUS.md` | A1/A2/A3, B-006/B-007, FIX-001 behoben; präzise missing inputs |

No benchmark, build, model training or signing result is claimed outside these paths.
