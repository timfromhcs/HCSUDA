# V36 MoE-Umwandlung — Rezept + ehrliche Budget-Rechnung (2026-12-14)

Kein MoE-Checkpoint wird in V36 behauptet. Dieses Dokument ist der konkrete Weg,
nach dem Muster „Sparse Upcycling" (arXiv:2212.05055, Runde-4-Recherche):

## Konkrete Umwandlung für dQwen3.5-0.8B (24 Layer)
1. **Experten-Splitting:** Pro Layer wird die SwiGLU-MLP (`gate_proj`, `up_proj`, `down_proj`,
   intermediate 3584) in N=4 Experten kopiert (identische Startgewichte), Router = neue
   `Linear(hidden=1024, N)`-Schicht mit kleiner Init (Noise σ=0.02), Top-2-Routing + Aux-Loss.
2. **Metadaten:** config erhält `num_experts=4, num_experts_per_tok=2, moe_intermediate_size=3584`;
   Tensor-Namen folgen dem HF-MoE-Schema (`...mlp.experts.{i}.gate_proj.weight`).
   Ein Metadaten-/Tensor-Kopier-Skript ist der erste Implementierungsschritt (bewusst nicht
   in V36 gebaut — Zeitbudget ging in Training/LoRA/HF-Upload/Release).
3. **Training:** Nur Router + Experten-Adapter (LoRA-artig) zuerst, Basis eingefroren;
   das ist die Upcycling-Idee (günstiger Start, dann sparsames Weiter-Trainieren).

## Ehrliche Compute-Abschätzung auf dieser Maschine
- Volle MoE-Weiterbildung (alle Experten, seq1024, Milliarden Tokens) ist auf
  Xeon 4C + Tesla P4 (8 GiB) **nicht** in Sessions leistbar — Größenordnung Wochen.
- Was geht: Router-only-Probe auf Fixtures (wie LoRA-Versuch): Laden + Forward + wenige
  Schritte sind gemessen möglich (LoRA-Lauf: ~2 s/Schritt bei seq16 auf CPU). Daraus folgt
  eine Probe zur Router-Initialisierung, kein trainiertes MoE.
- Qwen3.5-MoE-Schwesterarchitektur (`Qwen3_5Moe...`) existiert im Converter-Pin bereits —
  konvertierbar wäre ein **fertiges** MoE-Modell; ein selbst umgebautes MoE braucht
  llama.cpp-Runtime-Support für die konkrete Variante (vor jedem Training zu prüfen).

## Nächster konkreter Schritt (Folgeplan)
1. `moe_upcycle.py`: MLP-Kopie + Router-Init + config-Metadaten (Unit-Test auf Tensor-Namen).
2. Converter-Probe im gepinnten llama.cpp (Alias wie DiffuQwen35, falls nötig).
3. Router-only-Kurzprobe auf Fixtures mit Loss-Messung.
Erst danach ist „MoE trainieren" ein ausführbares Arbeitspaket statt einer Behauptung.
