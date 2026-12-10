# V25.3 Status — living checkpoint

> **HISTORICAL (reconciled 2026-12-10):** dieser Checkpoint beschreibt den Stand 04:55Z (`120d10e`, 10.2.0-rc.3). Aktuell ist `origin/main == HEAD == 51ba2d9`, Produktversion 14.0.0. SSOT: `docs/STATUS_CURRENT.md`; aktiver Loop: `docs/v26/MASTERPLAN_SELF_HEALING_LOOP_V26.md`. `SKIP` bleibt `SKIP`.

> **Authority:** `docs/v25/MASTERPLAN_SELF_HEALING_LOOP_V25_3.md` §17. Never rely on chat history.
> **Loop:** Observe → Classify → Choose one package → Hypothesize → Minimal diff → Verify focused → Verify full → Record → Reflect → Repair-bound → Two-plane check → Non-regression first → Repeat.

## Checkpoint — W0-001 / W1-001 / W4-001 (2026-12-10)

```text
UTC timestamp: 2026-12-10T04:55Z (local: 05:55 CET)
branch: feat/v25-cuda-self-healing-loop / HEAD 120d10e (content-identical to main)
active package: Q-007 (V25.3 masterplan), M-000 (memory ledger), S-001/S-004/S-009 (dLLM facade), V-000…V-006 (canvas)
files changed: docs/v25/MASTERPLAN_SELF_HEALING_LOOP_V25_3.md, docs/v25/OPEN_QUESTIONS.md,
               docs/v25/HCSDLLM_API.md, tools/hcsdllm/{server.py,__init__.py,canvas_player.html},
               tests/scripts/test_hcsdllm.py, docs/v25/{STATUS,GATES,EVIDENCE_INDEX,DECISIONS,FAILURES}.md
commands executed: robocopy C:→D:, 3+3 websearch rounds, hcs_mem_budget selftest,
                   10 repo gates, hcsdllm selftest, test_hcsdllm, winget install (cmake ok, msvc 1602)
exit codes: 0 (all Python gates), 1 (MSVC install 1602 — no admin), cmake installed
tests selected-passed-skipped-failed: 12+14+9+10 = 45 selected / 45 passed / 0 skipped / 0 failed
hardware+OS+driver: Tesla P4 CC6.1 7680MiB TCC + Quadro P400 2048MiB WDDM, driver 582.78, Windows 11
pinned toolchain versions: Python 3.11.9 venv (no torch), CMake 4.4.4, MSVC NOT installed (blocker)
backend+gpu_layers+ctx+budget: fixture backend / none / 8-256 block / preflight active, cpu lane allowed
model IDs+revisions: none downloaded on this PC
disk+mmap+lazy+cache: D: 929 GB free; mirror 2151 files; HF cache 354 MB (WanVideo only)
raw evidence paths: docs/v25/EVIDENCE_INDEX.md
known regressions: B-007, B-006, stale GATES reconciled here; MSVC install blocked (no admin)
next single action: REL-000 commit → REL-001 merge → REL-002 push → wheel → release → cloud → README
```

## Package ledger (updated)

| ID | Status | Evidence / blocker |
|---|---|---|
| Q-000 | GREEN | five V25.2 ledger files + SBOM + VERSION created |
| Q-006 | GREEN | Two-Plane documented in V25.3 §11; `gates/` read-only rule recorded |
| Q-007 | GREEN | `MASTERPLAN_SELF_HEALING_LOOP_V25_3.md` (~695 lines) + `OPEN_QUESTIONS.md` |
| Q-008 | GREEN | robocopy exit 1, 2151/2151 files, identical git status (E-011) |
| T-000 | GREEN | `docs/v25/evidence/machine-probe.json` |
| T-001 | GREEN | `.venv-cuda-pascal` Python 3.11.9 confirmed (STATUS V25.2 was stale) |
| T-002…T-009 | BLOCKED | CUDA 12.9 / torch / MSVC not installed; MSVC exit 1602 without admin |
| M-000 | GREEN | `hcs_mem_budget.py selftest`: 12/12 passed |
| M-001…M-009 | PENDING | preflight adapter used by server; full CUDA probes need toolkit |
| S-000…S-004 | GREEN | contract + stdlib server + fixture backend + SSE `canvas_frame` (14/14) |
| S-005…S-010 | PENDING | real block-diffusion adapter, model-backed jobs, docs counter |
| V-000…V-006 | GREEN | canvas schema, viewer, scrub/replay, a11y, synthetic label (9/9) |
| R-000 | GREEN | `hcs_rsi2.py --self-test` green, splits 0.8/0.1/0.1 already present |
| R-006…R-008 | PENDING | small source fixes not yet applied |
| R-009…R-012 | PENDING | protected replay, corpus guard, poison guard, holdout retire |
| U-000…U-008 | PARTIAL | existing UI gates green; Model-Hub UX fixes still pending |
| G-000…G-004 | PENDING | mobile policy not yet reconciled |
| X-000…X-006 | GREEN | doc/version/secret/shader/bench/supply gates green |
| X-007…X-008 | PENDING | release drift + README current state (Hard Gate) |
| Q-003 | GREEN | 10 repo gates green (E-013…E-022) |
| REL-000…REL-007 | IN PROGRESS | Hard Gate see masterplan §20 |

## Available gate results (verbatim)

```text
git diff --check                    EXIT=0
DOC_CONSISTENCY_PASS version=10.2.0-rc.3 tag=v10.2.0-rc.3 tests=256 C++ tests passed, 0 failed
SECRET_SCAN_PASS (613 tracked files)
VERSION_MANIFEST_PASS base=10.2.0 label=10.2.0-rc.3 pyproject=10.2.0rc3 cmake_bare=10.2.0
SHADER_COVERAGE_PASS shaders=39 build_list=39
BENCH_TABLE_PASS rows=8
check_supply_chain: failures=[] notice_files=6 sbom_components=5 secret_scan_rc=0
hcs_ui_keyless_check: ok=true
hcs_rsi2 --self-test: ok=true split ratios [0.8, 0.1, 0.1] seed=9501
PYTHON_HCSUDA_TEST_PASS package_version=10.2.0-rc.3 native_loaded=False
hcs_mem_budget selftest: checks=12 passed=12 failed=[]
hcsdllm selftest: checks=14 passed=14 failed=[]
test_hcsdllm: checks=9 passed=9 failed=[]
```

*Made with love by HCSMedia & timfromhcs.*