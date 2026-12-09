# ADR-DLM-007 — Efficient abliterated GGUF as local teacher (owner instruction 2026-12-09T14:56Z)

- **Status:** accepted. Owner: "teacher efficient gguf abliterated".
- **Decision:** for local work, the frozen teacher is `lukey03/Qwen3.5-9B-abliterated-GGUF` @ `dac35c6385d79a6a9fe113d7a3b730348791d37f`, text Q4_K_M (5,627,044,704 B, LFS SHA-256 `dba64d0e5cce0739e27535ee0a6b75249eb8006ce8b2d6c060e20750035c4695`). It is the efficient quantized derivative of `lukey03/Qwen3.5-9B-abliterated` (Safetensors/BF16, Apache-2.0).
- **Consequence:** the 17.9 GB Safetensors canonical copy is deferred, not denied. A Q4_K_M teacher changes the target distribution relative to BF16; every teacher-produced target must record quant `Q4_K_M` and this revision. No claim of BF16-equivalent teacher logits.
- **Student remains** `Qwen/Qwen3.5-0.8B-Base` @ `dc7cdfe2…`, with local config-level architecture inventory recorded in `ARCHITECTURE_INVENTORY.md`.
- **Gates:** GGUF header + full tensor table + local SHA-256 before the AR baseline (DLM-004); vision GGUF is a separate later artifact, not part of the text DLM.
