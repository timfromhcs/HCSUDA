# V40 GPU-Bridge — beide Karten, alle Wege, exakte Fehler (2026-12-14)

## Hardware (gemessen)
| GPU | PCI | CC | Modus | Rolle |
|---|---|---|---|---|
| Tesla P4 (GPU 0) | 0000:04:00.0 | 6.1 | **TCC** | Compute (kein Display) |
| Quadro P400 (GPU 1) | 0000:05:00.0 | 6.1 | **WDDM** | Display + Vulkan |

Treiber 582.78 (CUDA 13.0 laut `nvidia-smi`). Keine `.wslconfig` vorhanden.

## Matrix: Weg × Karte × Ergebnis
| Weg | P4 (TCC) | P400 (WDDM) |
|---|---|---|
| Windows nativ (Torch-CUDA / Vulkan) | ✅ läuft (V34-Messungen) | ✅ läuft (hcsbench/validation) |
| Docker `--gpus all` (legacy runtime) | ❌ `nvidia-container-cli: detection error: nvml error: unknown error` | ❌ gleicher Fehler |
| Docker nur-P400-UUID | — | ❌ gleicher NVML-Fehler |
| Docker CDI (`nvidia.com/gpu=all`) | ❌ `CDI device injection failed: unresolvable devices` | ❌ gleich |
| Docker ohne GPU | ✅ CPU-Container laufen (29.7.2) | — |
| WSL2 Ubuntu nativ (`/usr/lib/wsl/lib/nvidia-smi`) | ❌ `Unable to determine the device handle for GPU0: 0000:04:00.0: Unknown Error` | ❌ GPU1 gleichlautend, `No devices were found` |
| Moduswechsel P4→WDDM (`nvidia-smi -g 0 -dm 0`, erhöht) | ❌ `Unable to set driver model … Not Supported` (Current/Pending bleiben TCC) | n/a (bereits WDDM) |

WSL-Ebene ist vorhanden (`/dev/dxg`, `libcuda.so` in beiden Distros) — die
**Enumeration** der PCI-Geräte schlägt im Treiber/GPU-PV-Pfad fehl, nicht bei Docker.
Das deckt sich mit dem NVIDIA-Forum-Thread zur identischen Meldung bei TCC-Karten
(Web-Runde W3) und dem bekannten TCC/WDDM-Gemisch-Problem unter WSL2.

## Was funktioniert (die Brücke, die wir haben)
- **Windows-CUDA:** Torch 2.7.1+cu126 auf der P4 (Parität gemessen, V34).
- **Windows-Vulkan:** P400 über HCSUDA-Validation/bench (assistant-gemessen grün).
- **Linux-CPU:** Docker-CPU + CI-Linux-Lane (grün).
- **PTX-Pfad:** `sm_61`-PTX → HCSIR → Vulkan/CPU (13 Parity-Tests) — der Pascal-taugliche
  Übersetzungsweg, unabhängig von GPU-PV (CUDA 13 streicht Offline-Compile < sm_75 ohnehin).

## Owner-Hebel (nicht ausgeführt)
1. **Treiberwechsel** (älterer, WSL2-liquid gelisteter Treiber oder Long-Term-Branch):
   einziger realistischer Weg zu GPU-PV — Risiko: CUDA-13-Funktionen/Torch-Pfad neu verifizieren.
2. **Native Linux-VM mit GPU-Durchgriff** (Hyper-V Discrete DDA): sauber, aber neuer Installationszustand.
3. **Cloud-GPU (HF Jobs):** bricht Local-first, nur mit scoped Freigabe + Kostenrahmen.
Empfehlung: Weg 4-Status quo (Windows-CUDA/Vulkan + Linux-CPU) bis ein konkreter
GPU-Container-Bedarf entsteht; dann Hebel 1 als reversibler Versuch mit Vorher/Nachher-Beweis.
