# V37 MoE-1B-Hochrechnung — ehrliche Zahlen (aus gemessenen Raten, 2026-12-14)

Toy-Messung (dim64, seq32, batch16, CPU): ~4 300 Tokens/s für das Spielzeug-MoE.
Das skaliert **nicht** linear auf ein echtes 1B-MoE (dim ~2048, 24+ Layer, vocab 248k):
realistisch sind auf dieser CPU/GPU-Kombination eher **10–500 Tokens/s** für ein
echtes 1B-Training (Annahme explizit genannt, keine Messung am 1B-Modell).

Chinchilla-Größenordnung für 1B Parameter: ~20 Mrd. Trainings-Tokens.
- bei 500 Tok/s: 20e9 / 500 = 4,0e7 s ≈ **463 Tage**
- bei 100 Tok/s: ≈ **6,3 Jahre**
- bei 10 Tok/s: ≈ **63 Jahre**

Fazit: Ein echtes 1B-MoE-Training „von Grund auf“ ist auf diesem einen PC nicht leistbar.
Gangbare Wege (Folgeplan, Owner-Entscheid):
1. HF Jobs (GPU-Flavors) mit Budget — bricht die Local-first-Regel nur mit expliziter
   scoped Freigabe; Kosten vorher schriftlich.
2. Von einem vorhandenen kleinen MoE-Checkpoint feintunen statt from scratch
   (LoRA-Pfad ist in V36 bewiesen lauffähig).
3. Toy-Pipeline (V37-003) als Code-Basis behalten und Datensatz/Checkpoint-Größe
   schrittweise wachsen lassen (10M → 100M), fixiert an gemessenen Loss-Kurven.

Diese Hochrechnung ersetzt keine Messung am 1B-Modell — sie verhindert eine falsche.
