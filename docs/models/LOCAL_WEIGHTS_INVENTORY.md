# Local weights inventory (2026-11-29)

All weights below live **only** on the D: drive under `D:\HCSUDA\models\`, are excluded from Git by
`/models/` in `.gitignore`, and were downloaded by explicit user request. Nothing here is bundled
into the installer and nothing here is executed by HCSUDA V1.

## Verified files

| File | Bytes | SHA-256 | Content | License | Source |
|---|---:|---|---|---|---|
| `SmolLM2-135M-Q4_K_M.gguf` | 101,016,128 | `e3131339bf4e8065265593d4fd8f7bb7ff2d3abff1edb5618aa1197b89cad9f5` | LLM, Q4_K_M | Apache-2.0 | `ggml-org/SmolLM2-135M-GGUF` |
| `SmolLM2-135M-BF16.gguf` | 270,885,440 | `9d00c56fe60a70659db0d905dfec6b95ea52b8d5f3f8c9b1229448b04402e6bf` | LLM, BF16 (finetune/training base) | Apache-2.0 | `ggml-org/SmolLM2-135M-GGUF` |
| `SmolVLM-256M-Instruct-Q8_0.gguf` | 175,054,528 | `2a31195d3769c0b0fd0a4906201666108834848db768af11de1d2cef7cd35e65` | VLM, Q8_0 | Apache-2.0 | `ggml-org/SmolVLM-256M-Instruct-GGUF` |
| `mmproj-SmolVLM-256M-Instruct-Q8_0.gguf` | 103,769,856 | `7e943f7c53f0382a6fc41b6ee0c2def63ba4fded9ab8ed039cc9e2ab905e0edd` | VLM vision projector companion | Apache-2.0 | `ggml-org/SmolVLM-256M-Instruct-GGUF` |
| `Wan2.1-T2V-1.3B-Q3_K_S.gguf` | 654,903,520 | `a50d21890bbe3783fe305e3cd3e11cfba3b7916c7544f6d8c0d61782d1f7c984` | text-to-video, GGUF v3 / 825 tensors | Apache-2.0 | `samuelchristlie/Wan2.1-T2V-1.3B-GGUF` |

Validation: `hcsgguf <file>` (header-only, read-only) reports GGUF v3, tensor/metadata counters and
`{"runnable":false,"backend":"not_configured"}`. Counters are header values, not verified payloads.

## Download in progress (checksum pending — do not cite as verified yet)

| File | Expected bytes | Content | License | Source |
|---|---:|---|---|---|
| `ernie-image-turbo-Q2_K.gguf` | 3,178,545,856 | text-to-image | Apache-2.0 | `unsloth/ERNIE-Image-Turbo-GGUF` |

## Honest capability status

- **HCSUDA V1 cannot run any of these.** The GGUF adapter is a bounded header inspector; `load()`
  fails closed with `HCS_E_UNSUPPORTED_FEATURE`. No weights are mapped, no GPU memory is allocated,
  no tokens/images/frames are produced by HCSUDA itself.
- **Finetuning/training:** the BF16 file is stored as a future base. HCSUDA V1 has no autograd,
  optimizer, dataset loader or training loop. This is a roadmap item, not a V1 feature.
- **Image/video generation:** requires external runtimes (e.g. stable-diffusion.cpp for GGUF image
  models; a separate video backend). None is integrated or claimed. The files are inventory only.
- **HDD policy:** these are persistent storage on D:, never treated as GPU/execution memory.
- Source model licenses were read from the Hugging Face model metadata API, not assumed.

## Research notes (verified via Hugging Face API / web search, 2026-11-29)

- Smallest viable image GGUF found: ERNIE-Image-Turbo Q2_K ≈ 3.18 GB; MOSS-Image Q3_K_XL ≈ 2.84 GB.
- Smallest viable video GGUF found: Wan2.1-T2V-1.3B Q3_K_S ≈ 655 MB; LTX-Video 0.9.6 distilled
  Q3_K_S ≈ 899 MB (license `other`, therefore not selected).
- VLM: SmolVLM-256M Q8_0 + mmproj is ~279 MB total and Apache-2.0.
- No generic CUDA/CUBIN/SASS claim is affected by any of this.
