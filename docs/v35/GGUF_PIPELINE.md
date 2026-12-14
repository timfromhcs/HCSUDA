# V35 GGUF Pipeline — measured 2026-12-14 (pin: llama.cpp b13099 @ 6668410446f992b372f645730ba25ec98c2439ea, MIT)

Steps that actually ran on this machine:
1. `git clone --filter=blob:none` + checkout of the pinned commit into `external/llama.cpp` (gitignored).
2. Converter deps into `.venv-cuda-pascal`: numpy, transformers 5.27.1, tokenizers, sentencepiece.
3. Attempt 1: `convert_hf_to_gguf.py models/dQwen3.5-0.8B-Base --outtype f16` →
   clean failure `Model DiffuQwen35 is not supported` (custom arch, not registered).
4. Local alias patch (recorded in `docs/v35/llama_cpp_diffuqwen35.patch`, 2 lines):
   register `DiffuQwen35` → existing `Qwen3_5TextModel` handler + lazy-load map entry.
   Tensor names in the safetensors file already follow the qwen3_5text layout
   (`model.layers.N.linear_attn.*`, 320 tensors).
5. Attempt 2: conversion succeeded.

| Artifact | Bytes | SHA-256 | Verify |
|---|---:|---|---|
| `dqwen3.5-0.8b-f16.gguf` | 1,516,742,464 | `7AF4688B645F8D13B2E2D20BAB1FAA1D3E1AD2F52F3889FBD3DB4A6FF8420CF4` | `hcsgguf`: GGUF v3, 284 tensors, 42 metadata; gguf-py reader: arch `qwen35` |
| `dqwen3.5-0.8b-q8_0.gguf` | 811,841,344 | `0ACCA5B5697E16C9853B9BF1E7E2D393A9D97C2398A9E851F9C612628C780D03` | `hcsgguf` same counts; quantize log: 1436.03 MiB → 763.78 MiB tensors (8.52 BPW), 8.6 s |

Honest limits: the GGUF carries the weights as a `qwen35` **text** architecture.
Diffusion sampling (masking/unmasking) is a runtime property and is **not** represented
in llama.cpp/GGUF inference; `hcsgguf` reports `runnable:false` (no adapter configured).
No perplexity/inference-quality claim is made from packaging alone.
Files live under gitignored `artifacts/v35/`; they are not committed.
