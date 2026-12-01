![HCSUDA — HCS Unified Compute Runtime](ui/assets/brand/hcsuda-logo.svg)

# HCSUDA

[![CI](https://github.com/timfromhcs/HCSUDA/actions/workflows/ci.yml/badge.svg)](https://github.com/timfromhcs/HCSUDA/actions/workflows/ci.yml)
[![Python Wheels](https://github.com/timfromhcs/HCSUDA/actions/workflows/wheels.yml/badge.svg)](https://github.com/timfromhcs/HCSUDA/actions/workflows/wheels.yml)
[![Release: v7.0.0](https://img.shields.io/badge/release-v7.0.0-brightgreen.svg)](https://github.com/timfromhcs/HCSUDA/releases/tag/v7.0.0)
[![Cloud Studio](https://img.shields.io/badge/cloud-WebGPU%2FWASM%20%2B%20Browser%20AI-brightgreen.svg)](https://hcsuda-webgpu-demo.vercel.app)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

**Repository:** <https://github.com/timfromhcs/HCSUDA><br>
**Cloud Playground (standalone WebGPU/WASM demo):** <https://hcsuda-webgpu-demo.vercel.app>

**HCS Unified Compute Runtime (`v7.0.0`)** — a local-first, cross-vendor **Vulkan 1.4 + CPU (AVX2/FMA)**
compute runtime and multimodal AI platform (**`hcscoder` CLI** + `hcsuda` CLI + **V7 Studio UI** +
**Hardware Auto-Detect Installer**) with a stable C ABI v1, 25 verified compute kernels,
`HddRamStreamBuffer` for bounded HDD→RAM quantization, CUDA-source migration (`hcsport`), **4-bit/8-bit
QLoRA & PEFT LoRA training**, **local VLM (`llama-mtmd-cli`)**, **local TTS (`piper` ONNX)** & **16 kHz
browser mic capture**, **Flux image generation & 1:1 input-size img2img editing** + 6 `ImageStudio`
transforms, a hardened REST/MCP bridge (**12 MCP tools**), cross-platform Python wheels
(`hcsuda-7.0.0-py3-none-any.whl`), and a standalone WebGPU/WASM browser studio.

> **Status (`v7.0.0`, 2026-12-01):**
> **Gemessene Gates:** **222/222** HCS-Tests auf AMD Radeon 680M in `windows-tests` (2 Symlink-Tests
> übersprungen, `ctest` 2/2). `windows-cpu-only`, `windows-validation` (`VK_LAYER_KHRONOS_validation`,
> zero errors) und `windows-release` jeweils `ctest` 2/2; `windows-analyze` (`/analyze`) fehlerfrei.
> Alle Details in der [Testmatrix](docs/TEST_MATRIX.md).
> **Externe Grenzen (ehrlich ausgewiesen):** Der Windows-Installer `HCSUDA-Setup-x64.exe` ist
> **unsigniert** (kein OV/EV-Zertifikat hinterlegt; SHA-256-Prüfsumme wird mitgeliefert). Hardware-QA
> ist auf **AMD Ryzen 7 7735HS + AMD Radeon 680M** und CPU-Fallback verifiziert; physische Intel-/NVIDIA-GPUs
> sowie eine separate Clean-VM sind lokal nicht geprüft ([External Blockers](docs/release/EXTERNAL_BLOCKERS.md)).
> **Non-affiliation:** HCSUDA ist unabhängig und **nicht** mit NVIDIA verbunden oder unterstützt.
> „CUDA" ist eine Marke von NVIDIA und wird hier nur beschreibend für Migration/Kompatibilität genutzt.

---

## Visuals (echte Aufnahmen, keine Mockups)

### 1. HCSUDA V7 Studio (lokale OLED-Dark-Konsole)
![HCSUDA V7 Studio](docs/screenshots/ui-dashboard.png)
*Aufgenommen vom laufenden `hcsbridge-rest.exe`-Dienst auf Radeon 680M (Vulkan 1.4.315). Alle
lokalen Backends (`llama-cli`, `llama-quantize`, `sd-cli`, `llama-mtmd-cli`, `tts-onnx`) sind live
als `Ready` auf `Vulkan` erkannt, inkl. ImageStudio 1:1 & Transform Lab, 4-bit QLoRA Runner, 16 kHz
Mic & MCP Explorer.*

### 2. Lokale Flux-Bildgenerierung (`hcsuda image` + `Flux.3 Image Klein`)
![HCSUDA Flux Generated](docs/screenshots/flux-generated.png)
*Echte 512×512-Ausgabe, lokal generiert auf AMD Radeon 680M + Ryzen 7 7735HS mit
`hcsuda image --model flux-3-image-klein-UD-Q4_K_XL.gguf` (automatische `.components.json`-Auflösung).*

### 3. Lokale Bildbearbeitung (`img2img` 1:1 Edit auf `flux-generated.png`)
![HCSUDA Local Image Edit](docs/screenshots/flux-edited.png)
*Lokale Image-to-Image-Bearbeitung (`strength=0.55`, Golden-Amber-Variante) aus `flux-generated.png`
über `sd-cli` Vulkan unter Beibehaltung der 1:1-Eingabegröße (`512×512`).*

### 4. `ImageStudio` Auto-Fit + 2× Lightroom Upscale
![HCSUDA ImageStudio 2x Upscale Proof](docs/screenshots/studio-upscale-2x.png)
*Echtes Beispiel, lokal erzeugt durch `hcsuda image-studio --proof-dir docs/screenshots`
(`align=16`).*

### 5. Cloud WebGPU / WASM Studio (Vercel, eigenständige Demo)
![HCSUDA Cloud WebGPU Studio](docs/screenshots/webgpu-studio.png)
*<https://hcsuda-webgpu-demo.vercel.app>: 6 Tabs mit Transformers.js WebGPU/WASM, J-Space-Visualizer,
ONNX/GGUF-Inspector + Q4_0/Q8_0-Dequant-Lab, syntaktischem `autoresearch`, CUDA-Playground und
Photo/Lightroom Auto-Fit + 2× Upscale. **Diese Demo ist nicht die native Runtime.***

---

## Gemessene Benchmarks (echte Hardware, `v7.0.0`)

Referenzmaschine: **AMD Ryzen 7 7735HS** (8C/16T) + **AMD Radeon 680M** (RDNA 2, UMA,
Vulkan 1.4.315, Windows 11 Pro 10.0.26200). Rohdaten: `benchmarks/baselines/radeon680m-2026-12-01-v7.json`
und `benchmarks/baselines/ryzen7735hs-cpu-2026-12-01-v7.json`.

### Compute-Kernels (`hcsbench --reps 25 --warmup 5 --json`)

| Kernel | Workload | Vulkan (680M) | CPU (7735HS AVX2) | Speedup |
|---|---|---|---|---|
| `vecadd_f32` | `n = 1,048,576` | **0.353 ms** (35.66 GB/s) | 1.717 ms (7.33 GB/s) | 4.86× |
| `matmul_f32` | `256 × 256 × 256` | **0.174 ms** (193.06 GFLOP/s) | 3.664 ms (9.16 GFLOP/s) | 21.08× |
| `reduce_sum_f32` | `n = 1,048,576, g = 256` | **0.267 ms** (15.72 GB/s) | 1.470 ms (2.85 GB/s) | 5.51× |
| `scan_f32` | `n = 1,048,576, g = 256` | **0.318 ms** (26.40 GB/s) | 1.475 ms (5.69 GB/s) | 4.64× |
| `transpose_f32` | `256 × 256` | **0.125 ms** | 1.358 ms | 10.89× |

### `hcscoder` / `hcsuda` AI-Workflows (gemessen auf Radeon 680M + Ryzen 7 7735HS)

| Aufgabe | Modus | Ergebnis |
|---|---|---|
| `hcscoder -p` (`Qwen3-4B-Instruct-2507-Q4_K_M`) | Vulkan Agent + Auto-Backend | **4/4** `hcs_memory_budget`-Tool-Calls (`105.4 s`) |
| `qwen2.5-1.5b-instruct-q4_k_m.gguf` | `hcsuda llm` Vulkan vs. CPU | **367.2 t/s** Prompt / **61.6 t/s** Gen vs. 109.9 / 33.0 t/s |
| `hcsuda vlm` (`SmolVLM-256M-Instruct-Q8_0`) | `llama-mtmd-cli` auf `flux-generated.png` | `11.83 s` (reale Bildbeschreibung) |
| `hcsuda tts` (`de_DE-thorsten-medium.onnx`) | Piper ONNX Runtime | `2.91 s` (`111,660` Bytes WAV) |
| `hcsuda qlora-train` (4-bit `Q4_0` + LoRA) | Radeon 680M Vulkan (25 Steps) | `86.82 ms` (`loss: 0.242574 -> 0.242567`) |
| `scripts/train_agent_qlora.py` (240 synthetic JSONL) | PEFT LoRA (30 Steps, Rank 8) | `40.74 s` (`loss: 3.351954 -> 2.89292`) |
| `hcsuda quantize` (`SmolLM2-135M-BF16` → `Q4_0`) | `llama-quantize` | `10.18 s` (`256.63 MiB -> 85.77 MiB`) |
| `flux-3-image-klein-UD-Q4_K_XL.gguf` | `hcsuda image` (512×512, 4 Steps) | `docs/screenshots/flux-generated.png` (`629.7 s`) |

---

## Quick Start (`hcscoder` & `hcsuda`)

```powershell
cmake --preset windows-tests
cmake --build --preset windows-tests --parallel
ctest --preset windows-tests --output-on-failure

.\build\windows-tests\RelWithDebInfo\hcscoder.exe -p "Check my Vulkan memory budget"
.\build\windows-tests\RelWithDebInfo\hcsuda.exe vlm --model models\SmolVLM-256M-Instruct-Q8_0.gguf --mmproj models\mmproj-SmolVLM-256M-Instruct-Q8_0.gguf --image docs\screenshots\flux-generated.png
.\build\windows-tests\RelWithDebInfo\hcsuda.exe qlora-train --steps 25 --rank 4 --bits 4 --checkpoint logs\qlora-v7.bin
.\build\windows-tests\RelWithDebInfo\hcsuda.exe tts --model D:\HCSModels\tts\de_DE-thorsten-medium.onnx --text "Hallo von HCSUDA V7"
.\build\windows-tests\RelWithDebInfo\hcsuda.exe studio --port 8420

pip install artifacts\wheels\hcsuda-7.0.0-py3-none-any.whl
python -c "import hcsuda; print(hcsuda.platform_info())"
```

* **Installer:** `HCSUDA-Setup-x64.exe` (alle 10 Binaries inkl. `hcscoder.exe`, Hardware Auto-Detect, Startmenü-Verknüpfungen, unsigniert, SHA-256 `A3CE040F2DDF2192CED58EA78CE51257BFC668B468286ADC510898515D0D507A`).
* **Masterplan & Research:** [`docs/MASTERPLAN_V7_STABLE.md`](docs/MASTERPLAN_V7_STABLE.md) ·
  [`docs/design/SOTA_LANDSCAPE_2026.md`](docs/design/SOTA_LANDSCAPE_2026.md) ·
  [Release Notes](docs/release/RELEASE_NOTES.md) · [Known Limitations](docs/KNOWN_LIMITATIONS.md).

---

*Made with love by HCSMedia & timfromhcs.*
