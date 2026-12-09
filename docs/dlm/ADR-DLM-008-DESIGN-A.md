# ADR-DLM-008 — Design A (hybrid block-diffusion) selected as conversion candidate

- **Status:** accepted as research candidate (2026-12-09), not a promoted model.
- **Evidence:** local student config has 24 layers with pattern 3× `linear_attention` + 1× `full_attention`, repeated 6× (18 GDN layers, 6 full-attention layers); tensor inventories: student 488 tensors, teacher text GGUF 427 tensors with 0 vision and 0 MTP tensors. `lamm-mit/DiffusionLLM` does not list Qwen3.5 support.
- **Decision:** preserve Gated DeltaNet recurrent semantics unchanged. Apply block-causal attention only at the 6 full-attention layers (indices 3, 7, 11, 15, 19, 23). Train a masked-denoising objective on the resulting `initialized_untrained` wrapper. Do not claim bidirectional attention at GDN layers.
- **Fallbacks:** Design B (new bidirectional block-linear operator) requires its own ADR, CPU oracle and tests; Design C (dense-attention distilled student) remains the algorithm reference if Design A fails held-out gates. Selection is not based on speed alone (addendum §2.2).
- **Mask token:** id 248200 verified unused by the local tokenizer while the embedding table has 248,320 rows; resized-embedding contract and special-token preservation still require a dedicated unit test before promotion.
- **Files:** `docs/dlm/ARCHITECTURE_INVENTORY.md`, `docs/dlm/evidence/{teacher_gguf_tensors.json,student_safetensors_tensors.json}`, `scripts/hcs_dlm_reference.py`, `scripts/hcs_dlm_lora_micro.py`.
