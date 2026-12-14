# V30S Evidence Index

| ID | UTC | Command / source | Exit | Result |
|---|---|---|---|---|
| E-01 | 2026-12-14 | `git status/log/branch`, `gh repo view`, `gh release list` | 0 | Branch `feat/v29-platform-lane` @ `3933d75`; origin/main `08fe43d`; latest release v16.0.2; no open PRs |
| E-02 | 2026-12-14 | `gh run view 48660157365 --log-failed` | 0 | main CI FAILURE: Rust ubuntu link error `undefined symbol: hcsShim*`; Rust windows `cancelled`; all other jobs success |
| E-03 | 2026-12-14 | Hardware probes (Win32 CIM, nvidia-smi, vulkaninfo) | 0 | Xeon E5-1620 4C/8T; 15.93 GiB RAM; Tesla P4 7680MiB TCC cc6.1 + Quadro P400 2048MiB WDDM; C: 78.9 GiB free, D: 851.5 GiB free — HARDWARE_PROBE.md |
| E-04 | 2026-12-14 | Browse/Chrome DuckDuckGo R1–R3 (6 queries, HTTP 200) | 0 | RESEARCH_ROUNDS.md |
| E-05 | 2026-12-14 | `git diff --stat origin/main...HEAD`; `git diff --stat` (worktree) | 0 | Branch: 33 files +1219/-69. Worktree: 10 modified +225/-8, ~45 untracked (V31/V32 plans, ledgers, scripts, screenshots, jni) — classified V30-001, preserved |
| E-06 | 2026-12-14 | `HCSUDA_NO_SHIM_LINK=1 cargo test -p hcsuda-rt --test ffi_smoke` | 0 | `SKIP: hcsuda_shim not linked …` 1 passed(stub) — reproduces hosted-Ubuntu condition without link failure |
| E-07 | 2026-12-14 | `$env:PATH=build\windows-release\Release; cargo test -p hcsuda-rt --test ffi_smoke -- --nocapture` | 0 | `ffi_smoke on commit 3933d75`, `devices=2 first="Quadro P400"`, `ffi_smoke PASS backend=vulkan n=64` |
| E-08 | 2026-12-14 | `cargo test --workspace`; `cargo clippy --workspace --all-targets -- -D warnings`; `cargo fmt --all -- --check` | 0/0/0 | Rust workspace green (clippy emitted only manifest unused-dep warnings for hcsuda-trans, exit 0) |

| E-09 | 2026-12-14 | CTest windows-cpu-only (22) + windows-release (23) | 0/0 | 100% passed; 3 UI tests Skipped each time (never PASS) |
| E-10 | 2026-12-14 | `hcsbench --json --device 0/1 --reps 30 --warmup 5` (windows-release) | 0/0 | Vulkan P400 + CPU Xeon, 24 kernels each verified; `docs/v30s/bench/*-20261214.json`, `BENCHMARKS.md` |
| E-11 | 2026-12-14 | Studio browser (Browse/Edge): Check-my-PC click | 0 | Text: "Ready on Quadro P400. Safe model budget: 1.84 GiB"; screenshot SHA `E1C46971…` |
| E-12 | 2026-12-14 | Studio browser: dQwen curated card | QA-find | `HF_TREE_FAIL … HTTP 502` (no GGUF in repo) → fixed to direct safetensors download in app.js |
| E-13 | 2026-12-14 | Docker: daemon start + CPU run + GPU run | 0 / 0 / 125 | `DOCKER_CPU_OK`; `--gpus all` → `nvml error: unknown error` (blocker) |
| E-14 | 2026-12-14 | Torch CUDA probe (Tesla P4) | 0 | matmul max diff 3.81e-05; vecadd-sum diff 0.125/1M — `docs/v34/CUDA_RE_PROBE.md` |
| E-15 | 2026-12-14 | `hcs_v34_train.py --iterations 240` | 0 | held-out 3.462565 → 1.523570; adapter SHA `2769d55f…` — `docs/v34/TRAINING_RESULT.md` |
| E-16 | 2026-12-14 | Android APK build (icon+res+HfModelDownloader) | 0 | `APK_BUILD_PASS` SHA `63fa29ed…` (debug-signed); browser-tool rebuild pending at ledger time |

Cloud probe 2026-12-14: `https://hcsuda-webgpu-demo.vercel.app` HTTP 200, 25319 B.
