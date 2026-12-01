# HCSUDA V9 Architecture Decision Records (ADRs)

## ADR-V9-001: Preserve V1–V8 History and Adopt `AGENTSv9.md` as Active Contract
- **Date:** 2026-12-01
- **Status:** Accepted
- **Decision:** Keep V1–V8 masterplans and scratchpads intact as historical artifacts; execute all V9 work on dedicated feature branches (`feat/v9-*`) under `AGENTSv9.md` single-agent sequential rules.

## ADR-V9-002: Distinguish `HCSQ8V1` Tensor-Wise INT8 Demo Format from GGUF `Q8_0`
- **Date:** 2026-12-01
- **Status:** Accepted
- **Decision:** Label `HCSQ8V1` explicitly as a custom tensor-wise symmetric INT8 demo format (`magic="HCSQ8V1\0"`, per-tensor `f32` scale + `int8` payload) rather than GGUF `Q8_0` (32-element block quantization with `f16` delta).
