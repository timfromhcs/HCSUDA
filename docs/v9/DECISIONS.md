# HCSUDA V9 Architecture Decision Records (ADRs)

## ADR-V9-001: Preserve V1–V8 History and Adopt the V9 Contract
- **Date:** 2026-12-01
- **Status:** Accepted
- **Decision:** Keep V1–V8 masterplans and scratchpads intact as historical artifacts; execute all V9 work on dedicated feature branches (`feat/v9-*`) under the V9 single-agent sequential rules. `AGENTS.md` is the active contract loaded by agents; `AGENTSv9.md` is the ratification snapshot of the agreed contract.

## ADR-V9-002: Distinguish `HCSQ8V1` Tensor-Wise INT8 Demo Format from GGUF `Q8_0`
- **Date:** 2026-12-01
- **Status:** Accepted
- **Decision:** Label `HCSQ8V1` explicitly as a custom tensor-wise symmetric INT8 demo format (`magic="HCSQ8V1\0"`, per-tensor `f32` scale + `int8` payload) rather than GGUF `Q8_0` (32-element block quantization with `f16` delta).

## ADR-V9-003: Commit-Linked Test Evidence and Honest Release Tier
- **Date:** 2026-12-01
- **Status:** Accepted
- **Decision:** Store verified CTest logs under `artifacts/v9/<commit>/tests/` and index them from `EVIDENCE_INDEX.md`. Keep `v9.0.0-rc.1` as the release tier while A1 (signing), A2 (clean VM) and A3 (Intel/NVIDIA hardware) are unresolved; do not convert partial G11–G13 rows into green gates without evidence.

## ADR-V9-004: Kernel contract manifests as versioned JSON fixtures
- **Date:** 2026-12-01
- **Status:** Accepted
- **Decision:** Store one machine-readable JSON contract per stable kernel under `tests/fixtures/kernels/` with `schema_version`, id, status, semantics, dtype/shape, tolerances, dispatch size, backend coverage, test IDs, benchmark paths and known limits. A C++ test ties the manifest to the live `hcsEnumerateKernels` registry so drift fails closed. Start with `vecadd_f32`; do not infer stability for unmanifested kernels. Extended in `V9-039` to `reduce_sum_f32` (chunk-local reduction) and `matmul_f32` (16x16 tiled GEMM) using the same schema and registry cross-check.
