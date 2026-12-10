# V25.3 Gates — measured, not claimed

> Legend: `GREEN` evidence on disk / `PARTIAL` named gap / `PENDING` not started / `BLOCKED` precise blocker / `SKIP` never `PASS`.

| Gate | Requirement | Status | Evidence / blocker |
|---|---|---|---|
| G00 | Ledger files + research + plan | GREEN | 5 V25.2 ledgers + V25.3 plan (~695 lines) + OPEN_QUESTIONS |
| G01 | Machine probe evidence | GREEN | `docs/v25/evidence/machine-probe.json` |
| G02 | Python 3.11 venv | GREEN | `.venv-cuda-pascal` = 3.11.9 (E-011) |
| G03 | CUDA 12.9 toolkit | BLOCKED | not installed; no admin for system installs |
| G04 | CMake + MSVC | PARTIAL | CMake 4.4.4 installed; MSVC installer exit 1602 (no admin) |
| G05 | torch 2.7.1+cu126 real GPU op | PENDING | T-004 |
| G06 | compute_cap == (6,1) | PENDING | T-005 |
| G07 | SBOM pins | PARTIAL | existing SBOM green; V25.3 pins not yet added |
| G10 | Memory ledger selftest 12 cases | GREEN | 12/12 passed |
| G11 | dry-run rejection + cap | GREEN | `hcsdllm` memory guard 422 (E-020) |
| G12 | thermal guard | GREEN | `thermal_probe(85)` → allowed=false (E-020) |
| G20 | llama.cpp sm_61 build | BLOCKED | no CUDA/MSVC toolchain |
| G21 | CPU↔CUDA tiny parity | PENDING | C-001 |
| G22 | PTX sm_61 allowlist + parity | PENDING | C-004/C-005 |
| G23 | no always-success stubs | PENDING | C-006 |
| G30 | dLLM contract fixtures | GREEN | hcsdllm 14/14 + test_hcsdllm 9/9 |
| G31 | dLLM canvas + synthetic truth | GREEN | canvas fragment + selftest |
| G40 | RSI gates honest | PARTIAL | baseline green; Two-Plane/protected replay pending |
| G50 | UI a11y 22 + E2E new workflows | PARTIAL | existing UI gates green; new Model-Hub workflows pending |
| G60 | doc consistency single source | GREEN | DOC_CONSISTENCY_PASS + VERSION_MANIFEST_PASS |
| G70 | `git diff --check` on final tree | GREEN | exit 0 |
| GH-007 | Vulkan full-model / 9B halt | BLOCKED (inherited) | no retry, no owner approval on this plan |
| GH-REL | local native build | BLOCKED | MSVC exit 1602, no admin → `TOOLCHAIN_MISSING` |
| GH-REL2 | python wheel | GREEN | `PYTHON_HCSUDA_TEST_PASS` (wheel build pending in REL-004) |
| GH-REL3 | new GitHub release | PENDING | REL-005 |
| GH-REL4 | cloud release | PENDING | REL-006 |
| GH-REL5 | README current | PENDING | REL-007 |

*Made with love by HCSMedia & timfromhcs.*