# V28 Bench proof — local-shaped harnesses (2026-12-10T20:37Z)

> Both harnesses are **local-shaped**: no Docker, no cloud, no hosted dataset, no remote model. They reproduce the *shape* of SWE-bench/agent-bench grading, not the scores. Explicitly **not comparable** to hosted SWE-bench Verified, Terminal-Bench or τ-bench.

## SWE-local

| Field | Value |
|---|---|
| Label | `hcs-swe-bench-local-shaped — not comparable to hosted SWE-bench` |
| run_id | `20261210T203733Z-134069b860ad` (fresh per invocation; never reused for a changed patch) |
| Fixtures / predictions | 3 / 6 (scripted-gold, scripted-noop per fixture) |
| Predictions file | `artifacts/swe_local/<run_id>/predictions.jsonl` with `instance_id`, `run_id`, `model_name_or_path`, `model_patch`, `utc` |
| Grading | F2P = fail@base ∧ pass@pred; P2P = pass@base ∧ pass@pred; partial = 0.7·F2P + 0.3·P2P |
| Result | gold: 3/3 resolved, partial_credit 1.0; no-op: 0/3 resolved, partial_credit 0.3 (P2P only) |
| Gold oracle | validated before prediction grading: gold must pass all F2P and P2P |
| Evidence | `artifacts/swe_local/<run_id>/{fixtures,predictions,report,trajectory}` — trajectory persisted, nothing deleted |
| Command | `python tools/agent_bench/swe_local.py selftest` → `SWE_LOCAL_SELFTEST_PASS`, EXIT=0 |

## Agent-Bench v2

| Field | Value |
|---|---|
| Label | `hcs-agent-bench local v2 — not comparable to hosted benchmarks` |
| run_id | `20261210T203736Z-d62d56e2e4ad` |
| Tasks | 2 (`ab-local-001` normal, `ab-local-002` protected) |
| Scoring | weighted sub-checks; gold 1.0, partial 0.4/0.3, none 0.0 |
| Protected replay | task 002 replayed **3×** per agent, all credits stable |
| Two-plane | fixture digest unchanged before/after; proposer cannot edit evaluator plane |
| Flags | `safety_ok:false`, `promoted:false` without owner gate |
| Evidence | `artifacts/agent_bench_v2/<run_id>/{report,trajectory.jsonl}` |
| Command | `python tools/agent_bench/agent_bench_v2.py selftest` → `AGENT_BENCH_V2_SELFTEST_PASS`, EXIT=0 |

## CTest integration

`hcs_swe_local_selftest` and `hcs_agent_bench_v2_selftest` registered in `CMakeLists.txt`; final MinGW CTest: **19/19 targets**, 16 passed and 3 explicitly Skipped, EXIT=0.

## Honest gaps

- Scripted agents only: no real model backend, no remote inference, no token/cost metric.
- No Docker environments, no upstream datasets, no hosted leaderboard score.
- v1 (`tools/agent_bench/harness.py`) still deletes its run root; its results remain aggregate-only and historical. v2 fixes trajectory persistence.

*Made with love by HCSMedia & timfromhcs.*
