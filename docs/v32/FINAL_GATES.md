# V32 Final gates — consolidated 2026-12-11T16:50Z

| Gate | Status | Evidence |
|---|---|---|
| G0 ledger/state | PASS | E-01/E-02 |
| G1 research pinned | PASS | E-02 (14 sources, revision corrected) |
| G2 consent | PASS | E-02 (exact LFS digests, OWNER_APPROVED) |
| G3 weights | PASS | E-02 (1,504,822,808 B, SHA `ef14cffb…`) |
| G4 real-weight step | PASS | E-02 (digest `58a82847…`) |
| G5 step sweep | PASS | E-05 / `artifacts/v32/sweep.json`: 64/32/16/8, selected **64** (only step within 5% tolerance of best NLL 2.956753). Supersedes the earlier selected-8 intermediate state |
| G6 benchmark | PASS | E-02/E-05 (`artifacts/v32/benchmark.json`, no quality claim beyond toy fixtures) |
| G7 tool contract | PASS | E-02 (1 valid / 6 rejected, no shell); E-05 tool_call_exact 1.0 on all step counts |
| G8 EN/DE quality | PASS (toy-fixture only) | E-05: EN/DE adherence 1.0 on all four step counts incl. selected 64. The earlier FAIL (step 8, 0.0) was superseded by the E-05 fixture/target repair in `RECEIPTS.md` (V32-008-r2). No real-world language-quality claim |
| G9 Studio live tools | PENDING | V31 static table still present at `app.js:735-748` |
| G10 server authorization | BLOCKED | inherited SSE_BUFFERED_NOT_STREAMED / AUTHORIZATION_GATE_MISSING |
| G11 screenshots | PASS | E-03 (67 indexed, 10 current, gallery opened) |
| G12 installer GUI | PARTIAL | E-03 (code + silent test; no dialog screenshot) |
| G13 UI/UX bug closure | PENDING | documented rows remain open in `docs/v31/FAILURES.md` |
| G14 HF publish | PARTIAL | E-02 (repo + card + metrics + benchmark; binary missing) |
| G15 receipts | PASS | `RECEIPTS.md` with typed rows and 3-repair rule |
| G16 docs honesty | PASS | doc/version/secret/openapi gates green, README V32 section |
| G17 final run | PASS | CTest 23 (3 SKIP), all V32 validators, `git diff --check` |
| G18 owner blockers | PASS | `RELEASE.md` lists all owner-only items |

`SKIP` is never `PASS`. No Git push/tag/release. No stable or quality claim.
