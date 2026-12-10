# V29 Failures

| ID | Status | Details |
|---|---|---|
| CI-TORCH-MISSING | RESOLVED | Hosted runner Python 3.14.10 has no torch; stdlib fallback now runs a real masked-diffusion optimizer step |
| TEST-ORDER | RESOLVED | `hcs_dlm_runtime_train_test` depends on `hcs_dlm_runtime_train` in CMake; with fallback the result JSON always exists |
| CI-LINUX-APT | RESOLVED | Ubuntu runner apt lookup failed; CI now uses preinstalled cmake/ninja/g++ and only installs if missing |
| B-007 / B-006 / R-03 / A1-A3 | OPEN | inherited, unchanged by this patch |
