# HCSUDA — proof index (evidence on disk, 2026-12-10)

| Claim | Evidence path | Result |
|---|---|---|
| Release v13.0.0 + assets | GitHub release `v13.0.0`, `SHA256SUMS-v13.0.0.txt` | stable, 7 assets |
| main commit | `git rev-parse HEAD` | `768214bbd827658d490af5fc24cfce685d81bc6d` |
| Cloud deployment | Vercel `dpl_FPM8eZviHG5hupxfntjq3V7of2Jn` | READY, alias `hcsuda-webgpu-demo.vercel.app` |
| Native CPU build/tests | MSVC `windows-cpu-only` | 14/14, exit 0 |
| Native Vulkan build/tests | MSVC `windows-release` | 15/15, exit 0 |
| Real CPU benchmark | `docs/v12/evidence/bench-cpu-device0.json` | 8 kernels, 30 reps, wall clock, verified |
| Real Vulkan benchmark | `docs/v12/evidence/bench-vulkan-device0.json` | 8 kernels, 30 reps, `gpu_timestamp`, verified |
| Benchmark values | `docs/v12/evidence/BENCH_SUMMARY.md` | medians for 8 kernels |
| CUDA on P4 | `docs/v11.3/evidence/cuda-probe.json` | cc 6.1, FP32 diff 4.196e-05, 43 °C, passed |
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
| v13 blockers | `docs/v13/FAILURES.md` | precise missing inputs, no fake PASS |

No benchmark, build, model training or signing result is claimed outside these paths.
