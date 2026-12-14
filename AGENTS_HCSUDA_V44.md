# HCSUDA — AGENTS V44: Train-from-Scratch mit Lehrer-Daten, GGUF↔ONNX-Roundtrip, Safetensors→GGUF gehärtet, GUI-Progress-Verifizierung, lokale Benchmark-Batterie

> **Owner-Auftrag:** Mehr zu Train-from-Scratch mit mir als Teacher für lokale Modelle;
> GGUF→ONNX und umgekehrt; Safetensors→GGUF; bessere GUI/UI/UX; besseres Train (normal +
> Diffusion); bessere Progress-Verifizierung; mehr lokale Benchmarks. 10 Runden Web +
> 10 Runden Projekt, dann Plan + autonom abarbeiten. Alles erlaubt.
> **Vorgänger:** V28–V43 (V43: LoRA-Plateau 6,158 auf HF, SWE-Real-Bugs, RSI).
> Veröffentlicht: **v17.0.1** (signiert). Halts: **B-007**, A2, A3. Keine Gewichte in Git.
> *Made with love by HCSMedia & timfromhcs.*

## 0. Leitplanken (aus den 20 Runden)
1. **From-scratch ≠ 1B-Behauptung.** Der vorhandene Suite-Trainer (`hcs_train_suite.py`,
   byte-vocab 256, dense + MoE aus Zufalls-Init) wird mit **von mir erzeugten Textdaten**
   (Repo-Doku-Auszüge, als synthetisch/trainiert-dokumentiert gelabelt) begrenzt trainiert
   und gegen seine eigene Baseline (Init-Loss) gemessen. Skalierung auf 1B bleibt die
   dokumentierte Hochrechnung aus V37 — kein Fake.
2. **GGUF↔ONNX ist Gewichts-Container-Konvertierung, keine Graph-Übersetzung.**
   GGUF→ONNX: Tensoren werden per gguf-py gelesen, F16/Q8_0-dequantisiert und als
   ONNX-Initializer in einer gültigen ONNX-Datei abgelegt (Identity-Ausgaben für die
   ersten Tensoren als Nachweis der Ladbarkeit) — **kein** ausführbarer Modellgraph, wird so benannt.
   ONNX→GGUF: zurück über gguf-py-Writer (F32); Roundtrip-Beweis = Tensorzahl + Stichprobenwerte.
3. **Safetensors→GGUF** bleibt der gehärtete V35-Pfad (Pin + Alias-Patch + hcsgguf-Verify);
   V44 nutzt ihn nur als Eingangsformat für den Roundtrip, keine neue Converter-Magie.
4. **Progress-Verifizierung in der GUI** heißt: Die Studio-Train-Ansicht zeigt echte
   Server-Werte (RSI-Status/Job-Progress), nicht Platzhalter — geprüft per Browser-Snapshot
   und Headless-Shot der Train-Tab. Wo kein Live-Wert existiert, wird das ehrlich beschriftet.
5. **Benchmark-Batterie** = ein Kommando, das alle lokalen Benches frisch fährt und in
   einer Tabelle mit Datum/Kommandos zusammenfasst (hcsbench-Stichprobe, SWE-Runner,
   V32-Bench, RSI, LoRA-Kurve aus den Artefakten). Keine Hochrechnung als Messung.

## 1. Recherche — 10 Projekt-Runden (2026-12-14)
- **P1 GGUF→ONNX:** Kein Converter im Repo (`hcs_convert.py` ist Manifest-Fixture ohne Ausführung;
  `hcsgguf` inspiziert nur Header). Lücke ist echt → V44-002 baut sie als Skript.
- **P2 ONNX→GGUF:** Ebenfalls kein Pfad im Repo (nur Erwähnungen in Adaptern); gguf-py-Writer
  liegt im gepinnten llama.cpp (`external/`, V35) — nutzbar für den Rückweg.
- **P3 Safetensors→GGUF:** V35-Pfad bewiesen (F16 1,52 GB + Q8_0 812 MB, `hcsgguf`-Verify,
  Patch-Datei im Repo). Header-Inspektor `hcs_v32_safetensors_header.py` vorhanden.
- **P4 From-Scratch:** `hcs_train_suite.py` — dense-llm + moe-llm (byte-level, JSONL-Loader,
  Modi per CLI), V8-Stand mit Agent-Eval-Gate; mein V37-MoE-Scratch war eine parallele Miniatur.
- **P5 Progress-GUI:** Train-Tab mit QLoRA-Sektion + RSI-Loss-Canvas existiert;
  `/api/v1/rsi/status` liefert echte Werte (Framing-Test assertet `v11_integrity`).
- **P6 Progress-API:** Job-Endpoints mit `progress`-Feld (Download-Jobs :1437),
  Translation-Jobs unter `/api/v1/jobs/` — Fortschrittsanzeige ist angebunden möglich.
- **P7 Bench-Inventar:** hcsbench (36 Kernel), SWE-Local (6 Fixtures inkl. V43),
  Agent-Bench v2, V32-DLM-Bench, RSI-Harness, WASM-Test — eine Batterie bündelt sie.
- **P8 Diffusion-Trainer:** `hcs_dlm_*` (Adapter/Distill/Posttrain/Runtime/Teacher-Logits/
  Trajectory-Cache) — Posttrain in V37 repariert + gemessen (8,867→7,910).
- **P9 Normal-LLM-Trainer:** `train_agent_qlora.py` + `train_shwty_lora.py` (ChatML) +
  Suite aus P4 — QLora wirklich gelaufen ist nur der fp32-LoRA-Pfad (V36/V39/V43).
- **P10 Convert-Stufen:** `hcs_convert.py`-Manifest (hf→lora_fuse→onnx→gguf→target) ist
  Validierung ohne Ausführung — V44 gibt der Kette erstmals echte Teilstücke (GGUF↔ONNX).

## 2. Recherche — 10 Web-Runden (Browse/Chrome, 2026-12-14)
- **W1 GGUF→ONNX:** Kein kanonisches Tool; Wege laufen über Dequantisierung der Tensoren
  (gguf-py-Reader) und Neuaufbau — Graph-Semantik geht dabei verloren (ehrliche Grenze).
- **W2 ONNX→GGUF:** Existierende Community-Tools (zonnx u. a.) bestätigen: Tensor-Mapping
  ist der harte Teil, nicht das Schreiben der Datei.
- **W3 Safetensors→GGUF:** Offizieller llama.cpp-Weg (convert_hf_to_gguf.py) mit
  Chat-Template-/Metadaten-Pflege — exakt unser V35-Pfad.
- **W4 From-scratch-Methodik:** Tokenizer + Daten + Skalierungsgesetze (Chinchilla);
  kleine Modelle aus dem Nichts sind Lehr-/Pipeline-Beweise, keine Produktmodelle.
- **W5 Diffusion-from-scratch:** MDLM/LLaDA-Rezepte brauchen Milliarden Tokens —
  lokale Wahrheit bleibt Post-Training (wie V36/V37).
- **W6 Progress-Dashboards:** Loss-Kurven + Checkpoint-Verifikation + Eval-Gates sind
  der Standard; UI muss Zustand (läuft/fertig/fehlerhaft) unmissverständlich zeigen.
- **W7 Bench-Methodik lokal:** TTFT/Token-Raten nur unter gleichen Bedingungen messen
  (Warmup, Wiederholungen, feste Eingaben) — unser hcsbench-Protokoll erfüllt das.
- **W8 GGUF-Formate:** Q4_K/Q8_0-Blockstrukturen (Dequant-Mathematik) — für den
  Roundtrip wird F16 (unsere Konvertierung) als verlustärmste Basis gewählt.
- **W9 ONNX-Quantisierung:** DequantizeLinear/Initializer-Modell der ONNX-Welt —
  Stütze für die Container-Entscheidung in §0.2.
- **W10 Teacher-Distillation:** Synthetische Daten brauchen Qualitätskontrolle
  (Dedup, Filter, Held-out-Trennung) — unsere Fixture-Grenzen werden im Rezept benannt.

## 3. Pakete V44-001 … 006
### Phase 0 — V43-Abschluss
- **V43-Rest:** V43-STATUS finalisieren (LoRA-Long-Upload + Sweep-Befund eingetragen),
  README-V43-Abschnitt ist gesetzt; nichts Code-Offenes aus V43.

### Phase 1 — Formate: GGUF ↔ ONNX (Roundtrip-Beweis)
- **V44-001 GGUF→ONNX.** `scripts/hcs_v44_gguf_to_onnx.py`: liest `artifacts/v35/dqwen3.5-0.8b-f16.gguf`
  per gguf-py, dequantisiert alle Tensoren nach F32, schreibt eine gültige ONNX-Datei
  (Initializer + Identity-Ausgaben der ersten 3 Tensoren) nach `artifacts/v44/`.
  *Verifier:* `onnx.load` + Checker, Tensorzahl = GGUF-Zahl (284), Stichproben-Max-Diff ≤ 1e-3
  gegen die GGUF-Werte an 3 Indizes. Deps: `onnx` in die venv installieren (Version im Ledger).
- **V44-002 ONNX→GGUF (Rückweg).** `scripts/hcs_v44_onnx_to_gguf.py`: liest die ONNX-Initializer,
  schreibt GGUF (F32) mit gguf-py-Writer, Metadata `general.architecture=hcsuda-roundtrip`.
  *Verifier:* `hcsgguf`-Inspektion (v3, 284 Tensoren) + Stichprobenwerte gegen ONNX.

### Phase 2 — Train from scratch mit Lehrer-Daten
- **V44-003 Suite-Lauf (dense + moe).** Lehrer-Korpus erzeugen: Textauszüge aus Repo-Doku
  (README/STATUS-Docs, als Trainingsdaten dokumentiert) als JSONL im Loader-Format der Suite;
  `hcs_train_suite.py moe-llm --steps 300` und `dense-llm --steps 300` laufen lassen, Loss-Kurven
  + Eval-Gate-Ausgaben in `docs/v44/SCRATCH_RESULT.md`. *Verifier:* beide Läufe Exit 0 mit
  fallenden Losses; Init-Loss vs. End-Loss tabelliert (kein Qualitäts-Anspruch darüber hinaus).

### Phase 3 — GUI-Progress-Verifizierung
- **V44-004 Train-Tab ehrlich machen.** Studio-Train-Tab per Browser prüfen: RSI-Loss-Canvas
  und QLoRA-Sektion zeigen echte Server-Werte oder sind als „kein Live-Wert“ beschriftet;
  falls ein Platzhalter ohne Datenbindung existiert, auf `/api/v1/rsi/status` verdrahten
  (kleiner JS-Eingriff) oder ehrlich kennzeichnen. *Verifier:* Browser-Snapshot + Headless-Shot
  des Train-Tabs; UI-Tests grün.

### Phase 4 — Lokale Benchmark-Batterie
- **V44-005 Bench-Batterie.** `scripts/hcs_v44_bench_all.py`: fährt hcsbench-Stichprobe
  (vecadd/matmul, beide Geräte), SWE-Runner (V43), V32-Bench, RSI-Harness, WASM-Test und
  schreibt `docs/v44/BENCHMARKS.md` mit Datum, Kommandos, Exit-Codes und den Kernzahlen.
  *Verifier:* ein Kommando, Exit 0, Tabelle ohne erfundene Werte (jede Zahl aus einem Artefakt).

### Phase 5 — Hard Gates + Merge
- **V44-006** Alle Gates (CTest, Rust beide Modi, Repo-Skripte, APK falls berührt, Secret-Scan),
  PR nach `main`, volle Cloud-CI, Merge, `main`-Abgleich, deutscher Abschlussbericht.
  Kein neues Release (Dev-Stand auf v17.0.1).

## 4. Stop-Regeln
Wie gehabt. Konvertierungen werden nur mit Checker-/Inspektor-Beweis als „fertig“ geführt;
ein ONNX-Container ohne Graph ist eine *ehrliche* Teil-Leistung und wird so genannt.

*Made with love by HCSMedia & timfromhcs.*
