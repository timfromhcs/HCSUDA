# HCSUDA V9 Release Gates

| Gate | Description | Status |
|---|---|---|
| G0 | Repository truth (versions, claims ledger, limitations, API docs) | In Progress (Phase 0) |
| G1 | Build reproducibility (`windows-tests`, `cpu-only`, `validation`, `release`, `analyze`, Linux CPU) | Green on V8 baseline |
| G2 | Runtime correctness (ABI, lifecycle, memory cap, concurrency) | Green on V8 baseline |
| G3 | Vulkan correctness (Radeon 680M + validation layers) | Green on V8 baseline |
| G5 | Benchmark validity (raw JSON + reproducible script + honest timing labels) | In Progress (Phase 0) |
| G6 | AI correctness (true train/val/test split + honest `HCSQ8V1` / demo labels) | In Progress (Phase 0) |
| G9 | Packaging & installer (`HCSUDA-Setup-x64.exe`, wheel, SBOM, SHA-256) | Green on V8 baseline |
| G10 | Supply chain & signing (A1 unsigned; A2 clean VM; A3 Intel/NVIDIA) | Externally Blocked (A1–A3) |
