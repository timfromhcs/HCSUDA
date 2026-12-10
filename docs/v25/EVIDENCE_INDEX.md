# V25.3 Evidence index — append-only, exact commands and outputs

> Numbers are measured or attributed. No invented hashes, counts, speeds or exit codes.

| # | UTC | Command / source | Result | Raw path |
|---|---|---|---|---|
| E-000 | 2026-12-10T04:12Z | `nvidia-smi` | Tesla P4 TCC 7680 MiB CC 6.1 driver 582.78 CUDA 13.0; Quadro P400 WDDM 2048 MiB | `docs/v25/evidence/machine-probe.json` |
| E-001…E-010 | 2026-12-10T04:12Z | probes + research (V25.2) | see V25.2 EVIDENCE_INDEX | same |
| E-011 | 2026-12-10T04:48Z | `.venv-cuda-pascal\Scripts\python.exe -c "import sys;print(sys.version)"` | `3.11.9 (tags/v3.11.9…)`; `pip list` = pip 24.0, setuptools 65.5.0 | terminal output |
| E-012 | 2026-12-10T04:50Z | `robocopy C:\...\HCSUDA D:\HCSUDA /E /COPY:DAT /DCOPY:DAT /R:1 /W:1` | exit 1 (success); 2151/2151 files; git status identical | terminal output |
| E-013 | 2026-12-10T04:52Z | `git diff --check` | exit 0 | terminal output |
| E-014 | 2026-12-10T04:52Z | `powershell -File scripts\check-doc-consistency.ps1` | `DOC_CONSISTENCY_PASS version=10.2.0-rc.3 tag=v10.2.0-rc.3 tests=256` | terminal output |
| E-015 | 2026-12-10T04:52Z | `powershell -File scripts\check-secrets.ps1` | `SECRET_SCAN_PASS (613 tracked files)` | terminal output |
| E-016 | 2026-12-10T04:52Z | `powershell -File scripts\check-version-manifest.ps1` | `VERSION_MANIFEST_PASS base=10.2.0 label=10.2.0-rc.3` | terminal output |
| E-017 | 2026-12-10T04:52Z | `powershell -File scripts\check-shader-coverage.ps1` | `SHADER_COVERAGE_PASS shaders=39 build_list=39` | terminal output |
| E-018 | 2026-12-10T04:52Z | `python scripts\check_bench_table.py` | `BENCH_TABLE_PASS rows=8` | terminal output |
| E-019 | 2026-12-10T04:52Z | `python scripts\check_supply_chain.py` | `failures=[] notice_files=6 sbom_components=5 secret_scan_rc=0` | terminal output |
| E-020 | 2026-12-10T04:52Z | `python scripts\hcs_ui_keyless_check.py check` / `python scripts\hcs_rsi2.py --self-test` / `python tests\python\test_hcsuda_py.py` | `ok=true` / `ok=true split=[0.8,0.1,0.1] seed=9501` / `PYTHON_HCSUDA_TEST_PASS` | terminal output |
| E-021 | 2026-12-10T04:54Z | `python scripts\hcs_mem_budget.py selftest` | `checks=12 passed=12 failed=[]`, exit 0 | terminal output |
| E-022 | 2026-12-10T04:57Z | `python tools\hcsdllm\server.py --selftest` | `checks=14 passed=14 failed=[]`, exit 0 (401 on all routes, canvas frames, cancel, 422 memory guard, thermal guard) | terminal output |
| E-023 | 2026-12-10T04:58Z | `python tests\scripts\test_hcsdllm.py` | `checks=9 passed=9 failed=[]`, exit 0 | terminal output |
| E-024 | 2026-12-10T05:00Z | `winget install Microsoft.VisualStudio.2022.BuildTools … --override ...` | installer exit 1602; user is **not** administrator → native build blocked | terminal output |
| E-025 | 2026-12-10T05:00Z | `winget install Kitware.CMake --version 4.4.4 --silent` | `Successfully installed`; binary at `…\WinGet\Packages\Kitware.CMake_…\bin\cmake.exe` | terminal output |
| E-026 | 2026-12-10T05:02Z | 3 additional websearch rounds | Round 4 (two-plane/admission), Round 5 (dLLM canvas/auth), Round 6 (Pascal/thermal/cu126) | V25.3 §3 |
| E-027 | 2026-12-10T05:03Z | GitHub MCP `get_latest_release` | latest = `v10.1.0` (2026-12-04), 9 assets | GitHub MCP |
| E-028 | 2026-12-10T05:03Z | `git tag --points-at HEAD` / `git log v10.2.0-rc.3` | no tag on HEAD; `v10.2.0-rc.3` at `167f00f` | terminal output |

## Not yet produced (do not invent)

- CUDA toolkit/build evidence, llama.cpp sm_61 gencode, `llama-bench` samples.
- Model download SHA-256, any training loss/metric, any real model server launch.
- C++ CTest counts for this branch (blocked by missing MSVC), APK build.
- Cloud deployment READY status, new GitHub release tag.

*Made with love by HCSMedia & timfromhcs.*