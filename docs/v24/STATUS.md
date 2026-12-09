# V24 STATUS — HISTORICAL / SUPERSEDED (2026-12-09)

> Active plan is now `MODEL_TO_DIFFUSION.md` (V25 DLM addendum); see `docs/dlm/STATUS.md`.
> This file is retained as the baseline/research record only.

## Original status below

## Checkpoint (2026-12-09)

```text
UTC timestamp: 2026-12-09T14:12Z
Local timestamp/timezone: 2026-12-09 15:12 CET (Europe/Berlin)
Branch: feat/v24-model-factory-dlm-diffusion (created from main @ b64deb0)
HEAD SHA: b64deb0ceb365ec0c4f34d5db2835c39e9875057 (no V24 commit yet)
Active work item: V24-002 download+verify (owner consent granted 2026-12-09T14:14Z);
               V24-003 CPU build in progress in parallel (I/O only, no repo mutation)
Files changed: AGENTS.md (V9 preserved -> docs/historical/AGENTS_V9.md),
               docs/historical/AGENTS_V23.md, docs/v24/AGENTS_V24_ORIGINAL.md,
               docs/v24/{DECISIONS,MODEL_CONTRACT,STATUS,FAILURES,EVIDENCE_INDEX,
               RELEASE_GATES,RESEARCH_ROUND_*,BENCHMARK_PROTOCOL}.md
Commands executed: git status --short --branch; git log -8 --oneline --decorate;
                   git rev-parse HEAD; git remote -v; git submodule status;
                   ctest --preset windows-tests --output-on-failure;
                   cargo test --workspace; cargo fmt --all -- --check;
                   cargo clippy --workspace --all-targets -- -D warnings;
                   hcsdoctor --json (artifacts/package/hcsdoctor.exe);
                   CIM/Win32 hardware + volume probe
Exit codes: 0 for all recorded commands
Tests selected/passed/skipped/failed: CTest 8/8 passed, 0 skipped, 0 failed
                   (hcs_unit 41.10 s, agent_bench_selftest 1.86 s, c_abi_smoke 0.18 s,
                    ui_capture 3.80 s, ui_a11y 1.74 s, ui_keyboard 4.36 s,
                    ui_routes 5.16 s, ui_e2e 5.46 s; total 63.90 s);
                   Rust workspace tests passed; cargo fmt check 0; clippy -D warnings 0
Hardware + OS + driver: Ryzen 7 7735HS, 8 cores/16 threads AVX2/FMA;
                   19.79 GB physical RAM (7.30 GB free at probe);
                   AMD Radeon(TM) Graphics (RDNA2 iGPU), Vulkan 1.4.315,
                   driver 8388961, heap 10,034,741,248 B, budget 9,533,003,568 B,
                   subgroup 64; Windows 11 Pro build 26300; MSVC 2022 / Ninja
Model ID/revision/quant: mradermacher/DeepSeek-V4-Pro-Qwen3.5-9B-UNCENSORED-heretic-GGUF
                   @ a713868aa6cd2df2225dee8f77d1b8b07414d742, Q4_K_M (NOT downloaded)
llama.cpp SHA/build flags: b13099 @ 6668410446f992b372f645730ba25ec98c2439ea (MIT),
                   CPU-only lane configuring/building; Vulkan lane pending
Backend/offload/MTP/Vision: none active; no inference process launched
Disk/mmap/lazy/cache state: D: USB 500 GB NTFS, 79,844,532,224 B free; no model mapped
Raw evidence paths: docs/v24/evidence/hardware_profile_redacted.json,
                   docs/v24/evidence/baseline_2026-12-09.md
Known regressions: pre-existing dirty tests/unit/test_ir_vulkan.cpp (+71/-2), owner work,
                   out of scope, never overwritten. Host free RAM (7.3 GB) constrains
                   concurrent builds/tests; do not parallelise heavy jobs.
Next single action: V24-002 — obtain explicit download consent, then download+verify
                   Q4_K_M + mmproj-f16 with existing downloader.
```

## Phase ledger

| Phase | Status | Evidence / blocker |
|---|---|---|
| V24-000 baseline + contract | COMPLETE (uncommitted) | baseline evidence file; old contracts preserved; feature branch created |
| V24-001 research freeze + ADRs | COMPLETE (uncommitted) | three research docs + 5 ADRs; 5 primary sources re-fetched live |
| V24-002 download + verify | IN PROGRESS | consent granted; Q4_K_M downloading via existing downloader with SHA check; mmproj queued |
| V24-003 llama.cpp AR/lazy/vision/MTP | IN PROGRESS (build lane only) | CPU-only build at pinned `6668410`; no load/inference yet |
| V24-004..V24-019 | PENDING | dependency-ordered; no claims made |

## Execution rules

- One active mutation at a time; do not start a later phase while an earlier gate is open.
- Every checkpoint needs exact commands, exit codes and artifact paths. `SKIP` is never `PASS`.
- Record external blockers in `FAILURES.md` precisely; continue independent safe work.
- Commit is owner-controlled: changes are staged in the working tree only until the owner requests a commit/PR.
