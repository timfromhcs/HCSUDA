# v13 CONTRACT — done = command + exit 0

| ID | Done when | Check |
|---|---|---|
| C1 | HF client selftest green | `python tools/hcshf/client.py --selftest` exit 0 |
| C2 | Converter manifest green | `python scripts/hcs_convert.py --selftest` exit 0 |
| C3 | Train skeleton green | `python scripts/hcs_train.py --selftest` exit 0 |
| C4 | Agent core green | `python tools/hcsagent/core.py --selftest` exit 0 |
| C5 | Builds | MSVC `windows-cpu-only` + `windows-release` CTest 100% |
| C6 | Version | DOC + VERSION PASS at 13.0.0 |
| C7 | Release | `gh release view v13.0.0` with assets + SHA256SUMS |
| C8 | Cloud | Vercel READY with release commit |
| C9 | README | v13.0.0 + honest blockers |
