![HCSUDA — HCS Unified Compute Runtime](ui/assets/brand/hcsuda-logo.svg)

# HCSUDA

[![CI](https://github.com/timfromhcs/HCSUDA/actions/workflows/ci.yml/badge.svg)](https://github.com/timfromhcs/HCSUDA/actions/workflows/ci.yml)
[![Python Wheels](https://github.com/timfromhcs/HCSUDA/actions/workflows/wheels.yml/badge.svg)](https://github.com/timfromhcs/HCSUDA/actions/workflows/wheels.yml)
[![Release: v6.0.0](https://img.shields.io/badge/release-v6.0.0-brightgreen.svg)](https://github.com/timfromhcs/HCSUDA/releases/tag/v6.0.0)
[![Cloud Studio](https://img.shields.io/badge/cloud-WebGPU%2FWASM%20%2B%20Browser%20AI-brightgreen.svg)](https://hcsuda-webgpu-demo.vercel.app)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

**Repository:** <https://github.com/timfromhcs/HCSUDA><br>
**Cloud Playground (standalone WebGPU/WASM demo):** <https://hcsuda-webgpu-demo.vercel.app>

**HCS Unified Compute Runtime (`v6.0.0`)** — a local-first, cross-vendor **Vulkan 1.4 + CPU (AVX2/FMA)**
compute runtime and unified AI platform (`hcsuda` CLI + V6 Studio UI + Windows Installer) with a
stable C ABI v1, 25 verified compute kernels, `HddRamStreamBuffer` for bounded HDD→RAM quantization,
CUDA-source migration (`hcsport`), **local Flux image generation & img2img editing**, **LLM
Finetune / Quantize / atomic LoRA-Merge / Inference**, **Wan 2.2 video pipeline support**, a **local
tool-calling Agent (`hcsuda agent`)**, a hardened REST/MCP bridge (10 MCP tools), cross-platform
Python wheels (`hcsuda-6.0.0-py3-none-any.whl`), and a standalone WebGPU/WASM browser studio.

> **Status (`v6.0.0`, 2026-12-01):**
> **Gemessene Gates:** **220/220** HCS-Tests auf AMD Radeon 680M in `windows-tests` (2 Symlink-Tests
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

### 1. HCSUDA V6 Studio (lokale OLED-Dark-Konsole)
![HCSUDA V6 Studio](docs/screenshots/ui-dashboard.png)
*Aufgenommen vom laufenden `hcsbridge-rest.exe`-Dienst auf Radeon 680M (Vulkan 1.4.315). Zeigt
Live-Geräte, UMA-Budget, AI-Backends-Probe (`llama-cli`, `llama-finetune`, `llama-quantize`,
`sd-cli`, `tts-onnx`) und den interaktiven ImageStudio Auto-Fit Calculator.*

### 2. Lokale Flux-Bildgenerierung (`hcsuda image` + `Flux.3 Image Klein`)
![HCSUDA Flux Generated](docs/screenshots/flux-generated.png)
*Echte 512×512-Ausgabe, lokal generiert auf AMD Radeon 680M + Ryzen 7 7735HS mit
`hcsuda image --model flux-3-image-klein-UD-Q4_K_XL.gguf` (automatische `.components.json`-Auflösung
für `Qwen3VL-4B-Instruct-Q4_K_M.gguf` + `flux2-vae.safetensors`, `--offload-to-cpu --vae-tiling`).*

### 3. Lokale Bildbearbeitung (`img2img` Edit auf `flux-generated.png`)
![HCSUDA Local Image Edit](docs/screenshots/flux-edited.png)
*Lokale Image-to-Image-Bearbeitung (`strength=0.55`, Golden-Amber-Variante) aus `flux-generated.png`
über `sd-cli` Vulkan.*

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

## Gemessene Benchmarks (echte Hardware, `v6.0.0`)

Referenzmaschine: **AMD Ryzen 7 7735HS** (8C/16T) + **AMD Radeon 680M** (RDNA 2, UMA,
Vulkan 1.4.315, Windows 11 Pro 10.0.26200). Rohdaten: `benchmarks/baselines/radeon680m-2026-12-01-v6.json`
und `benchmarks/baselines/ryzen7735hs-cpu-2026-12-01-v6.json`.

### Compute-Kernels (`hcsbench --reps 25 --warmup 5 --json`)

| Kernel | Workload | Vulkan (680M) | CPU (7735HS AVX2) | Speedup |
|---|---|---|---|---|
| `vecadd_f32` | `n = 1,048,576` | **0.280 ms** (44.88 GB/s) | 1.020 ms (12.33 GB/s) | 3.64× |
| `matmul_f32` | `256 × 256 × 256` | **0.202 ms** (166.03 GFLOP/s) | 2.073 ms (16.19 GFLOP/s) | 10.26× |
| `reduce_sum_f32` | `n = 1,048,576, g = 256` | **0.192 ms** (21.90 GB/s) | 0.997 ms (4.21 GB/s) | 5.21× |
| `scan_f32` | `n = 1,048,576, g = 256` | **0.318 ms** (26.42 GB/s) | 1.033 ms (8.12 GB/s) | 3.25× |
| `transpose_f32` | `256 × 256` | **0.118 ms** | 0.940 ms | 7.99× |

### `hcsuda` / `hcsinfer` AI-Workflows (gemessen auf Radeon 680M + Ryzen 7 7735HS)

| Aufgabe | Modus | Ergebnis |
|---|---|---|
| `qwen2.5-1.5b-instruct-q4_k_m.gguf` | `hcsuda llm` Vulkan | **367.2 t/s** Prompt, **61.6 t/s** Generation (`1655.8 ms`) |
| `qwen2.5-1.5b-instruct-q4_k_m.gguf` | `hcsuda llm --cpu` | 109.9 t/s Prompt, 33.0 t/s Generation (`1826.4 ms`) |
| `hcsuda agent` (`qwen2.5-1.5b` + Tools) | Vulkan Tool-Calling | **3/3** `hcs_memory_budget`-Tool-Calls (`9514.53 ms`) |
| `flux-3-image-klein-UD-Q4_K_XL.gguf` | `hcsuda image` (512×512, 4 Steps) | `docs/screenshots/flux-generated.png` (`629.7 s`, CPU-Offload + Vulkan) |
| `sd_turbo-f16-q8_0.gguf` (`img2img`) | `sd-cli` Vulkan (512×512, str=0.55) | `docs/screenshots/flux-edited.png` (`75.43 s`) |
| `stream-quant` Q4_0 (`SmolLM2-135M-BF16`) | 1 MiB Chunk HDD→RAM | `32.93 ms` (262,144 Elemente, Peak-RAM 1 MiB) |
| `train` / `train-scratch` / `autoresearch` | Vulkan (680M) | `65.22 ms` / `64.22 ms` / `66.73–68.98 ms` |

---

## Ehrliche Kompatibilitätsmatrix

| Bereich | Status | Detail |
|---|---|---|
| Vulkan-GPU-Compute & C-ABI v1 | **Native / Stable** | 25 Kernels, HFlow/HEvent, lineare HGraph, `VkPipelineCache`, `VK_EXT_memory_budget` |
| CPU-Fallback | **Native / Stable** | Scalar + runtime-CPUID AVX2/FMA; auch ohne Vulkan-Treiber |
| `HddRamStreamBuffer` & Model Vault | **Native / Stable** | überlaufsichere F16/Q8_0/Q4_0-Streams, Manifest/SHA-256-Prüfung |
| REST & MCP Bridge (V6 Studio) | **Native / Stable** | Loopback-REST (18 OpenAPI-Pfade), MCP `2025-11-25` (10 Tools) + opt-in HTTP |
| Unified `hcsuda` CLI & Installer | **Native / Stable** | Alle 9 Binaries im single-file EXE + Startmenü-Verknüpfungen |
| `hcsuda` AI-Workflows (LLM, Flux, Wan 2.2, Agent, Finetune, LoRA-Merge) | **Experimental** | externer `llama-cli`/`llama-finetune`/`llama-quantize`/`sd-cli` + nativer F32-GGUF-Merge |
| `hcsport` + Compat-Header | **Translated / Experimental** | 13 CUDA-Quellformen + PTX-Scalar-Subset |
| NVIDIA CUBIN / SASS | **Unsupported** | keine Ausführung, kein `nvcuda.dll`-Ersatz, kein Treiber-Eingriff |
| Python-Paket `hcsuda` | **Native / Cross-Platform** | `hcsuda-6.0.0-py3-none-any.whl`; CI für Windows/Linux/macOS |

---

## Quick Start (`hcsuda` Unified CLI)

```powershell
cmake --preset windows-tests
cmake --build --preset windows-tests --parallel
ctest --preset windows-tests --output-on-failure

.\build\windows-tests\RelWithDebInfo\hcsuda.exe doctor --json
.\build\windows-tests\RelWithDebInfo\hcsuda.exe bench --reps 25 --warmup 5
.\build\windows-tests\RelWithDebInfo\hcsuda.exe llm --model models\qwen2.5-1.5b-instruct-q4_k_m.gguf --prompt "Hello"
.\build\windows-tests\RelWithDebInfo\hcsuda.exe agent --model models\qwen2.5-1.5b-instruct-q4_k_m.gguf --prompt "Check my Vulkan memory budget"
.\build\windows-tests\RelWithDebInfo\hcsuda.exe image --model D:\HCSModels\diffusion\flux3\flux-3-image-klein-UD-Q4_K_XL.gguf --prompt "Crystal compute core"
.\build\windows-tests\RelWithDebInfo\hcsuda.exe studio --port 8420

pip install artifacts\wheels\hcsuda-6.0.0-py3-none-any.whl
python -c "import hcsuda; print(hcsuda.platform_info())"
```

* **Installer:** `HCSUDA-Setup-x64.exe` (single-file user-mode, alle 9 Binaries, unsigniert, SHA-256 `54186944D137DCAD9BA1CFC2429C50E2E5E184B91BB024F8A2C07FEBC96B8D76`).
* **Masterplan & Research:** [`docs/MASTERPLAN_V6_STABLE.md`](docs/MASTERPLAN_V6_STABLE.md) ·
  [`docs/design/SOTA_LANDSCAPE_2026.md`](docs/design/SOTA_LANDSCAPE_2026.md) ·
  [Release Notes](docs/release/RELEASE_NOTES.md) · [Known Limitations](docs/KNOWN_LIMITATIONS.md).

---

*Made with love by HCSMedia & timfromhcs.*
