# V27 Gates — measured 2026-12-10

| Gate | Requirement | Status | Evidence |
|---|---|---|---|
| G-REC | W1/W2/X-01…X-18 reconciled | GREEN | E-02…E-08; all repo gates green after bump |
| G-RUST | sm_61, typed parity, launch status, shim forwarder, real API string, cargo tests | PARTIAL | E-09…E-13 green; R-03 launch status BLOCKED with precise reason |
| G-VISUAL | ≥6 shots + ARIA + capture script + FIX-004 + theme/a11y | GREEN | E-14…E-16; CTest lists skips explicitly |
| G-BENCH | fresh 30-rep raw JSON + honest verified counts | GREEN | E-17; 24/24 + 18/24 recorded |
| G-LOCAL | full local build + CTest + cargo + repo gates on final tree | GREEN | E-11…E-13, E-19; MinGW build EXIT=0, CTest EXIT=0 |
| G-README | README ≥350 lines, first screen, annotated screenshots | GREEN | 361 lines, 3 embedded images |
| G-VERSION | 15.0.0 in all sources incl. CITATION/SBOM | GREEN | `VERSION_MANIFEST_PASS base=15.0.0` |
| G-SEO | description/homepage/topics live, social preview or owner action | PARTIAL | E-18; social preview `SEO_OWNER_ACTION` |
| G-RELEASE | tag v15.0.0, stable release, assets + SHA256SUMS | PENDING | after commit + final build |
| G-MAIN | `origin/main == main == release commit` | PENDING | after push |
| G-CLOUD | alias deployment == release commit + HTTP 200 | PENDING | after release |
| G-HONESTY | all blockers/SKIPs visible | GREEN | FAILURES + README + GATES label R-03, B-006, B-007, A1–A3, SKIPs |

## Final repo gate sweep (E-19, before commit)

`git diff --check` 0 · `VERSION_MANIFEST_PASS base=15.0.0` · `DOC_CONSISTENCY_PASS version=15.0.0 tag=v15.0.0` ·
`SECRET_SCAN_PASS (691 tracked files)` · `OPENAPI_PASS (46 paths)` · `SHADER_COVERAGE_PASS 39/39` ·
`ARTIFACT_PASS sha256=b81aa0df8c2de3c1 bytes=7903646` · `BENCH_TABLE_PASS rows=8` ·
`SUPPLY failures=[]` · `UIKEYLESS ok=true` · hcsdllm 20 + 9 checks · mem 12 checks ·
RSI `gate_ok:true` · `PYTHON_HCSUDA_TEST_PASS package_version=15.0.0`.

All measurements are recorded with command, exit code and UTC in `EVIDENCE_INDEX.md`.
