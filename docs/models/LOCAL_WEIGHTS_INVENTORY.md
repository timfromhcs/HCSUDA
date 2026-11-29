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
| `ernie-image-turbo-Q2_K.gguf` | 3,178,545,856 | `c1b7ef8e7977972948b1cdbe79516d89ced4fc8c0acbedb16ecaa41008806bc3` | text-to-image, GGUF v3 / 409 tensors | Apache-2.0 | `unsloth/ERNIE-Image-Turbo-GGUF` |

Validation: `hcsgguf <file>` (header-only, read-only) reports GGUF v3, tensor/metadata counters and
`{"runnable":false,"backend":"not_configured"}`. Counters are header values, not verified payloads.

| `qwen2.5-1.5b-instruct-q4_k_m.gguf` | 1,117,320,736 | `6a1a2eb6d15622bf3c96857206351ba97e1af16c30d7a74ee38970e434e9407e` | LLM 1.5B, GGUF v3 / 339 tensors | Apache-2.0 | `Qwen/Qwen2.5-1.5B-Instruct-GGUF` |
| `Qwen3-1.7B-Q4_K_M.gguf` | 1,107,409,472 | `b139949c5bd74937ad8ed8c8cf3d9ffb1e99c866c823204dc42c0d91fa181897` | LLM 1.7B, GGUF v3 / 310 tensors | Apache-2.0 | `unsloth/Qwen3-1.7B-GGUF` |

| `z-image-turbo-Q2_K.gguf` | 2,311,895,616 | `84e9fc7512a783b07b86fa7f096ed0a27d33b1649e3da352bf5303775e6571b3` | image generation, GGUF v3 / 453 tensors | Apache-2.0 | `unsloth/Z-Image-Turbo-GGUF` |

## Training base (full precision, stored for future finetune — NOT trainable by V1)

Downloaded from `HuggingFaceTB/SmolLM2-135M` (Apache-2.0) into `D:\HCSUDA\models\train\`:

| File | Bytes | SHA-256 |
|---|---:|---|
| `model.safetensors` | 269,060,552 | `80521b40281d6ce74e35c9282c22539e75aa0ac8578892b2a59955ef78d55da1` |
| `tokenizer.json` | 2,104,556 | `9ca9acddb6525a194ec8ac7a87f24fbba7232a9a15ffa1af0c1224fcd888e47c` |
| `tokenizer_config.json` | 3,658 | `4bb9af56a342753d39374f4016a16574cab299fe088e896f425ce3c433f61424` |
| `special_tokens_map.json` | 831 | `e786b595b9a23148bf1630df78d9037a048ea671e48bfd3549a1e3c233742bb3` |
| `config.json` | 704 | `1d556eab73b69c7f11f64c557a2f9c6f440bd4c6b89bb2584a6b498c92603843` |
| `vocab.json` | 800,662 | `82b84012e3add4d01d12ba14442026e49b8cbbaead1f79ecf3d919784f82dc79` |

This is an unquantized training/finetune base. HCSUDA V1 has no autograd, optimizer or training loop;
these bytes are inventory only.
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
