# DLM-017 Vulkan operator parity ledger (2026-12-09)

Every DLM Vulkan operator must have a deterministic CPU oracle and a differential test before use. `hcsdlm` implements this via `hcsProgramCreateSpirv` on the pinned HCSUDA C ABI; it does not register built-in kernels and does not add a second transformer runtime.

| Operator | Shader | CPU oracle | Differential evidence | Status |
|---|---|---|---|---|
| corruption mask | `dlm_corrupt.comp` | `hcs_dlm_reference.py`, `hcsuda-dlm` | `hcsdlm verify` exact int match (n=191) | GREEN (tiny bounded) |
| masked cross-entropy + grad | `dlm_masked_ce.comp` | same fixtures | `hcsdlm train` float tolerance (n=37, V=24) | GREEN (tiny bounded) |
| denoise / remask step | `dlm_denoise.comp` | same fixtures | `hcsdlm infer` exact state match (n=71, V=19) | GREEN (tiny bounded) |
| LoRA SGD delta | `dlm_sgd.comp` | same fixtures | `hcsdlm train` float tolerance (n=257) | GREEN (tiny bounded) |
| block-causal attention matrix | pending kernel | Python + Rust oracle | hand fixture `block_attention_no_future_leak` | GREEN (CPU oracle only) |
| infill / no prompt reorder | pending kernel | Python + Rust oracle | fixture `infill_no_prompt_reorder` | GREEN (CPU oracle only) |
| dequant + GEMV projections | existing HCSUDA registry | registry tests | not yet bound to a DLM tensor layout | PENDING |
| 9B teacher Vulkan inference | llama.cpp b13099 | CPU baseline | B-007 OOM-protect crash with `-ngl 99` | BLOCKED (no retry) |
| 0.8B/9B Vulkan training | no autograd backend | PyTorch CPU | no real device run; PyTorch Vulkan not assumed | BLOCKED |

## Hard rule after B-007

Tiny bounded kernel tests remain allowed. No Vulkan run that loads the 5.63 GB teacher or a full model may be started without a bounded memory plan and explicit owner approval. CPU-oracle parity on small tensors is **not** evidence that a full-model Vulkan step is safe.
