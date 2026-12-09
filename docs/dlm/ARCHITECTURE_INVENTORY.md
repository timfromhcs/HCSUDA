# Architecture inventory — Qwen3.5-0.8B-Base (config-level, 2026-12-09)

Source: locally downloaded `models/Qwen3.5-0.8B-Base/config.json` (2,907 B, revision `dc7cdfe2ee4154fa7e30f5b51ca41bfa40174e68`). Tensor-level inventory pending the Safetensors download.

```json
{
  "architectures": ["Qwen3_5ForConditionalGeneration"],
  "model_type": "qwen3_5",
  "text_model_type": "qwen3_5_text",
  "num_hidden_layers": 24,
  "layer_types_pattern": "linear_attention x3 then full_attention, repeated 6x",
  "linear_attention_layers": 18,
  "full_attention_layers": 6,
  "full_attention_interval": 4,
  "hidden_size": 1024,
  "intermediate_size": 3584,
  "num_attention_heads": 8,
  "num_key_value_heads": 2,
  "head_dim": 256,
  "linear_conv_kernel_dim": 4,
  "linear_key_head_dim": 128,
  "linear_value_head_dim": 128,
  "linear_num_key_heads": 16,
  "linear_num_value_heads": 16,
  "vocab_size": 248320,
  "tie_word_embeddings": true,
  "mtp_num_hidden_layers": 1,
  "mtp_use_dedicated_embeddings": false,
  "max_position_embeddings": 262144,
  "dtype": "bfloat16",
  "mamba_ssm_dtype": "float32",
  "rope_parameters": { "rope_type": "default", "rope_theta": 10000000, "partial_rotary_factor": 0.25, "mrope_interleaved": true, "mrope_section": [11, 11, 10] },
  "image_token_id": 248056,
  "video_token_id": 248057,
  "vision_config": { "depth": 12, "hidden_size": 768, "num_heads": 12, "patch_size": 16, "out_hidden_size": 1024 },
  "transformers_version": "4.57.0.dev0"
}
```

## DLM consequences (evidence, not claim)

- Design A (hybrid block-diffusion) is the conservative candidate: preserve 18 Gated DeltaNet layers' recurrent semantics, convert only the 6 full-attention layers to block-causal/bidirectional-within-block.
- A `[MASK]` token must be checked against vocab 248,320 and reserved IDs 248,056/248,057 before any embedding resize (addendum §4.4).
- MTP is present in config (1 layer) but teacher-only/explicitly-disabled until runtime parity is proven; it is not a denoising objective.
- Tensor names/shapes/dtypes from `model.safetensors-00001-of-00001.safetensors` and GGUF tensor table are still required before DLM-003 can be marked green.
