# V29 Evidence index

| # | UTC | Command / source | Result |
|---|---|---|---|
| E-01 | 21:02Z | hosted CI run for `700d811` | `hcs_dlm_runtime_train` failed: `ModuleNotFoundError: No module named 'torch'`; `hcs_dlm_runtime_train_test` failed: missing `artifacts/dlm_runtime_train/latest.json` |
| E-02 | 21:04Z | `python scripts/hcs_dlm_runtime_train.py selftest` (system Python, no torch) | re-exec to local venv; torch backend, EXIT=0 |
| E-03 | 21:05Z | `HCS_DLM_RUNTIME_FORCE_STDLIB=1 python scripts/hcs_dlm_runtime_train.py selftest` | backend `python-stdlib`, loss 3.3920854477369553 → 2.1436842053951772, checkpoint `719677a7…`, EXIT=0 |
| E-04 | 21:05Z | `python scripts/hcs_dlm_runtime_train_test.py` | `DLM_RUNTIME_TRAIN_TEST_PASS`, EXIT=0 |
| E-05 | 21:06Z | `cmake --build build/mingw-cpu`; `ctest --test-dir build/mingw-cpu` with forced stdlib | BUILD EXIT=0, CTEST EXIT=0, 19/19 targets (16 passed, 3 Skipped) |
| E-06 | 21:20Z | hosted Linux CI on `a415c53` | `sudo apt-get update -qq && sudo apt-get install -y -qq cmake ninja-build g++` failed: `E: Unable to locate package cmake`, exit 100 |
| E-07 | 21:21Z | fix in `.github/workflows/ci.yml:92-99` | toolchain install now runs only when `cmake`, `ninja` or `g++` are missing, then verifies versions |
