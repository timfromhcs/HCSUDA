# V5 engineering session

- Date: 2026-12-01, Europe/Berlin.
- Branch: `codex/v5-foundations`. Baseline: `592fe65655d537fb8c626ee48156524d96ee9d68`.
- Charter: owner-supplied `AGENTSv5stable.md` in the workspace. Its scratchpad reference in §0.1 resolves to §22. The tracked `AGENTS.md` remains the active repository policy.
- Objective: execute the V5 waves, starting with V4 evidence and shared runtime correctness.
- Current wave: 2 compiler and API/MCP. Wave 1 delivered the validated runtime hardening slice in `3d291ba`. Heap-pressure handling, descriptor-pool exhaustion/reclamation and the full capability/ABI matrix still need dedicated validation. See [test evidence](TEST_EVIDENCE.md) and [external gates](OPEN_QUESTIONS.md).
- Resume: `git switch codex/v5-foundations`, read this checkpoint, then run `python tests/mcp/test_stdio.py build/windows-tests/RelWithDebInfo/hcsbridge-mcp.exe` after rebuilding. Use Python SDK 2.3.0 with `tests/mcp/test_sdk.py` for dual-era interoperability.
- Optional bounded local worker: `pwsh -NoProfile -File scripts/agent-session.ps1 -Profile windows-tests -ExitWhenIdle`. It uses the existing build lock and stop file and writes `logs/agent-session-windows-tests.json` plus an event log.

## Plan reconciliation

- `MASTERPLAN_V4_STABLE`, `PLAN_NEXT_STABLE`, `PLAN_NEXT_CYCLE`, and the release readiness kit govern V4 GA. The released artifact is `v4.0.0-rc.2`, at `3d9516f`; the baseline is three commits later. A1–A3 still govern publication.
- `PLAN_V5_MULTIMODAL` remains the detailed milestone plan. V5.1 and V5.2 map to charter Wave 4, V5.3 to Wave 5, V5.4 to Wave 6, and V5.5 to Waves 8–9. Wave 6's CLT and activated LoRA still need independent correctness evidence.
- `PLAN_V4_UNIFIED` and `PLAN_V3_STABLE` provide historical requirements for wheel distribution, interpretability, training and Studio. Current wheel, training and browser-demo evidence is narrower than several design tables.
- `PLAN_BINARY_MIGRATION`, `PLAN_NEXT_FRONT_2026` and `FULL_CUDA_BRIDGE_PLAN` inform Wave 2. Source translation has 13 documented forms. The binary inspector reports metadata, and the textual PTX subset is experimental.
- `HDD_RAM_QUANT_BUFFER_PLAN` and `TRAIN_TO_SERVER_ROADMAP` inform Waves 3 and 6. The bounded HDD buffer, external adapters and prototype training have separate validation boundaries.
- `PLAN_WEB_EXPANSION` tracks the standalone web demo. The native Studio and external adapter execution require independent evidence.
- `HANDOFF_PLAN`, `LIMITLESS_WORK_PLAN` and `ROADMAP_WAVES` describe earlier gates and coordination. Use the current V4/V5 gate records for release status.

## Code, tests, documentation and claim gaps

- Main and remote agreed at baseline; no tracked diff. The only initial local file was the owner charter. The historical agent branch contributes no commits ahead of main.
- The nested stable-gate file is `docs/release/STABLE_GATE_STATUS.md`. The V4 masterplan's section 0 records an older commit and older counts. Hosted CI run 46534137958 is evidence for the baseline, while the older wheel run applies to `0137462`.
- MCP implements the `2025-11-25` stdio revision. Wave 2 needs an ADR and protocol/transport conformance before any `2026-07-28` claim.
- Existing compute tests cover 25 shaders. Runtime review found missing per-axis Vulkan dispatch bounds and incomplete SPIR-V physical-layout checks. Test these at the library boundary before changing broader capabilities.
- The checked installer is the published unsigned RC asset. A fresh candidate from the baseline is a separate artifact and needs its own checksum, recorded revision and gate evidence.
- The reference system has an AMD Radeon 680M. The NVIDIA CUDA trace/benchmark evidence covers a different workload from the HCSUDA Vulkan gate. Intel and NVIDIA Vulkan validation remain open.

## Next bounded work

1. Complete Wave 2 with the upstream MCP conformance suite, then an opt-in Streamable HTTP binding with Origin and metadata checks. Extend HCSPORT differential fixtures and write the job-service ADR before adding REST job routes.
2. Qualify the Wave 3 model manifest and the pinned external adapter on CPU and Vulkan under a measured resource cap. The existing SmolLM2 smoke proves generation occurred and exposes a quality failure to reproduce with a suitable instruct model.
3. Keep the remaining multilayer training, image/video/audio and remote worker milestones open until their model licenses, runtime bounds and output-quality gates are verified.
