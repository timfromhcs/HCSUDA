# V32 Receipts — typed state-bound revisions

Base state hash for all receipts: `10e48c5770ad5fc2c916095aa1b88effac1f3e5441d24e45405b5fe717a20a43` (E-01). `promoter` is always `human_only`.

| ID | UTC | Kind | Target files | Verifier | Evidence | Gate |
|---|---|---|---|---|---|---|
| V32-000-r1 | 15:40Z | Patch | `docs/v32/*` | git state + ledger inventory | E-01/E-02 | G0 PASS |
| V32-001-r1 | 15:42Z | Patch | `docs/v32/RESEARCH_SOURCES.md` | fetch 7/7, API blobs | E-02 | G1 PASS |
| V32-002-r1 | 15:45Z | Patch | `docs/v32/CONSENT.md` | exact LFS digests | E-02 | G2 PASS |
| V32-003-r1 | 15:50Z | Patch | weights + `hcs_v32_safetensors_header.py` | SHA match, header pass | E-02 | G3 PASS |
| V32-004-r1 | 16:05Z | Patch | `scripts/hcs_v32_train.py` | `V32_TRAIN_PASS` | E-02 | G4 PASS |
| V32-004-r2 | 16:08Z | Patch | `hcs_v32_train.py` (safetensors slice shape) | `V32_TRAIN_PASS` | E-02 | G4 PASS |
| V32-004-r3 | 16:10Z | Patch | `hcs_v32_train.py` (loss tensor) | `V32_TRAIN_PASS` | E-02 | G4 PASS |
| V32-005-r1 | 16:12Z | Patch | `scripts/hcs_v32_sweep.py` | `V32_STEP_SWEEP_PASS` | E-02 | G5 PASS |
| V32-006-r1 | 16:14Z | Patch | `scripts/hcs_v32_bench.py` | `V32_BENCHMARK_PASS` | E-02 | G6 PASS |
| V32-007-r1 | 16:16Z | Patch | `scripts/hcs_v32_tool_call.py` | `V32_TOOL_CONTRACT_PASS` | E-02 | G7 PASS |
| V32-014-r1 | 16:22Z | Patch | HF repo card + metrics + benchmark | MCP `ls` read-back | E-02 | G14 PARTIAL |
| V32-014-r2 | 16:26Z | Escalate | `adapter.pt` binary upload | 3 rejected base64 uploads; CLI unauthenticated | E-02 | owner/HF-CLI login |
| V32-011-r1 | 16:35Z | Patch | `scripts/hcs_v32_screenshots.py`, `docs/v32/SCREENSHOTS.html` | `V32_SCREENSHOTS_PASS` | E-03 | G11 PASS |
| V32-012-r1 | 16:42Z | Patch | `tools/hcsuda_setup/main.cpp`, installer test | `SETUP_EXE_PASS` | E-03 | G12 PARTIAL |

`STALE_STATE` receipts: none. `PROMOTER_NOT_HUMAN`: none. Three distinct repairs were used on V32-004 before PASS; the binary HF upload was escalated after three rejected attempts.
| V32-004-r4 | 16:10Z | Patch | `scripts/hcs_v32_train.py` (conflict-free task tokens, target-based loss) | `V32_TRAIN_PASS` | E-05 | G4 PASS |
| V32-008-r2 | 16:12Z | Patch | `hcs_v32_train.py` (clean-input exact evaluation against target) | `V32_BENCHMARK_PASS` quality 1.0 | E-05 | G8 PASS |
| V32-014-r3 | 16:16Z | Patch | HF `metrics.json`, `benchmark.json`, `README.md`, `reproduction.json` | MCP `ls` read-back | E-05 | G14 PARTIAL |