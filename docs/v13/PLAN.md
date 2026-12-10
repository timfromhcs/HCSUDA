# v13 PLAN — task plan (resume point)

Active. Goal: v13.0.0 stable with HF client, converter, train skeleton, agent core, server jobs, mobile overhaul, Studio EXE design, auto-install/signing.

| Wave | Task | Risk | Gate | Status |
|---|---|---|---|---|
| W0 | Plan + loop docs + DESIGN | n/a | files + diff check | [x] |
| W1 | HF client + token policy | seam | hcshf selftest | [x] 10/10 |
| W2 | Converter manifest + selftest | seam | hcs_convert selftest | [x] 10/10 |
| W3 | dQwen/diffusion train skeleton | shared/core | hcs_train selftest + ADR | [x] fixture 5/5; real training BLOCKED |
| W4 | Agent core (goal/resume/two-plane/approvals) | shared/core | hcs_agent selftest | [x] 10/10 |
| W5 | Server HF/converter jobs | seam | REST + dLLM tests | [ ] BLOCKED (docs/v13/FAILURES.md) |
| W6 | Mobile overhaul | seam/shared | instrumentation or MOBILE_BLOCKED | [ ] BLOCKED (no SDK/device QA) |
| W7 | Studio EXE design/icons/deep-link | seam/shared | UI tests + DESIGN_AUDIT | [x] DESIGN.md; C++ wiring BLOCKED |
| W8 | Auto-install + SignPath | seam | installer + A1_OPEN or signature | [ ] A1_OPEN |
| W9 | v13.0.0 release + cloud + README | shared/core | hard gate | [x] PASS |

Rule: one active item, no gates/ edits by proposer, max 3 repairs, then blocker.
