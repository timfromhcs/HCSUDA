# V29 Status — CI patch checkpoint

> Authority: this file + `docs/v28/MASTERPLAN_SELF_HEALING_LOOP_V28.md` (V28 remains the base plan).
> Trigger 1: hosted Windows CI for `700d811` failed `hcs_dlm_runtime_train` because the runner has no `torch` (fixed).
> Trigger 2: hosted Linux CI for `a415c53` failed `apt-get install cmake ninja-build g++` (fixed by using preinstalled tools).

## Checkpoint

```text
UTC: 2026-12-10T21:45Z
published: HEAD/main/origin/main = 73774cbe66a3cb5188e4638e5c9b670db1f57720 (v16.0.2)
tag: v16.0.2 -> 73774cb; hosted CI run 48651425614 success
fix: stdlib-only synthetic masked-diffusion optimiser fallback; torch path retained where available
```

## Ledger

| ID | Status | Evidence |
|---|---|---|
| V29-001 | GREEN | root cause reproduced from hosted CI log (test #3) |
| V29-002 | GREEN | fallback implemented and forced locally with `HCS_DLM_RUNTIME_FORCE_STDLIB=1` |
| V29-003 | GREEN | `hcs_dlm_runtime_train_test.py` accepts both backends |
| V29-004 | GREEN | CTest 19/19 with forced stdlib backend |
| V29-005 | GREEN | release v16.0.2 published, main/tag equality, cloud alias from release commit + HTTP 200, hosted CI success |
| V29-006 | GREEN | README, STATUS_CURRENT, PROOFS and release docs reconciled to the published state |

## Non-claims

No model download, no 9B/Vulkan full-model run, no hosted benchmark score, no claim that the patch closes A1/A2/A3, B-006/B-007 or R-03.
