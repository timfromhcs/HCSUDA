![HCSUDA — HCS Unified Compute Runtime](ui/assets/brand/hcsuda-logo.svg)

# HCSUDA

[![CI](https://github.com/timfromhcs/HCSUDA/actions/workflows/ci.yml/badge.svg)](https://github.com/timfromhcs/HCSUDA/actions/workflows/ci.yml)
[![Python Wheels](https://github.com/timfromhcs/HCSUDA/actions/workflows/wheels.yml/badge.svg)](https://github.com/timfromhcs/HCSUDA/actions/workflows/wheels.yml)
[![Release: v5.0.0](https://img.shields.io/badge/release-v5.0.0-brightgreen.svg)](https://github.com/timfromhcs/HCSUDA/releases/tag/v5.0.0)
[![Cloud Studio](https://img.shields.io/badge/cloud-WebGPU%2FWASM%20%2B%20Browser%20AI-brightgreen.svg)](https://hcsuda-webgpu-demo.vercel.app)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

**Repository:** <https://github.com/timfromhcs/HCSUDA><br>
**Cloud Playground (standalone WebGPU/WASM demo):** <https://hcsuda-webgpu-demo.vercel.app>

**HCS Unified Compute Runtime (`v5.0.0`)** — a local-first, cross-vendor **Vulkan 1.4 + CPU (AVX2/FMA)**
compute runtime with a stable C ABI v1, 25 verified compute kernels, `HddRamStreamBuffer` for bounded
HDD→RAM quantization, CUDA-source migration (`hcsport`), a hardened local REST/MCP bridge (stdio
`2025-11-25` + opt-in authenticated loopback HTTP + bounded translation jobs), an experimental
`hcsinfer` LLM/training/image-studio CLI, cross-platform Python wheels (`hcsuda-5.0.0-py3-none-any.whl`),
and a standalone WebGPU/WASM browser studio.

> **Status (`v5.0.0`, 2026-12-01):**
> **Gemessene Gates:** **217/217** HCS-Tests auf AMD Radeon 680M in `windows-tests` (2 Symlink-Tests
> übersprungen, `ctest` 2/2). CPU-only (`windows-cpu-only`): **187/187** bestanden (27 Vulkan-Tests
> übersprungen, `ctest` 2/2). `windows-validation` (`VK_LAYER_KHRONOS_validation`, zero errors) und
> `windows-release` jeweils `ctest` 2/2; `windows-analyze` (`/analyze`) fehlerfrei. Alle Details in
> der [Testmatrix](docs/TEST_MATRIX.md).
> **Externe Grenzen (ehrlich ausgewiesen):** Der Windows-Installer `HCSUDA-Setup-x64.exe` ist
> **unsigniert** (kein OV/EV-Zertifikat hinterlegt; SHA-256-Prüfsumme wird mitgeliefert). Hardware-QA
> ist auf **AMD Ryzen 7 7735HS + AMD Radeon 680M** und CPU-Fallback verifiziert; physische Intel-/NVIDIA-GPUs
> sowie eine separate Clean-VM sind lokal nicht geprüft ([External Blockers](docs/release/EXTERNAL_BLOCKERS.md)).
> **Non-affiliation:** HCSUDA ist unabhängig und **nicht** mit NVIDIA verbunden oder unterstützt.
> „CUDA" ist eine Marke von NVIDIA und wird hier nur beschreibend für Migration/Kompatibilität genutzt.

---

## Visuals (echte Aufnahmen, keine Mockups)

### 1. HCSUDA Control Center (lokale OLED-Dark-Konsole)
![HCSUDA Control Center](docs/screenshots/ui-dashboard.png)
*Aufgenommen vom laufenden `hcsbridge-rest.exe`-Dienst auf Radeon 680M (Vulkan 1.4.315). Nicht verfügbare
Hardwaresensoren sind explizit als „Not exposed by this driver/API" markiert.*

### 2. Cloud WebGPU / WASM Studio (Vercel, eigenständige Demo)
![HCSUDA Cloud WebGPU Studio](docs/screenshots/webgpu-studio.png)
*<https://hcsuda-webgpu-demo.vercel.app>: 6 Tabs mit Transformers.js WebGPU/WASM, J-Space-Visualizer,
ONNX/GGUF-Inspector + Q4_0/Q8_0-Dequant-Lab, syntaktischem `autoresearch`, CUDA-Playground und
Photo/Lightroom Auto-Fit + 2× Upscale. **Diese Demo ist nicht die native Runtime.***

### 3. `ImageStudio` Auto-Fit + 2× Lightroom Upscale
![HCSUDA ImageStudio 2x Upscale Proof](docs/screenshots/studio-upscale-2x.png)
*Echtes Beispiel, lokal erzeugt durch `hcsinfer image-studio --proof-dir docs/screenshots`
(`src=[1920,1080] -> fit=[1024,576], align=16`).*

---

## Einordnung in die Landschaft 2026 (quellenbasiert, kein SOTA-Claim)

| Funktion | LM Studio | Ollama | vLLM | Jan | HCSUDA `v5.0.0` |
|---|---|---|---|---|---|
| Engine | `llama.cpp` / MLX | `llama.cpp` | eigener Serving-Stack (PagedAttention) | `llama.cpp` | **eigene Vulkan-Runtime + `llama-cli`-Adapter (experimentell)** |
| Cross-Vendor | CUDA/ROCm/Metal/Vulkan | CUDA/ROCm/Metal/CPU | CUDA/ROCm/Intel (Linux) | CUDA/Vulkan/Metal | **Vulkan-fähige Geräte; AMD 680M getestet, Intel/NVIDIA ungeprüft** |
| CUDA-Quellmigration | Nein | Nein | Nein | Nein | **`hcsport` (13 Formen) + opt-in Compat-Header** |
| HDD→RAM-Quant-Puffer | Nein | Nein | Nein | Nein | **`HddRamStreamBuffer` (F16/Q8_0/Q4_0)** |
| Training / Autoresearch | Nein | Nein | Nein | Nein | **`hcsinfer train`, `train-scratch`, `autoresearch` (experimentell)** |
| J-Space / GGUF-Tools | Nein | Nein | Nein | Nein | **`hcsgguf --tensors`, `JSpaceProjector` (experimentell)** |
| Lizenz | App proprietär (frei) | MIT | Apache-2.0 | Apache-2.0 | **MIT, local-first, kein Telemetrie-Zwang** |

**Ehrliche Einordnung:** HCSUDA behauptet **keine** Überlegenheit bei Chat-UX, Multi-User-Serving oder
CUDA-Binärkompatibilität. Der Nutzen liegt in der Kombination aus portabler Vulkan-Runtime, CUDA-Quellmigration,
HDD-bewusstem Speicher und lokaler REST/MCP-Steuerung. Vollständige Quellen und Grenzen:
[`docs/design/SOTA_LANDSCAPE_2026.md`](docs/design/SOTA_LANDSCAPE_2026.md).

---

## Gemessene Benchmarks (echte Hardware, `v5.0.0`)

Referenzmaschine: **AMD Ryzen 7 7735HS** (8C/16T) + **AMD Radeon 680M** (RDNA 2, UMA,
Vulkan 1.4.315, Windows 11 Pro 10.0.26200). Rohdaten: `benchmarks/baselines/radeon680m-2026-12-01-v5.json`
und `benchmarks/baselines/ryzen7735hs-cpu-2026-12-01-v5.json`.

### Compute-Kernels (`hcsbench --reps 25 --warmup 5 --json`)

| Kernel | Workload | Vulkan (680M) | CPU (7735HS AVX2) | Speedup |
|---|---|---|---|---|
| `vecadd_f32` | `n = 1,048,576` | **0.290 ms** (43.40 GB/s) | 1.010 ms (12.46 GB/s) | 3.48× |
| `matmul_f32` | `256 × 256 × 256` | **0.165 ms** (203.85 GFLOP/s) | 2.092 ms (16.04 GFLOP/s) | 12.71× |
| `reduce_sum_f32` | `n = 1,048,576, g = 256` | **0.185 ms** (22.70 GB/s) | 0.990 ms (4.24 GB/s) | 5.36× |
| `scan_f32` | `n = 1,048,576, g = 256` | **0.341 ms** (24.61 GB/s) | 1.060 ms (7.91 GB/s) | 3.11× |
| `transpose_f32` | `256 × 256` | **0.121 ms** | 1.006 ms | 8.34× |

*Externer Vergleich (nicht von HCSUDA gemessen): NVIDIA L40S, CUDA 12.8, GEMM 1024³ FP32
30.62 TFLOP/s / FP16 148.95 TFLOP/s. Siehe `benchmarks/baselines/nvidia-l40s-*.json`.*
Für kleine Workloads kann die CPU wegen Dispatch-/Transfer-Overhead gewinnen. `hcsbench` misst
CPU-Wall-Clock um Submit+Wait, **keine** GPU-Timestamp-Queries.

### `hcsinfer` (experimentell, gemessen 2026-12-01)

| Aufgabe | Modus | Ergebnis |
|---|---|---|
| `qwen2.5-1.5b-instruct-q4_k_m.gguf` | `llama-cli` Vulkan (680M) | **367.2 t/s** Prompt, **61.6 t/s** Generation (`1655.8 ms`) |
| `qwen2.5-1.5b-instruct-q4_k_m.gguf` | `llama-cli` CPU (7735HS) | 109.9 t/s Prompt, 33.0 t/s Generation (`1826.4 ms`) |
| `stream-quant` Q4_0 (`SmolLM2-135M-BF16`) | 1 MiB Chunk HDD→RAM | `32.93 ms` (262,144 Elemente, Peak-RAM 1 MiB, Cap 64 MiB) |
| `train` / `train-scratch` / `autoresearch` | Vulkan (680M) | `65.22 ms` / `64.22 ms` / `66.73–68.98 ms` pro Trial |
| `image-studio` Auto-Fit + 2× | lokal | echtes Proof-BMP/PNG (`fit=[1024,576], align=16`) |

`hcsinfer agent-bench` ist ein **3-Prompt-Smoke-Test** (`qwen2.5-1.5b-instruct-q4_k_m.gguf`: 2/3,
`5014.08 ms`) mit substring-basierter Auswertung — **kein SWE-bench**; das Label
`"3-prompt-local-smoke-not-swe-bench"` steht im JSON-Ergebnis.

---

## Ehrliche Kompatibilitätsmatrix

| Bereich | Status | Detail |
|---|---|---|
| Vulkan-GPU-Compute & C-ABI v1 | **Native / Stable** | 25 Kernels, HFlow/HEvent, lineare HGraph, `VkPipelineCache`, `VK_EXT_memory_budget` |
| CPU-Fallback | **Native / Stable** | Scalar + runtime-CPUID AVX2/FMA; auch ohne Vulkan-Treiber |
| `HddRamStreamBuffer` & Model Vault | **Native / Stable** | überlaufsichere F16/Q8_0/Q4_0-Streams, Manifest/SHA-256-Prüfung (`verify_model_manifest.py`) |
| REST & MCP Bridge | **Native / Stable** | Loopback-REST (Bearer-Token, Rate-Limit, Translation-Jobs), MCP `2025-11-25` stdio + opt-in HTTP |
| `hcsinfer` (LLM, Train, Autoresearch, Stream-Quant, ImageStudio) | **Experimental** | externer `llama-cli`/`sd-cli`, echte Läufe dokumentiert; keine stabile Inference-Zusage |
| `hcsgguf --tensors` / J-Space SAE | **Experimental** | begrenzte GGUF-Tabelleninspektion, F32-Weight-Edit, SAE |
| `hcsport` + Compat-Header | **Translated / Experimental** | 13 CUDA-Quellformen + PTX-Scalar-Subset, opt-in APIs |
| `agent-bench` | **Experimental / Smoke** | 3 Prompts, substring-check; nicht SWE-bench |
| NVIDIA CUBIN / SASS | **Unsupported** | keine Ausführung, kein `nvcuda.dll`-Ersatz, kein Treiber-Eingriff |
| Python-Paket `hcsuda` | **Native / Cross-Platform** | `hcsuda-5.0.0-py3-none-any.whl`; CI für Windows/Linux/macOS |

---

## Quick Start

```powershell
cmake --preset windows-tests
cmake --build --preset windows-tests --parallel
ctest --preset windows-tests --output-on-failure

.\build\windows-tests\RelWithDebInfo\hcsdoctor.exe
.\build\windows-tests\RelWithDebInfo\hcsbench.exe --reps 25 --warmup 5
.\build\windows-tests\RelWithDebInfo\hcsinfer.exe llm --model models\qwen2.5-1.5b-instruct-q4_k_m.gguf --prompt "Hello"
.\build\windows-tests\RelWithDebInfo\hcsinfer.exe image-studio --proof-dir docs\screenshots
.\build\windows-tests\RelWithDebInfo\hcsinfer.exe agent-bench --model models\qwen2.5-1.5b-instruct-q4_k_m.gguf
.\build\windows-tests\RelWithDebInfo\hcsgguf.exe --tensors models\qwen2.5-1.5b-instruct-q4_k_m.gguf

pip install artifacts\wheels\hcsuda-5.0.0-py3-none-any.whl
python -c "import hcsuda; print(hcsuda.platform_info())"
```

* **Installer:** `HCSUDA-Setup-x64.exe` (single-file user-mode, unsigniert, SHA-256 `2FD40CCAB8E199CA941619F1C0B6152512CD2068679571E31B20FBA0CA428557`).
* **Masterplan & Research:** [`docs/MASTERPLAN_V5_STABLE.md`](docs/MASTERPLAN_V5_STABLE.md) ·
  [`docs/design/SOTA_LANDSCAPE_2026.md`](docs/design/SOTA_LANDSCAPE_2026.md) ·
  [V5-Multimodal-Plan](docs/PLAN_V5_MULTIMODAL.md) · [Release Notes](docs/release/RELEASE_NOTES.md) ·
  [Known Limitations](docs/KNOWN_LIMITATIONS.md).

---

*Made with love by HCSMedia & timfromhcs.*
