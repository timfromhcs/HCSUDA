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
