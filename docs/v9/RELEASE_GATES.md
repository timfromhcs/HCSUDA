# HCSUDA V9 Release Gates

| Gate | Description | Status |
|---|---|---|
| G0 | Repository truth (versions, claims ledger, limitations, API docs) | Green (`VERSION_MANIFEST_PASS`, `DOC_CONSISTENCY_PASS`, `CLAIMS_LEDGER.md`) |
| G1 | Build reproducibility (`windows-tests`, `cpu-only`, `validation`, `release`, `analyze`, Linux CPU) | Green on `feat/v9-phase0` / V8 baseline |
| G2 | Runtime correctness (ABI, lifecycle, memory cap, concurrency) | Green (`226/228` in `windows-tests`, 2 symlink skips) |
| G3 | Vulkan correctness (Radeon 680M + validation layers) | Green (`windows-validation` zero errors, `225/227`) |
| G4 | Compiler/migration (HCSIR verifier, CUDA source subset, PTX experimental) | Green (`51` compiler/translation tests, `translate_rejects_warp_intrinsics_and_cublas_calls`) |
| G5 | Benchmark validity (raw JSON + reproducible script + `timing_mode: wall_clock_submit_and_wait`) | Green (`radeon680m-2026-12-01-v9.json`, `ryzen7735hs-cpu-2026-12-01-v9.json`) |
| G6 | AI correctness (true 80/10/10 record split + honest `HCSQ8V1` / demo labels) | Green (`eval_v8_models.py` on held-out 10% test records) |
| G7 | UI/UX (`HCSUDA Studio` branding, `hcs_ui_capture`) | Green (`hcs_ui_capture` passed) |
| G8 | REST/MCP (OpenAPI 21 paths, `test_rest_framing.py`, `test_stdio.py`, `test_sdk.py`) | Green (`sdk=1.27.2`) |
| G9 | Packaging & installer (`HCSUDA-Setup-x64.exe`, wheel, SBOM, SHA-256) | Green on V8 baseline; ready for V9.0.0 bump |
| G10 | Supply chain & signing (A1 unsigned; A2 clean VM; A3 Intel/NVIDIA) | Externally Blocked (A1–A3) |
