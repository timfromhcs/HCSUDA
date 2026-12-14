# HCSUDA — AGENTS V36: Diffusions-Sampling ins Training, eigenes Custom-Qwen (LoRA/QLoRA), MoE-Weg, HF-Upload — auf Basis V30–V35

> **Owner-Auftrag:** Diffusions-Sampling ins Training bringen; eigene Custom-Modelle
> trainieren (von Noise auf ~1B-Niveau, mit Teacher); alles on par (Rust/C-API/Vulkan/CPU),
> mehr CUDA-Port, bessere UI/UX/GUI/API/MCP, bessere Android-App; alles beweisen/testen;
> Custom-Modelle selbst auf Hugging Face hochladen; QLoRA+LoRA; MoE-Training direkt.
> **4 Recherche-Runden** 2026-12-14 (s. §2). **Basis:** V35 (vereint V30/V33/V34) — dieser
> Plan ersetzt ihn nicht, er setzt ihn fort. Halts unverändert: B-007, A1–A3, R-03.
> *Made with love by HCSMedia & timfromhcs.*

## 0. Ehrliche Machbarkeits-Linie (vor jedem Training entschieden)

| Forderung | Auf dieser Maschine (Xeon 4C, 16 GiB, Tesla P4 8 GiB) | V36-Umsetzung |
|---|---|---|
| „Von Noise auf 1B-Niveau trainieren“ | 1B-Modell **from scratch** (MDLM/LLaDA-Rezept: Milliarden Tokens) ist in einer Session nicht seriös machbar — jede gegenteilige Behauptung wäre gefälscht | Was geht: **Diffusions-Post-Training** der vorhandenen consented 0,8B-Gewichte (dQwen) mit echter Sampling-Schleife; Skalierungspfad (Daten/Compute) wird als Rezept dokumentiert, nicht behauptet |
| Teacher | 9B-Teacher-Lauf ist B-007-blockiert (OOM) | Teacher = das consented dQwen-Basismodell selbst (Trajektorien: Unmasking-Reihenfolge/Konfidenz auf Fixtures) + Selbst-Destillation auf dem Slice; 9B bleibt nur als dokumentierter Nicht-Lauf |
| QLoRA/LoRA | peft fehlt in der venv (transformers/numpy/tokenizers jetzt installiert); P4 cc6.1 mit torch-cu126 läuft | Begrenzter LoRA-Lauf auf CPU (fp32, seq16, wenige Schritte, Memory-Wache ≥6 GiB frei) **oder** GPU, gemessen an Loss vor/nach; QLoRA nur falls bitsandbytes auf Pascal läuft (sonst ehrlicher Blocker) |
| MoE direkt trainieren | Dense→MoE-Upcycling (arXiv:2212.05055) braucht Router-Training über viele Schritte | V36 liefert: Upcycling-**Rezept + Konvertierungs-Skript für LLM-Metadaten** (Experten = MLP-Kopien-Doku) und einen ehrlichen „nicht in dieser Session trainiert“-Eintrag; kein Fake-MoE-Checkpoint |
| HF-Upload selbst | HF-MCP ist mit `timfromhcs` verbunden; CLI war unauthentifiziert (V32) | Upload des **kleinen** V34/V36-Adapters + Metriken/Rezept in das bestehende Repo `timfromhcs/hcsuda-dqwen3.5-0.8B-dlm` versuchen (Read-back-SHA Pflicht); bei Ablehnung Blocker mit Log. **Keine** 1,5-GB-Gewichte-Uploads in V36 ohne Owner-Login-Bestätigung |

## 1. Ausgangsstand (gemessen, aus V34/V35)
- V34-Slice-Training: Held-out-NLL 3,462565 → **1,523570** (240 it.), Adapter SHA `2769d55f…`.
- GGUF-Export des dQwen-Basismodells gelungen (F16, 284 Tensoren, SHA `7AF4688B…`,
  Patch `docs/v35/llama_cpp_diffuqwen35.patch`); Diffusions-Semantik ist im GGUF/llama.cpp
  **nicht** enthalten (Gewichte als `qwen35`-Textarchitektur) — genau diese Lücke adressiert V36.
- `llama-quantize`-Build aus Pin b13099 läuft (Hintergrund) → Q8_0-Vergleich ausstehend.
- AVD-Beweis: Modelle-Dialog + Shell + ONNX-Laden belegt (Screenshots v30s).
- Offen: Studio-Finalscreenshots, Push→CI→PR-Merge, Release 17.0.0.

## 2. Recherche — 4 Runden (Browse/Chrome, 2026-12-14)
1. **MDLM/LLaDA-Training & Compute:** MDLM (arXiv:2406.07524, SUBS-Maskierung) und
   LLaDA zeigen: gutes dLLM-Training ist Daten-/Compute-hungrig (Milliarden Tokens).
   → Post-Training auf vorhandenen Gewichten ist der ehrliche lokale Pfad.
2. **Sampling-Politiken:** Confidence-Remasking ist settings-abhängig (arXiv:2606.12232,
   arXiv:2512.09106 „Learning Unmasking Policies“). → V36 misst die Sampling-Schleife
   (greedy confidence unmasking, Schritte 8/16/32/64) als eigene Metrik statt nur NLL.
3. **QLoRA/LoRA-Pipeline:** Standardweg peft-LoRA → Merge → GGUF (`llm_qlora`-Rezepte);
   8-GB-GPU genügt für 0,8B problemlos — Pascal-Support von bitsandbytes ist der Engpass.
   → LoRA zuerst (ohne 4-bit-Quantisierung), Loss-Messung vor/nach auf Fixture-Batch.
4. **MoE-Upcycling:** Aus dense MLP-Kopien + Router initialisieren, dann weiter-trainieren
   (arXiv:2212.05055). → Rezept + Metadaten-Konverter für unsere 0,8B; Training selbst
   wird als Folgeschritt mit Datenbudget geführt, nicht vorgetäuscht.

## 3. Pakete V36-001 … 008 (> Ausführungsreihenfolge)
- **V36-001 Sampling-Training (Kern).** Trainer v2 (`scripts/hcs_v36_train.py`, aus V34-Harness
  abgeleitet): (a) Fixture-Satz vergrößert (generierte Copy-/Pattern-Aufgaben EN+DE+Tool,
  feste Seed-Liste im Rezept), (b) Training wie V34 (delta auf realer Slice), (c) **neu:**
  Sampling-Eval — Start all-MASK, iterativ höchskonfidentestes Token-unmasken bis zur
  Schrittzahl, Exact-Match gegen Ziel für steps ∈ {8,16,32,64}, vor (delta=0) und nach Training.
  *Erfolgskriterium (vorregistriert):* Sampling-Exact (steps=32) steigt gegenüber delta=0
  und Held-out-NLL ≤ V34-Stand 1,523570. Rezept in `docs/v36/TRAINING_RECIPE.md` **vor** dem Lauf.
- **V36-002 Lehrer-Trajektorien.** Aus dem Basismodell (delta=0) auf den Fixtures die
  Unmasking-Reihenfolge erzeugen und als Zusatzsignal im Trainer nutzen (Gewicht im Rezept
  fixiert); ob es hilft, entscheidet die Messung desselben Laufs (A/B: mit/ohne Teacher-Term —
  falls zeitlich nur ein Lauf möglich: mit Teacher-Term, Baseline = V34 ohne).
- **V36-003 LoRA-Vollmodell-Versuch.** peft installieren; `DiffuQwen35` per
  `trust_remote_code=True` auf CPU fp32 (seq16) laden, LoRA (r=8, q/v) wenige Schritte auf
  Fixture-Batch, Loss vor/nach loggen, Adapter nach `artifacts/v36/lora/` speichern.
  Memory-Wache: Start nur bei ≥8 GiB frei; Abbruch protokollieren. QLoRA (bnb-4bit) nur als
  separater, klar markierter Versuch, falls LoRA läuft.
- **V36-004 HF-Upload (eigenes Custom-Modell).** V34/V36-Adapter + `metrics.json` +
  `TRAINING_RECIPE.md` in `timfromhcs/hcsuda-dqwen3.5-0.8B-dlm` hochladen (HF-MCP),
  Read-back-SHA abgleichen; Modellkarte um V36-Abschnitt ergänzen (gemessene Zahlen,
  Toy-Grenzen). Scheitert der Upload (Auth/Größen-Limit), Blocker mit exaktem Fehler +
  CLI-Fallback-Anweisung an Owner. **Keine** Basis-Gewichte (1,5 GB) ohne Owner-Bestätigung.
- **V36-005 MoE-Weg (Rezept + Metadaten).** `docs/v36/MOE_UPSAMPLING.md`: Experten-Splitting
  der 0,8B-MLPs, Router-Init, Trainingsbudget-Abschätzung (Schritte/Tokens/Compute auf
  dieser Maschine ehrlich hochgerechnet), was für ein echtes MoE-Training fehlt.
  Kein Checkpoint-Anspruch.
- **V36-006 Quantize-Abschluss.** Q8_0 aus V35-Build (falls gebaut): Größenvergleich
  F16 vs Q8_0 + `hcsgguf`-Verify; Ergebnis in `docs/v35/GGUF_PIPELINE.md` fortschreiben.
- **V36-007 On-par-Nachweis.** Die V34-Paritäts-Tabelle um den neuen Trainer ergänzen:
  derselbe Slice-Lauf auf CPU (Referenz) — GPU-Lauf des Trainers wäre `+` (P4), wird aber
  nicht behauptet, wenn nicht gelaufen. C-API/Rust/Vulkan/CPU-Stand bleibt wie V34 belegt.
- **V36-008 Final-Gates → Merge → Release 17.0.0** (wie V35 Phase 4): Screenshots final,
  Push, Cloud-CI alle grün, PR-Merge, Tag, Release-Assets verifiziert, README final,
  `STATUS_CURRENT` fortgeschrieben.

## 4. Stop-Regeln
Wie V35 §4. Jede Trainings-Behauptung braucht die Messung im selben Ledger. „Besser“ gilt
nur gegen die vorregistrierte Baseline desselben Laufs. HF-Upload nur mit Read-back-SHA.

*Made with love by HCSMedia & timfromhcs.*
