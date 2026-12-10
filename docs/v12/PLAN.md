# v12 PLAN (task plan — resume point)

Status: active. Goal: v12.0.0 stable with local proof, real benchmarks, all fixable limitations resolved.

| Wave | Task | Risk | Gate | Status |
|---|---|---|---|---|
| W0 | Ledger + checkpoint + contract | not applicable | files + diff check | [x] |
| W1 | Version 12.0.0 | shared/core | DOC + VERSION manifest | [ ] |
| W2 | Fence/device-local paths P4/P400 | seam | CTest | [ ] |
| W3 | Vulkan timestamp benchmarks | seam | hcsbench JSON | [ ] |
| W4 | SignPath prep / A1 honest | seam | signature or A1_OPEN | [ ] |
| W5 | Memory budget P4 + BUDGET_UNKNOWN | seam | 12/12 | [ ] |
| W6 | Canvas/UI regression | isolated/seam | UI CTest | [ ] |
| W7 | A2 clean VM | shared/core | VM or A2_OPEN | [ ] |
| W8 | A3 NVIDIA real proof | isolated | hcsdoctor JSON | [ ] |
| W9 | Final review + release + cloud + README | shared/core | hard gate | [ ] |

Rule: one active task, gates/ read-only for proposer, max 3 repairs, then blocker.
