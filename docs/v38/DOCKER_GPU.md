# V38-008 Docker-GPU auf diesem Host — Befund + Optionen (2026-12-14)

Gemessen: Docker Desktop 29.7.2 läuft, CPU-Container OK.
`docker run --rm --gpus all nvidia/cuda:12.4.1-base-ubuntu22.04 nvidia-smi` →
`nvidia-container-cli: detection error: nvml error: unknown error` (Exit 125).

Ursache (Recherche W3): Die Tesla P4 läuft im **TCC-Modus**, die Quadro P400 im
**WDDM-Modus**. Unter WSL2/GPU-PV wird die TCC-Karte im Gemisch vom NVML im
Container nicht erkannt (bekanntes Muster: NVIDIA-Developer-Forum „Tesla GPU on
Windows Server 2022 not detected in WSL and Docker", microsoft/WSL#12835).

Optionen (alle Owner-Entscheidungen, keine Systemänderung durch Agenten):
1. **P4 auf WDDM umstellen** (`nvidia-smi -g 0 -dm 0` + Neustart): Docker-GPU könnte
   funktionieren, aber die P4 verliert den exklusiven Compute-Modus (Display-Stack,
   geringere Compute-Effizienz, Risiko für Parsec/Display-Setup). Rückweg existiert.
2. **Native Linux-Boot/VM mit GPU-Durchgriff**: sauberster GPU-Pfad, aber neuer Installationszustand.
3. **Cloud-GPU (HF Jobs o. ä.)**: bricht Local-first — nur mit expliziter scoped Freigabe.
4. **Status quo**: CPU-Container-Lane (`Dockerfile.lkm`) + lokale GPU-Nutzung ohne Docker.

Empfehlung: Option 4 bis ein echter GPU-Container-Bedarf entsteht; dann Option 1 als
dokumentierter, reversibler Versuch mit Vorher/Nachher-Beweis (nvidia-smi + Docker-Smoke).

## Update 2026-12-14 (V39, alle Wege gemessen)
- Erhöhter Moduswechsel-Versuch (Owner-UAC bestätigt): `nvidia-smi -g 0 -dm 0` →
  `"Unable to set driver model for GPU 00000000:04:00.0: Not Supported"` —
  die P4 lässt sich auf diesem Treiber **gar nicht** in den WDDM-Modus schalten
  (Current/Pending bleiben TCC, kein Reboot ausstehend).
- Docker mit der **anderen Karte** (Quadro P400, WDDM) versucht: `--gpus all`,
  nur-P400-UUID und CDI (`nvidia.com/gpu=all`) — alle drei scheitern
  (Legacy: NVML-Fehler; CDI: unresolvable devices).
- Ubuntu-WSL2-Distro neu installiert (`wsl --install --no-launch Ubuntu`, UAC bestätigt):
  `/dev/dxg` + `libcuda` vorhanden, aber `/usr/lib/wsl/lib/nvidia-smi` meldet für
  **beide** Karten `Unable to determine the device handle … Unknown Error` /
  `No devices were found`. Die WSL2-GPU-PV-Enumeration selbst ist auf diesem
  Treiber (582.78) mit dieser Kartenkombination kaputt — kein Docker-Problem.
- **Nicht** angefasst: der Windows-Treiber selbst. Der funktionierende
  CUDA-Pfad (Torch auf Tesla P4, gemessen in V34) bleibt unberührt.
  Nächster Hebel wäre ein Treiberwechsel (älter/neuer) — Owner-Entscheid mit Risiko.
