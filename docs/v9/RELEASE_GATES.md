# HCSUDA V9 Release Gates

> **Snapshot:** 2026-12-02, branch `feat/v10-rc2-hardening`, identity `v10.0.0-rc.2` (atop `main` `fffbded`).
> **Evidence commands:** `cmake --build --preset windows-tests --parallel 4`,
> `ctest --preset windows-tests --output-on-failure`, and the same pair for
> `windows-validation` / `windows-cpu-only` / `windows-release`; `windows-analyze` build only.
> **Active contract:** `AGENTS.md`; `AGENTSv9.md` is the labelled ratification snapshot (ADR-V9-001).
>
> **V12 working-tree note (2026-12-04):** branch `codex/v12` atop `4845b93` adds the V11/V12
> inference capability and evidence work. Re-verified locally: `windows-tests` `7/7` CTest and
> `248/251` unit tests, 37/37 live OpenAPI paths, Python/native adapter contract parity,
> LoopCD candidate fail-closed, 7 V11/V12 Python suites, version/doc/OpenAPI/secret/benchmark/
> ABI/supply-chain gates. No stable tag and no new release artifact; A1–A3 stay open.

| Gate | Description | Status |
|---|---|---|
| G0 | Repository truth (versions, claims ledger, limitations, API docs) | Green after V9-028: version manifest and test counts reconciled across README, `AGENT_STATUS`, `TEST_MATRIX`, `STABLE_GATE_STATUS`, `CLAIMS_LEDGER`; `git diff --check` clean |
| G1 | Build reproducibility (`windows-tests`, `cpu-only`, `validation`, `release`, `analyze`, Linux CPU) | Green on `10.0.0-rc.2`: `windows-tests` (7/7, `247/250`), `windows-validation` (7/7, `247/250`), `windows-release` (7/7), `windows-analyze` via `ctest -C Debug` (7/7, `247/250`) with zero compiler warnings; `windows-cpu-only` (7/7, `216/245`); `linux-cpu` in Ubuntu WSL at **2/2** CTest (`219/245`, GCC 15.2.0) |
| G2 | Runtime correctness (ABI, lifecycle, memory cap, concurrency) | Green (`10.0.0-rc.1`): `247 passed, 3 skipped, 0 failed (250 selected)` in `windows-tests` (7/7 CTest); strict C11 consumer (`hcs_c_abi_smoke`) + 39-symbol manifest gate (`check_c_abi_manifest.py`) pass; `HCS_E_DEVICE_LOST` context invalidation, stale-handle rejection & clean re-init verified; includes 60 MiB churn under 8 MiB cap; **26** built-in kernels (**25/25** compute manifests + `plasma_rgba_u32`); fail-closed adapter & bounded TTS/STT timeout (`INF-04`/`INF-05`) verified; model-vault `..` traversal fixture passes, symlink fixture skipped on this filesystem |
| G3 | Vulkan correctness (Radeon 680M + validation layers) | Green on AMD Radeon 680M / Vulkan 1.4.315 with `VK_LAYER_KHRONOS_validation`; zero new validation errors; no Intel/NVIDIA evidence (A3) |
| G4 | Compiler/migration (HCSIR verifier, CUDA source subset, PTX experimental) | Green for tested subset; `translate_rejects_warp_intrinsics_and_cublas_calls` and `translate_rejects_unsupported_source_outside_kernel` fail closed with a positive control; `ir_negative_diagnostics_carry_source_lines` verifies line+reason for nine malformed IR cases; PTX remains `experimental` |
| G5 | Benchmark validity (raw JSON + reproducible script + `timing_mode: wall_clock_submit_and_wait`) | Green: `V9-051` regenerated the V9 table from raw JSON, corrected stale V8 README numbers and the CPU/Vulkan speedup label; `BENCH_TABLE_PASS rows=8`; submit+wait timing is not labelled as device timestamp time |
| G6 | AI correctness (true 80/10/10 record split + honest `HCSQ8V1` / demo labels) | Green for labelled demos and held-out record split; no general-purpose LLM/image generator claim |
| G7 | UI/UX (`HCSUDA Studio` branding, `hcs_ui_capture`) | Partial: live capture, a11y DOM/contrast (`hcs_ui_a11y`), 40-Tab keyboard traversal (`hcs_ui_keyboard`), 9-tab route sweep (`hcs_ui_routes`), 10 interactive browser E2E workflows incl. 200%-zoom (640x400@2x) and 390x844 mobile emulation reflow (`hcs_ui_e2e`) all pass; live NVDA/Narrator screen-reader check remains open |
| G8 | REST/MCP (OpenAPI 34 paths, framing/stdio/SDK tests) | Green for loopback HTTP across all 34/34 OpenAPI routes (`OPENAPI_LIVE_ROUTES_PASS covered=34/34`, `MCP_HTTP_LOCAL_CLIENT_PASS`, `UDP_DISCOVERY_PASS`) and MCP stdio with official SDK 1.27.2 (12 tools); official SDK over the experimental local-HTTP transport remains `SKIP` because it cannot negotiate the custom 2026-07-28 header protocol — do not report SDK HTTP conformance; no external suite claim |
| G9 | Packaging & installer (`HCSUDA-v10.0.0-Setup-x64-*.exe`, wheel, APK, SBOM, SHA-256) | Green for unsigned `10.0.0-rc.2` artifacts and sandbox tests; `hcsuda-10.0.0rc2-py3-none-any.whl` smoke passed (`native_loaded=False`, honest METADATA); both Vulkan and CPU installers pass `test_setup_exe.ps1` (preserving user data, leaving `vulkan-1.dll` hash unchanged); `SHWTY-Mobile-v10.0.0.apk` debug-signed & verified; signing remains blocked (A1) |
| G10 | Supply chain & signing (A1 unsigned; A2 clean VM; A3 Intel/NVIDIA) | Non-signature checks green: secret scan 311 files, artifact SHA-256/import scan, SBOM 5 components, notices present, no tracked model weights after `V9-045` (only `webgpu-demo/kernel.wasm` allowed). Signing is still externally blocked (A1–A3); never mark as green without owner evidence |
| G11 | Hardware matrix | Partial: Windows/AMD UMA + CPU verified; AMD discrete, Intel and NVIDIA unverified/externally blocked (A3) |
| G12 | Reliability (soak, cancel/recovery, bounded resources) | Partial: `V9-042` bounded local API soak, 60 MiB churn test, `V9-043` cancel check (`202` -> `cancelled`, 0 orphans), `V9-058` `HCS_E_DEVICE_LOST` recovery, and `tests/reliability/check_crash_recovery.py` abrupt kill + corrupt `.tmp` settings recovery (`CRASH_RECOVERY_PASS`, 0 orphans) all pass; multi-vendor hardware loss remains open (A3) |
| G13 | Documentation/evidence | Partial: benchmarks/index current; V10 9-tab `1280x800`, 200%-zoom `640x400`, and mobile `390x844` screenshots + interactive E2E JSON versioned under `docs/screenshots/v10/`; live screen-reader evidence still open |

A `v9.0.0` / `v10.0.0` **Stable** tag requires owner sign-off or a documented exception for A1–A3;
`v10.0.0-rc.2` may be shipped with these gates open and visible.
