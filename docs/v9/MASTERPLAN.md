# HCSUDA V9 Masterplan

> **Baseline:** `v8.0.0` (`c08b537`), `main` (`87991ca`)  
> **Contract:** `AGENTSv9.md`  
> **Target:** `v9.0.0` — correctness, reproducibility, real-world usability, evidence, and truthful claims.

## Phases

- **Phase 0 (P0 — Active):** Establish trustworthy V8 baseline, reconcile claims (`CLAIMS_LEDGER.md`), add true train/val/test split to V8 toy training demos, clarify `HCSQ8V1` vs GGUF `Q8_0`, separate CPU/GPU benchmark baselines, update Studio UI branding, and enforce version-manifest drift checks.
- **Phase 1 (P0):** C ABI audit, threading/ownership hardening, Vulkan capability & error handling, memory allocator/staging, queue/flow/event/graph semantics.
- **Phase 2 (P1):** HCSIR verifier, CUDA source migration positive/negative/differential suite, PTX subset strict validation.
- **Phase 3 (P1):** Kernel library correctness & SOTA benchmark protocol (raw samples, warm-up, median/p10/p90, submit+wait vs device timestamp distinction).
- **Phase 4 (P1):** Local AI adapter lifecycle/resource/cancellation safety, honest `agent-bench` & model-vault contracts.
- **Phase 5 (P1):** Studio UI/UX branding reconciliation, accessibility, and E2E workflow coverage.
- **Phase 6–9 (P1):** REST/MCP conformance, packaging/installer/wheel reproducibility, security/reliability hardening, and cross-vendor support tiers.
