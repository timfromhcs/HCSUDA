# HCSUDA V9 Masterplan

> **Baseline:** `v8.0.0` (`c08b537`), former `main` (`87991ca`).
> **Current:** `feat/v9-hardening` @ `d4aae3e`, `v9.0.0-rc.1` (2026-12-01).
> **Active contract:** `AGENTS.md` (ratification snapshot: `AGENTSv9.md`).
> **Target:** `v9.0.0` — correctness, reproducibility, real-world usability, evidence, and truthful claims.

> **V9.5 Continuation:** See [V9.5 SOTA Masterplan](../v9.5/MASTERPLAN.md) (`V9.5-001`..`V9.5-015`, Waves 3–5) for the active `9.5.0` release roadmap covering live Vulkan/CPU shaders, SOTA Silicon-Valley Studio UI (`EN/DE/FR`), Agent IDE + SSE/Context/Sequential Thinking/System-One JEV, Train & RSI tab, VLM Sorter, SD-Turbo Prompter & Student Distillation, SHWTY Mobile LAN Android APK, dual CPU/Vulkan installers, clean README, and `main` GitHub Release.

## Phases

- **Phase 0 (P0 — Completed, `d4aae3e`):** Trustworthy V8 baseline, claims ledger, true record-level train/val/test split, `HCSQ8V1` vs GGUF `Q8_0` distinction, separate CPU/GPU baselines, Studio branding and version-manifest drift checks.
- **Phase 1 (P0 — Completed for verified scope, `6328ddb`/`2c409c6`):** C ABI null/struct-size and context-isolation tests, bounded memory-cap churn, Vulkan validation lane.
- **Phase 2 (P1 — Completed for tested subset, `c958cfb`):** Warp-intrinsic and cuBLAS fail-closed translation tests; PTX import remains experimental.
- **Phase 3 (P1 — Completed for stored baselines, `9ed4e1a`):** `timing_mode: wall_clock_submit_and_wait` metadata and V9 Radeon 680M/CPU baselines; device-timestamp timing is not claimed.
- **Phase 4 (P1 — Completed for labelled demos, `9129329`):** AI adapters, REST/MCP/SDK contracts and honest toy-model labels.
- **Phase 5 (P1 — Partial, `1770a45`):** Studio branding and live CTest capture pass; versioned screenshot gallery and full accessibility sweep are open under G13.
- **Phase 6–9 (P1 — Partial, `4e7af43`/`d4aae3e`):** REST/MCP loopback contracts, installer/wheel upgrade and SBOM verified; signing (A1), clean VM (A2) and physical Intel/NVIDIA (A3) remain external gates.
- **V9-028 (2026-12-01, `feat/v9-hardening`):** Reconcile V9 control documents with re-verified test counts and checkpoints; no release tag changed.
