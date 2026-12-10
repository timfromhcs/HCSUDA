# V28 Status — living checkpoint

> **HISTORICAL (reconciled 2026-12-10T21:45Z):** this ledger describes the V28 work that produced v16.0.0. Published stable is now **v16.0.2** (`73774cb`); current truth is `docs/STATUS_CURRENT.md` and `docs/v29/STATUS.md`.

> Authority: `docs/v28/MASTERPLAN_SELF_HEALING_LOOP_V28.md`. Never rely on chat history.
> Base: `HEAD == main == origin/main == cda945f109a60ebd8cabd88f3446afc1325bdca9`. Last stable: v15.0.0.

## Checkpoint (Phase 0)

```text
UTC: 2026-12-10T20:30Z
branch: build/mingw-portability / HEAD cda945f109a60ebd8cabd88f3446afc1325bdca9
version target: 16.0.0 hardened stable
active package: V28-000…002 (reconciliation + version)
next single action: final CTest + wheel + SHA256SUMS, commit, tag v16.0.0, release, cloud verification
```

## Package ledger

| ID | Status | Evidence |
|---|---|---|
| PLAN-V28 | GREEN | 434-line masterplan after web + project search |
| V28-000 | GREEN | v28 ledgers created |
| V28-001 | IN PROGRESS | version bump to 16.0.0 in all surfaces |
| V28-002 | PENDING | Y-01…Y-10 reconciliation |
| V28-010…014 | GREEN | synthetic torch-CPU diffusion runtime: loss 3.5369 → 0.4415, checkpoint SHA + reload delta 0, 2 CTest targets registered |
| V28-020…024 | GREEN | SWE-local + agent-bench v2 selftests green with run_id, F2P/P2P, partial credit, gold oracle, 3× protected replay, persisted trajectories; CTest 19/19 |
| V28-030…034 | IN PROGRESS | final gates green; repeat-build hash identical with SOURCE_DATE_EPOCH; release pending |

## Non-claims

No model file on disk (`models/` contains only a synthetic trajectory cache). No real pretrained DLM training, no download, no 9B/Vulkan full-model run, no hosted SWE-bench score, no hosted release before gates.
