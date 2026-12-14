# V41-001 ZLUDA vs. HCSUDA — was ZLUDA ist und wo wir besser (und wo nicht) sind

Quellen (Web-Runden W1–W4, 2026-12-14): ZLUDA-DeepWiki (Architektur, PTX-Translation,
API-Interception), NVIDIA-EULA-Berichte (TechPowerUp/Wccftech), chipStar/SYCL-Vergleich.

## Was ZLUDA ist
ZLUDA übersetzt CUDA auf AMD-Hardware in zwei Schritten:
1. **API-Interception:** Es fängt Aufrufe der CUDA-Treiber-API in fremden Binaries ab
   (DLL-Redirection/Prozess-Injektion) und leitet sie auf seine eigene Implementierung um.
2. **PTX→AMDGPU-Translation:** Kernel im PTX-Format werden zur Laufzeit in AMDGPU-Code
   übersetzt und dort ausgeführt. Ergebnis: unmodifizierte CUDA-Apps laufen auf AMD-GPUs.

## Gegenüberstellung
| Dimension | ZLUDA | HCSUDA (dieses Repo) |
|---|---|---|
| Ansatz | Laufzeit-Interception + PTX→AMDGPU-JIT | Source/PTX → HCSIR → Vulkan-SPIR-V/GLSL + CPU-Orakel (`hcsport`, `hcscc`, `hcsuda-ptx`) |
| Zielhardware | AMD (ROCm/AMDGPU) | Vendor-neutral Vulkan (hier P400) + CPU-Referenz |
| Fremd-Binaries | ✔ laufen unverändert | ✘ nicht unser Ziel — wir portieren Source/PTX, die wir besitzen oder portieren dürfen |
| Fehlerverhalten | best-effort (Übersetzungsfehler = Laufzeitfehler in der App) | **fail-closed**: unbekannte Opcodes/Architekturen werden abgelehnt, gemessen (Integer-PTX, sm_60) |
| Beweis der Korrektheit | Laufzeit-Tests der jeweiligen Apps | **Parität gegen CPU-Orakel** je Operation + Rust↔C++-Byteparität + `verified:true` im Bench-Protokoll |
| Rechtliches | NVIDIA-EULA untersagt Übersetzungslayer für CUDA-SW; ZLUDA war zeitweise offline | Keine Interception, keine Binary-Redistribution — Übersetzung eigener/handlesbarer Quellen |
| Pascal-Fall | AMD-Ziel, Pascal irrelevant | PTX→HCSIR ist der einzige zukunftsfeste Weg (CUDA 13 streicht Offline-Compile < sm_75) |

## Wo HCSUDA besser ist (belegbar)
- **Prüfbarkeit:** Jede Operation hat ein CPU-Orakel und Toleranzmessung (z. B. FFI-Vulkan
  |diff| < 1e-5 im Test, Matmul-Diff-Messungen auf der P4).
- **Fail-closed:** Nicht unterstütztes wird benannt statt falsch ausgeführt (AtomicAdd,
  Integer-PTX, sm_60 — alles als `unsupported` in Scan/Tests sichtbar).
- **Vendor-neutral + CPU-Fallback:** Derselbe Kernel läuft auf Vulkan-Geräten beliebiger
  Hersteller und rein auf CPU — ZLUDA ist auf AMD festgelegt.
- **Rechtssicherheit:** Kein Hooking fremder Prozesse, keine CUDA-Binary-Umverteilung.

## Wo ZLUDA strukturell voraus ist (ehrlich)
- **Binary-Kompatibilität:** Unmodifizierte CUDA-Apps laufen — das ist bei uns explizit kein Ziel.
- **PTX-Abdeckung:** ZLUDAs JIT deckt ein Vielfaches der PTX-ISA ab; unsere Pipeline deckt
  heute 8 FP32-Opcodes + die eigene Kernel-Bibliothek (36) ab. Wachsen kann das nur über
  gemessene Korpus-Erweiterung (V38/V41), nicht über Behauptungen.
