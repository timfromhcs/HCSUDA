# V28 Gates — historical

> **HISTORICAL:** V28 produced v16.0.0. Current published gates for v16.0.2 are in `docs/v29/GATES.md`.

V28 final measured status: G-REC/G-TRAIN/G-BENCH2/G-LOCAL/G-REPEAT/G-VISUAL/G-VERSION/G-HONESTY GREEN; G-RELEASE/G-MAIN/G-CLOUD were completed by the v16.0.0 release and are superseded by v16.0.2.

| Gate | Status |
|---|---|
| G-REC | GREEN | Y-01…Y-10 documented and resolved in V28 ledger; version 16.0.0 consistent |
| G-TRAIN | GREEN | `DLM_RUNTIME_TRAIN_SELFTEST_PASS`, `DLM_RUNTIME_TRAIN_TEST_PASS`, CTest 19/19 |
| G-BENCH2 | GREEN | `SWE_LOCAL_SELFTEST_PASS`, `AGENT_BENCH_V2_SELFTEST_PASS`; run_id/partial/gold/protected verified |
| G-LOCAL | GREEN | MinGW build EXIT=0, CTest 19/19 (16 passed, 3 Skipped) |
| G-REPEAT | GREEN | `SOURCE_DATE_EPOCH=1796934000`, two clean builds: SHA-256 `7b971527036ca309b9284c25debf2027fe85acc100ae2eb17066302226535ba9` both times |
| G-VISUAL | GREEN (inherited) | V27 shots current; V28 changed no UI source |
| G-VERSION | GREEN | `VERSION_MANIFEST_PASS base=16.0.0`, `DOC_CONSISTENCY_PASS version=16.0.0` |
| G-RELEASE | PENDING |
| G-MAIN | PENDING |
| G-CLOUD | PENDING |
| G-HONESTY | GREEN | A1/A2/A3, B-006/B-007, R-03, Q-NEW-01, 3 UI skips and non-comparable bench labels visible |
| G-HARDENED | PENDING | final review + release/tag/cloud verification |

All measurements are recorded with command, exit code and UTC in EVIDENCE_INDEX.md.
