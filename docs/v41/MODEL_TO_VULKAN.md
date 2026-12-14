# V41-002 AI-Modell → Vulkan-Shader: Inventar & Lücken (2026-12-14, gemessen)

Quelle: `hcsbench.exe --list-kernels` (36 Built-in-Kernel) + `shaders/hksl/` (39 Dateien,
Coverage-Gate 39/39) + DLM-Shader (4). „Vorhanden“ heißt: Kernel existiert **und** läuft im
Bench-Protokoll (`verified:true`, docs/v30s/bench/*.json) oder per CTest.

## GGUF-Tensortypen → HCSUDA-Vulkan-Kernel
| GGUF-Typ | Dequant-Kernel | GEMV-Kernel | Status |
|---|---|---|---|
| F16 | `dequant_f16_f32` ✔ | `gemv_f16_f32`, `gemv_f16_split_f32` ✔ | vollständig gemessen |
| Q8_0 | `dequant_q8_0_f32` ✔ | `gemv_q8_0_f32`, `gemv_q8_0_split_f32` ✔ | vollständig gemessen |
| Q4_0 | `dequant_q4_0_f32` ✔ | `gemv_q4_0_split_f32` ✔ | gemessen |
| Q6_K | `dequant_q6_k_f32` ✔ | (kein eigener GEMV) | Dequant gemessen, GEMV-Lücke |
| Q4_K_M (4-bit-K-Blöcke) | — | — | **Lücke**: kein Q4_K-Dequant/GEMV in der Built-in-Liste |

## Elementweise / Reduktion (Transformer-Bausteine)
`vecadd/scale/vecsub/vecmul/vecdiv/clamp/copy/fill/natadd…` ✔ ·
Reduktionen (sum/max/min + final-Stufen) ✔ · Scan (4-Stufen-Pipeline) ✔ ·
Histogramm (256-Bin, Single-Workgroup) ✔ · Matmul/GEMM/Matvec (F32) ✔

## Bewusste Lücken (kein Built-in-Kernel heute)
- **Softmax** (Attention) — kein Kernel; DLM-Pfade nutzen eigene Shader.
- **RMSNorm/LayerNorm** — kein dedizierter Kernel (elementwise zusammengesetzt denkbar, nicht als Built-in geführt).
- **RoPE** — kein Built-in-Kernel.
- **Q4_K_M-Dequant/GEMV** — s. o.
- **Atomics** (`atomicAdd`) — in der IR nicht implementiert (hcsport meldet `unsupported`).

Diese Lücken sind der Grund, warum HCSUDA **kein** zweites Transformer-Runtime ist:
llama.cpp (ggml-Vulkan) bleibt die AR-Inflation-Engine; wir decken die
Compute-/Dequant-/Elementwise-Bausteine ab und beweisen sie gegen das CPU-Orakel.
