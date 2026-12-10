# V28 Evidence index

| # | UTC | Command / source | Result |
|---|---|---|---|
| E-00 | 20:18Z | websearch ×4 | SWE-bench mechanics, agent benchmarks, dQwen3.5 training, hardened release |
| E-01 | 20:19Z | three explore agents | DLM fixture reality, agent-bench gaps, release/gate state |
| E-02 | 20:19Z | `git rev-parse HEAD origin/main main` | all `cda945f109a60ebd8cabd88f3446afc1325bdca9` |
| E-03 | 20:19Z | `gh release view v15.0.0` | stable, 5 assets, published 19:57:20Z |
| E-04 | 20:19Z | `vercel_get_alias` | `dpl_2Us1UkSZQ12iRtUd6LMYDhedsvGu`, project `prj_sj7sURiAN6jSKyagjjWOIor9eBV9` |
| E-05 | 20:25Z | `glob **/*.gguf`, `glob **/*.safetensors` | 0 files under D:\HCSUDA |
| E-06 | 20:31Z | `python scripts/hcs_dlm_runtime_train.py selftest` | EXIT=0; loss 3.5369→0.4415, reload delta 0, checkpoint `b6b7c500…` |
| E-07 | 20:36Z | `python tools/agent_bench/swe_local.py selftest`; `agent_bench_v2.py selftest` | EXIT=0/0; run_ids `20261210T203733Z-134069b860ad`, `20261210T203736Z-d62d56e2e4ad` |
| E-08 | 20:37Z | `cmake --build build/mingw-cpu`; `ctest --test-dir build/mingw-cpu` | EXIT=0/0; 19/19 targets (16 passed, 3 Skipped) |
| E-09 | 20:40Z | full repo gate sweep | all EXIT=0, see GATES.md |
| E-10 | 20:43Z | two builds with `SOURCE_DATE_EPOCH=1796934000` | hash `7b971527036ca309b9284c25debf2027fe85acc100ae2eb17066302226535ba9` in both builds, 7,910,814 bytes |
