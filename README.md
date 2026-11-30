![HCSUDA — HCS Unified Compute Runtime](ui/assets/brand/hcsuda-logo.svg)

# HCSUDA

[![CI](https://github.com/timfromhcs/HCSUDA/actions/workflows/ci.yml/badge.svg)](https://github.com/timfromhcs/HCSUDA/actions/workflows/ci.yml)
[![Python Wheels](https://github.com/timfromhcs/HCSUDA/actions/workflows/wheels.yml/badge.svg)](https://github.com/timfromhcs/HCSUDA/actions/workflows/wheels.yml)
[![Release: v4.0.0-rc.2](https://img.shields.io/badge/release-v4.0.0--rc.2-brightgreen.svg)](https://github.com/timfromhcs/HCSUDA/releases/tag/v4.0.0-rc.2)
[![Cloud Studio](https://img.shields.io/badge/cloud-WebGPU%2FWASM%20%2B%20Browser%20AI-brightgreen.svg)](https://hcsuda-webgpu-demo.vercel.app)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

**Repository:** <https://github.com/timfromhcs/HCSUDA><br>
**Cloud Playground (standalone WebGPU/WASM demo):** <https://hcsuda-webgpu-demo.vercel.app>

**HCS Unified Compute Runtime** — a local-first, cross-vendor **Vulkan 1.4 + CPU (AVX2/FMA)** compute
runtime with a stable C ABI, 25 verified kernels, `HddRamStreamBuffer` for bounded HDD→RAM
quantization, CUDA-source migration, a local REST/MCP bridge, an experimental `hcsinfer`
LLM/training/image-studio CLI, cross-platform Python wheels and a browser studio.

> **Status: `v4.0.0-rc.2` — Release Candidate, NOT stable `v4.0.0`.**
> **Gemessene Gates (2026-11-30):** **212/212** HCS-Tests (`windows-tests`, Vulkan), **212/212** unter
> `windows-validation` (VK_LAYER_KHRONOS_validation, zero errors), **208/208** CPU-only,
> **2/2 CTest** in allen Profilen, hosted CI [`46526542600`](https://github.com/timfromhcs/HCSUDA/actions/runs/46526542600)
> `success` (9/9 Jobs) und Wheels [`46526542620`](https://github.com/timfromhcs/HCSUDA/actions/runs/46526542620)
> `success` (3/3) auf `0137462`. Wheel `hcsuda-4.0.0a1-py3-none-any.whl` und `WASM_TEST_PASS kernels=21`.
> **Offene Blocker für `v4.0.0` stable:** Code-Signatur (A1), Clean-VM-QA (A2), Cross-Vendor-GPU-QA
> (A3) — Details im [Masterplan](docs/MASTERPLAN_V4_STABLE.md).
> **Non-affiliation:** HCSUDA ist unabhängig und **nicht** mit NVIDIA verbunden oder unterstützt.
> „CUDA" ist eine Marke von NVIDIA und wird hier nur beschreibend für Migration/Kompatibilität genutzt.

---

## Visuals (echte Aufnahmen, keine Mockups)

### 1. HCSUDA Control Center (lokale OLED-Dark-Konsole)
![HCSUDA Control Center](docs/screenshots/ui-dashboard.png)
*Aufgenommen vom laufenden lokalen REST-Dienst auf Radeon 680M (Vulkan 1.4.315). Nicht verfügbare
Hardwaresensoren sind explizit als „Not exposed by this driver/API" markiert.*

### 2. Cloud WebGPU / WASM Studio (Vercel, eigenständige Demo)
![HCSUDA Cloud WebGPU Studio](docs/screenshots/webgpu-studio.png)
*<https://hcsuda-webgpu-demo.vercel.app>: 6 Tabs mit Transformers.js WebGPU/WASM, J-Space-Visualizer,
ONNX/GGUF-Inspector + Q4_0/Q8_0-Dequant-Lab, syntaktischem `autoresearch`, CUDA-Playground und
Photo/Lightroom Auto-Fit + 2× Upscale. **Diese Demo ist nicht die native Runtime.***

### 3. `ImageStudio` Auto-Fit + 2× Lightroom Upscale
![HCSUDA ImageStudio 2x Upscale Proof](docs/screenshots/studio-upscale-2x.png)
*Echtes 512×320-Beispiel, lokal erzeugt durch `hcsinfer image-studio --proof-dir docs/screenshots`
(`fit=[1024,576], align=16`).*

---

## Einordnung in die Landschaft 2026 (quellenbasiert, kein SOTA-Claim)

| Funktion | LM Studio | Ollama | vLLM | Jan | HCSUDA `v4.0.0-rc.2` |
|---|---|---|---|---|---|
| Engine | `llama.cpp` / MLX | `llama.cpp` | eigener Serving-Stack (PagedAttention) | `llama.cpp` | **eigene Vulkan-Runtime + `llama-cli`-Adapter (experimentell)** |
| Cross-Vendor | CUDA/ROCm/Metal/Vulkan | CUDA/ROCm/Metal/CPU | CUDA/ROCm/Intel (Linux) | CUDA/Vulkan/Metal | **Vulkan-fähige Geräte; AMD 680M getestet, Intel/NVIDIA ungeprüft** |
| CUDA-Quellmigration | Nein | Nein | Nein | Nein | **`hcsport` (13 Formen) + opt-in Compat-Header** |
| HDD→RAM-Quant-Puffer | Nein | Nein | Nein | Nein | **`HddRamStreamBuffer` (F16/Q8_0/Q4_0)** |
| Training / Autoresearch | Nein | Nein | Nein | Nein | **`hcsinfer train`, `train-scratch`, `autoresearch` (experimentell)** |
| J-Space / GGUF-Tools | Nein | Nein | Nein | Nein | **`hcsgguf --tensors`, `JSpaceProjector` (experimentell)** |
| Lizenz | App proprietär (frei) | MIT | Apache-2.0 | Apache-2.0 | **MIT, local-first, kein Telemetrie-Zwang** |

**Ehrliche Einordnung:** Die meisten Desktop-/CLI-Runtimes nutzen unter der Haube dasselbe
`llama.cpp`; kontrollierte Tests zeigen, dass Build-Flags und Konfiguration mehr ausmachen als das
Etikett der Runtime. HCSUDA behauptet **keine** Überlegenheit bei Chat-UX, Multi-User-Serving oder
CUDA-Binärkompatibilität. Der Nutzen liegt in der Kombination aus Vulkan-Runtime, Migration,
HDD-bewusstem Speicher und lokaler Steuerung. Vollständige Quellen und Grenzen:
[`docs/design/SOTA_LANDSCAPE_2026.md`](docs/design/SOTA_LANDSCAPE_2026.md).

---

## Gemessene Benchmarks (echte Hardware, keine synthetischen Behauptungen)

Referenzmaschine: **AMD Ryzen 7 7735HS** (8C/16T) + **AMD Radeon 680M** (RDNA 2, UMA,
Vulkan 1.4.315, Windows 11 Pro 10.0.26200). Rohdaten und Methodik: `benchmarks/baselines/`.

### Compute-Kernels (`hcsbench --reps 5 --warmup 2`)

| Kernel | Workload | Vulkan (680M) | CPU (7735HS AVX2) | Speedup |
|---|---|---|---|---|
| `vecadd_f32` | `n = 1,048,576` | **0.276 ms** (45.59 GB/s) | 0.958 ms (13.14 GB/s) | 3.47× |
| `matmul_f32` | `256 × 256 × 256` | **0.154 ms** (217.89 GFLOP/s) | 1.817 ms (18.46 GFLOP/s) | 11.80× |
| `reduce_sum_f32` | `n = 1,048,576` | **0.207 ms** (20.28 GB/s) | 0.971 ms (4.32 GB/s) | 4.69× |
| `scan_f32` | `n = 1,048,576` | **0.426 ms** (19.67 GB/s) | 0.971 ms (8.64 GB/s) | 2.28× |
| `transpose_f32` | `256 × 256` | **0.139 ms** | 0.884 ms | 6.36× |

*Externer Vergleich (nicht von HCSUDA gemessen): NVIDIA L40S, CUDA 12.8, GEMM 1024³ FP32
30.62 TFLOP/s / FP16 148.95 TFLOP/s. Siehe `benchmarks/baselines/nvidia-l40s-*.json`.*
Für kleine Workloads kann die CPU wegen Dispatch-/Transfer-Overhead gewinnen; das wird so
berichtet. `hcsbench` misst CPU-Wall-Clock um Submit+Wait, **keine** GPU-Timestamp-Queries.

### `hcsinfer` (experimentell)

| Aufgabe | Modus | Ergebnis |
|---|---|---|
| `SmolLM2-135M-Q4_K_M.gguf` | `llama-cli` Vulkan | 701.5 t/s Prompt, 179.9 t/s Generation |
| `Qwen3-1.7B-Q4_K_M.gguf` | `llama-cli` Vulkan | 172.7 t/s Prompt, 59.6 t/s Generation |
| `stream-quant` Q4_0 | 1–2 MiB HDD→RAM | 41.90 / 56.28 ms, Peak-RAM 1–2 MiB (Cap 64 MiB) |
| `train-scratch` / `autoresearch` | Vulkan | 77.12 ms / 71.4–73.6 ms pro Trial |
| `image-studio` Auto-Fit + 2× | lokal | echtes Proof-BMP (siehe oben) |

`hcsinfer agent-bench` ist ein **3-Prompt-Smoke-Test** mit substring-basierter Auswertung —
**kein SWE-bench**, kein Maß für Coding-Fähigkeit; das LABELL `"3-prompt-local-smoke-not-swe-bench"`
steht im JSON-Ergebnis.

---

## Ehrliche Kompatibilitätsmatrix

| Bereich | Status | Detail |
|---|---|---|
| Vulkan-GPU-Compute & C-ABI v1 | **Native / Stable** | 25 Kernels, HFlow/HEvent, lineare HGraph, `VkPipelineCache`, `VK_EXT_memory_budget` |
| CPU-Fallback | **Native / Stable** | Scalar + runtime-CPUID AVX2/FMA; auch ohne Vulkan-Treiber |
| `HddRamStreamBuffer` | **Native / Stable** | überlaufsichere F16/Q8_0/Q4_0-Streams im RAM-Budget |
| `hcsinfer` (LLM, Train, Autoresearch, Stream-Quant, ImageStudio) | **Experimental** | externer `llama-cli`/`sd-cli`, echte Läufe dokumentiert; keine stabile Inference-Zusage |
| `hcsgguf --tensors` / J-Space SAE | **Experimental** | begrenzte GGUF-Tabelleninspektion, F32-Weight-Edit, SAE |
| `hcsport` + Compat-Header | **Translated / Experimental** | 13 CUDA-Quellformen + PTX-Scalar-Subset, opt-in APIs |
| `agent-bench` | **Experimental / Smoke** | 3 Prompts, substring-check; nicht SWE-bench |
| NVIDIA CUBIN / SASS | **Unsupported** | keine Ausführung, kein `nvcuda.dll`-Ersatz, kein Treiber-Eingriff |
| Python-Paket `hcsuda` | **Experimental** | `hcsuda-4.0.0a1-py3-none-any.whl`; CI für Windows/Linux/macOS |

---

## Quick Start

```powershell
cmake --preset windows-tests
cmake --build --preset windows-tests --parallel
ctest --preset windows-tests --output-on-failure

.\build\windows-tests\RelWithDebInfo\hcsdoctor.exe
.\build\windows-tests\RelWithDebInfo\hcsbench.exe --reps 5 --warmup 2
.\build\windows-tests\RelWithDebInfo\hcsinfer.exe llm --model models\SmolLM2-135M-Q4_K_M.gguf --prompt "Hello"
.\build\windows-tests\RelWithDebInfo\hcsinfer.exe image-studio --proof-dir docs\screenshots
.\build\windows-tests\RelWithDebInfo\hcsinfer.exe agent-bench --model models\SmolLM2-135M-Q4_K_M.gguf
.\build\windows-tests\RelWithDebInfo\hcsgguf.exe --tensors models\SmolLM2-135M-Q4_K_M.gguf

pip install artifacts\wheels\hcsuda-4.0.0a1-py3-none-any.whl
python -c "import hcsuda; print(hcsuda.platform_info())"
```

* **Installer:** `HCSUDA-Setup-x64.exe` (single-file user-mode, unsigniert, SHA-256 auf dem Release).
* **Release-Readiness (vorbereitet, nicht publiziert):** [`docs/release/V4_STABLE_READINESS.md`](docs/release/V4_STABLE_READINESS.md).
* **Masterplan & Research:** [`docs/MASTERPLAN_V4_STABLE.md`](docs/MASTERPLAN_V4_STABLE.md) ·
  [`docs/design/SOTA_LANDSCAPE_2026.md`](docs/design/SOTA_LANDSCAPE_2026.md) ·
  [V4-Plan](docs/PLAN_V4_UNIFIED.md) · [V5-Plan](docs/PLAN_V5_MULTIMODAL.md) ·
  [Agent Skill](docs/skills/hcsuda-agent-skill.md).

---

*Made with love by HCSMedia & timfromhcs.*
