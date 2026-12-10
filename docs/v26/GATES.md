# V26 Gates — measured on the final tree (2026-12-10T17:40Z)

Legend: `GREEN` measured with exact command and exit 0 / `PARTIAL` named gap / `PENDING` not started / `BLOCKED` precise blocker / `SKIP` never `PASS`.

| Gate | Requirement | Status | Evidence / blocker |
|---|---|---|---|
| G-REC | W1–W12 reconciled, SSOT consistent | GREEN | `docs/v26/STATUS.md` ledger; DLM/V25/PROOFS/RELEASE_HISTORY/Cargo/SBOM updated; `git diff --check` EXIT=0 |
| G-FIX | MinGW `hcs_unit` green, regression red→green | GREEN | E-10/E-11 → E-13: 279 passed / 4 skipped / 0 failed of 283, EXIT=0 |
| G-VERIFY | Repo gates measured after all edits | GREEN* | see measured table below; one default-path artifact blocker |
| G-BUILD | full local build + CTest | GREEN (MinGW) / SKIP (MSVC this session) | E-16 EXIT=0 full build; E-17 15/15 CTest; MSVC `cl` not in PATH → historical logs only |
| G-RELEASE | new release with assets after G-BUILD | PENDING / OWNER | no release authorisation in this work item |
| G-MAIN | `origin/main == main == release commit` | PENDING / OWNER | no merge/push authorisation; don't move the stale local `main` ref |
| G-CLOUD | Vercel READY + alias == release commit + HTTP 200 | PENDING / OWNER | no deploy authorisation; historical v14 deploy not claimed as new |
| G-README | README + SSOT + release notes + SBOM synchronised | GREEN | REC-001/004 + BENCH_TABLE_PASS rows=8; V26 plan linked from AGENTS.md |
| G-HONESTY | A1/A2/A3, B-006/B-007, Q-NEW-01 visible | GREEN | `docs/v26/FAILURES.md`, `docs/v26/MASTERPLAN_SELF_HEALING_LOOP_V26.md` §5/§14 |

## Measured repo gates (verbatim last line, EXIT)

| Command | Result | EXIT |
|---|---|---|
| `git diff --check` | clean | 0 |
| `powershell -File scripts/check-secrets.ps1` | `SECRET_SCAN_PASS (677 tracked files)` | 0 |
| `powershell -File scripts/check-openapi.ps1` | `OPENAPI_PASS (46 paths, 8 required endpoints)` | 0 |
| `powershell -File scripts/check-doc-consistency.ps1` | `DOC_CONSISTENCY_PASS version=14.0.0 tag=v14.0.0 tests=256 C++ tests passed, 0 failed` | 0 |
| `powershell -File scripts/check-shader-coverage.ps1` | `SHADER_COVERAGE_PASS shaders=39 build_list=39` | 0 |
| `powershell -File scripts/check-version-manifest.ps1` | `VERSION_MANIFEST_PASS base=14.0.0 label=14.0.0 pyproject=14.0.0 cmake_bare=14.0.0` | 0 |
| `powershell -File scripts/check-artifact.ps1 -Exe build/mingw-cpu/HCSUDA-Setup-x64.exe` | `ARTIFACT_PASS sha256=c4864900033e674e bytes=7900574 imports_checked=False` | 0 |
| `powershell -File scripts/check-artifact.ps1` (default path) | `artifact not found: artifacts/HCSUDA-Setup-x64.exe` | 1 → BLOCKED |
| `python scripts/check_bench_table.py` | `BENCH_TABLE_PASS rows=8` | 0 |
| `python scripts/check_supply_chain.py` | `{"failures": [], "notice_files": 6, "sbom_components": 5, "secret_scan_rc": 0, ...}` | 0 |
| `python scripts/hcs_ui_keyless_check.py check` | `"ok": true` | 0 |
| `python tools/hcsdllm/server.py --selftest` | `"failed": []` (20 checks) | 0 |
| `python tests/scripts/test_hcsdllm.py` | `"failed": []` (9 checks) | 0 |
| `python scripts/hcs_mem_budget.py selftest` | `"failed": []` (12 checks) | 0 |
| `python scripts/hcs_rsi2.py --self-test` | `"gate_ok": true, "ok": true, splits [0.8,0.1,0.1], seed 9501` | 0 |
| `python tests/python/test_hcsuda_py.py` | `PYTHON_HCSUDA_TEST_PASS package_version=14.0.0 native_loaded=False` | 0 |
| `ctest --test-dir build/mingw-cpu --output-on-failure` | `100% tests passed out of 15` | 0 |
| `hcs_tests.exe` (MSYS2 PATH) | `279 tests passed, 4 skipped, 0 failed (283 selected)` | 0 |

**Not honest to hide:** the default-path `artifacts/HCSUDA-Setup-x64.exe` does not exist in this workspace; the freshly built MinGW installer passes the gate when the path is passed explicitly. No release asset was created or published.

*Made with love by HCSMedia & timfromhcs.*
