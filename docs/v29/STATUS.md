# V29 Status — CI patch checkpoint

> Authority: this file + `docs/v28/MASTERPLAN_SELF_HEALING_LOOP_V28.md` (V28 remains the base plan).
> Trigger: hosted CI for commit `700d811` failed `hcs_dlm_runtime_train` because the runner has no `torch`.

## Checkpoint

```text
UTC: 2026-12-10T21:06Z
base: HEAD/main/origin/main = 700d8115753412cacb53b98ccb244e857ccb3238 (v16.0.0)
target: 16.0.1 hardened CI patch
failure: ModuleNotFoundError: No module named 'torch' (hosted Python 3.14.10)
fix: stdlib-only synthetic masked-diffusion optimiser fallback; torch path retained where available
```

## Ledger

| ID | Status | Evidence |
|---|---|---|
| V29-001 | GREEN | root cause reproduced from hosted CI log (test #3) |
| V29-002 | GREEN | fallback implemented and forced locally with `HCS_DLM_RUNTIME_FORCE_STDLIB=1` |
| V29-003 | GREEN | `hcs_dlm_runtime_train_test.py` accepts both backends |
| V29-004 | GREEN | CTest 19/19 with forced stdlib backend |
| V29-005 | GREEN | CTest 19/19 with fallback, repeat build hash `cddd6d…`, gates green; release/tag/cloud pending |

## Non-claims

No model download, no 9B/Vulkan full-model run, no hosted benchmark score, no claim that the patch closes A1/A2/A3, B-006/B-007 or R-03.
