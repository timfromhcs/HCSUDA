# HCSUDA — AGENTS V45: Lange Trainingsläufe mit LR-Schedule + Plateau-Eval, Backend-Verdrahtung der Trainingsmetriken, moderne GUI (Desktop+Mobile), Release 17.0.2

> **Owner-Auftrag:** Mehr zu langem Training, Benchmarks, Train-Eval-Loss und Learning-Rate
> (besser), Backend besser verdrahten (alles on par), bessere mobile + Desktop-GUI,
> alles. 10 Suchen lokal + 10 im Web; auf Basis allen Wissens aus dem Chat + Kontext +
> neuem Wissen ein viel ausführlicherer Plan ab hier bis zur nächsten Version, mit neuer
> README am Ende, neuem Release und Main-Merge, proven + benchmarked, neue Screenshots,
> E2E — alles. Dann autonom abarbeiten (alles erlaubt).
> **Vorgänger:** V28–V44 (V44: GGUF↔ONNX-Roundtrip, From-Scratch-Suite, Bench-Batterie).
> Veröffentlicht: **v17.0.1** (signiert). Diese Runde liefert **v17.0.2**.
> Halts unverändert: **B-007**, A2, A3. Keine Gewichte in Git; Schlüssel nie im Repo.
> *Made with love by HCSMedia & timfromhcs.*

## 0. Was „besser“ in V45 konkret heißt (vorregistriert)
1. **Langes Training mit Schedule statt fixer LR:** Slice-Lauf über **2000 Iterationen**
   mit Cosine-Decay (0,4 → 0,02) und Eval-Kurve alle 250 Schritte; Erfolg = Held-out-NLL
   < **1,128787** (V36-Beststand) im selben Eval-Protokoll. Nichts wird ohne Kurven-Fläche behauptet.
2. **LoRA-Resume statt Neustart:** Der publizierte V43-LoRA-Adapter wird mit halber LR
   (5e-4) um 100 Schritte fortgesetzt; Erfolg = Held-out < 6,158 (sein Endwert).
   Das ist der „Self-Learning“-Loop: Messung → kleiner Schritt → erneute Messung.
3. **Backend-Verdrahtung:** `/api/v1/rsi/status` liefert zusätzlich die **echten aktuellen
   Trainingsmetriken** (letzte Slice-/LoRA-Ergebnisse aus `artifacts/…/metrics.json` +
   `lora_result.json`, read-only, fail-closed: Felder fehlen statt zu erfinden) und das
   Studio zeigt sie im Train-Tab an — Progress wird damit vom Server-Stand statt von
   Platzhaltertexten gespeist (Web-Runde W4: Status-API-Muster).
4. **GUI:** Desktop behält V42-CSS + bekommt die Live-Metriken-Anzeige; Mobile bekommt
   A11y-Grundlagen (48dp-Touchziele, Content-Descriptions, W6) ohne Layout-Bruch.
5. **Release 17.0.2:** Patch-Bump (additive Verdrahtung + Trainings-Artefakte als Doku),
   volle Gates, Merge, Tag, Release-Workflow, Installer signieren + verifizieren,
   README/STATUS auf den Endstand — Proven, Benchmarked, Screenshots, E2E.

## 1. Recherche — 10 Projekt-Runden (2026-12-14)
- **P1 LR-Stand:** Slice-Trainer nutzen konstantes SGD-LR (0,4 war lokal optimal, Sweep V43);
  LoRA SGD 1e-3 (V39/V43); Suite AdamW 3e-3/2e-3. **Kein Schedule existiert** → V45-001 führt Cosine ein.
- **P2 Eval-Beststände:** Slice 1,128787 (V36), LoRA-heldout 6,158@175 (best 6,100@125, V43),
  Suite-dense/moe End-Losses 2,914/2,780 (V44). Alle im selben Protokoll reproduzierbar.
- **P3 REST-Status:** `/api/v1/rsi/status` meldet nur `report_present` für den v11-Pfad —
  aktuelle Metriken (artifacts/v36|v43) werden **nicht** verdrahtet (echte Lücke → V45-003).
- **P4 QLoRA-Endpoint:** `/api/v1/qlora/train` existiert (Settings-integrated, CPU/Vulkan-Schalter);
  Studio-Button verdrahtet. Backend-Verdrahtung baut darauf auf, statt daneben.
- **P5 Studio-Train-JS:** `runRsiBtn` holt `/rsi/status`, schreibt Canvas + `rsiLossText`;
  Anzeige-Erweiterung ist ein kleiner JS-Block auf demselben Fetch.
- **P6 MCP:** 12 Tools, `tools/call` + Live-Tabelle; Fortschritts-Tools fehlen nicht,
  aber Trainingsmetriken sind (noch) keine MCP-Ressource — bleibt REST (Skill verweist darauf).
- **P7 Mobile-UiKit:** Token-System (dp(), rounded()) vorhanden; Chips ohne explizite
  48dp-Mindesthöhe und ohne Content-Descriptions → V45-004 schließt genau das.
- **P8 Bench-Batterie:** `hcs_v44_bench_all.py` bündelt 4 Suiten in einem Kommando (grün).
- **P9 Artefakt-Metriken:** `artifacts/v36|v43/**/metrics.json` + `lora_result.json` existieren
  lokal (gitignored) — die Verdrahtung liest sie read-only zur Laufzeit des Servers.
- **P10 Release-Maschinerie:** Bump-Skript-Muster (V39), Release-Workflow (windows-2022),
  Signier-Skript + Zertifikat im User-Store, SHA256SUMS-Reproduktion — alles bewährt vorhanden.

## 2. Recherche — 10 Web-Runden (Browse/Chrome, 2026-12-14)
- **W1 LR-Schedules:** Warmup + Cosine-Decay ist der dokumentierte Standard (D2L/Unsloth/TensorTonic);
  LoRA-LR-Skalierung über Rang/Alpha beachten. → Cosine 0,4→0,02 für den Slice-Langlauf.
- **W2 Checkpoint-Wahl:** Held-out-basierte Auswahl schlägt Endpunkt-Training
  (arXiv „Validation Criteria Affect Checkpoint Selection“) → Eval-Kurve + Bestwert berichten,
  nicht nur den letzten Schritt. (Unser LoRA-Lauf speichert am Stopp-Punkt — im Bericht benannt.)
- **W3 Loss-Kurven lesen:** Plateau ≠ Stopp-Grund automatisch; Overfitting zeigt sich als
  divergierende Train-/Held-out-Kurven (V43 LoRA: Held-out stieg nach Schritt 125 leicht).
- **W4 Status-APIs:** 200 + Status-Ressource / 202+Polling / SSE sind die Muster —
  unser Polling-Fetch im Studio erfüllt das; die Verdrahtung ergänzt nur die Datenquelle.
- **W5 Responsive GUI 2026:** Fluid Layouts + Container-nahe Regeln + sichtbare Fokuszustände —
  V42-CSS ist die Basis, V45 fügt nur die Metrik-Anzeige hinzu.
- **W6 Mobile-A11y:** 48dp-Touchziele + Content-Descriptions sind Material-Baseline
  (developer.android.com) — exakt die V45-004-Schritte.
- **W7 Diffusions-Curriculum:** Maskierungs-Schwere als Curriculum (arXiv 2609.01449 u. a.)
  stützt unser Level-basiertes Corrupt-Sampling im Slice-Trainer.
- **W8 Bench-Reproduzierbarkeit:** Warmup + Wiederholungen + Median + feste Eingaben —
  unser hcsbench-/Battery-Protokoll bleibt Maßstab.
- **W9 SemVer:** Patch = abwärtskompatible Fixes/Verdrahtung → 17.0.1 → **17.0.2** korrekt.
- **W10 Docs-as-Code:** README-Frische per CI-Gates (Version/Doc-Konsistenz) — vorhanden und grün zu halten.

## 3. Pakete V45-000 … 007
### Phase 0 — Lange Läufe (Training zuerst, GUI/Backend danach)
- **V45-001 Slice-Langlauf mit Cosine.** `scripts/hcs_v45_train.py` (aus V37-Harness):
  2000 Iterationen, Cosine-LR 0,4→0,02, V34-Fixtures + Teacher-KL 0,25, Eval alle 250
  (Held-out-NLL + Sampling wie bisher). *Erfolg:* Endwert < 1,128787 → HF-Upload (`v45/`)
  mit Read-back; sonst Kurve als Befund in `docs/v45/TRAINING_RESULT.md`.
- **V45-002 LoRA-Resume.** `scripts/hcs_v45_lora_resume.py`: Basis + V43-Adapter laden,
  100 Schritte @ lr 5e-4, Held-out-Eval alle 25. *Erfolg:* Held-out < 6,158 → Upload
  (`v45/lora_resume/`), sonst Befund. (QLoRA-4bit bleibt Nicht-Lauf, dokumentiert.)

### Phase 1 — Backend-Verdrahtung (on par)
- **V45-003 `/api/v1/rsi/status` + Trainingsmetriken.** C++: optionale Felder
  `training:{slice_heldout_nll, lora_heldout_loss, sources:[…]}` aus den vorhandenen
  `artifacts/**/metrics.json` + `lora_result.json` lesen (erste gefundene Zahl je Quelle,
  Datei-Fehler → Feld weglassen, nie 500). Framing-Test um einen Assert auf das Feld ergänzen
  (existiert die Datei im CI-Checkout nicht, bleibt der Assert auf Feld-Optionalität fixiert:
  `b'"training"' in resp or b'report_present' in resp` — nein: sauberer ist, den Test auf
  das Vorhandensein von `promotion_enabled:false` zu lassen und `training` nur additiv zu prüfen,
  wenn die Artefakte im Runner liegen; die Test-Assertion wird entsprechend bedingt formuliert).
  Studio-JS: `rsiLossText` um die Metrik-Zeile ergänzen, wenn Felder vorhanden.
  *Verifier:* lokaler Server + curl (Feld sichtbar), Browser-Snapshot Train-Tab, CTest grün.
- **V45-004 Mobile-A11y.** `MainActivity`: Content-Descriptions für Modelle-/Send-Buttons,
  Chip-Mindesthöhe 48dp in `buildCommandChips`, keine Layout-Änderung sonst.
  *Verifier:* APK-Bau + AVD-Screenshot + uiautomator-Dump zeigt `content-desc` an beiden Buttons.

### Phase 2 — Benchmarks & Doku
- **V45-005 Bench-Batterie + README.** Batterie um die V45-Trainingsläufe als Doku-Zeilen
  ergänzen (keine neuen Zahlen erfinden), README-Abschnitt V45 (Training/Backend/GUI),
  Headless-Matrix erneut fahren (Studio-Änderung), Hashes in `docs/v40/SCREENSHOTS.md` spiegeln.

### Phase 3 — Hard Gates + Release 17.0.2 (Loop-Ende)
- **V45-006 Hard-Gate-Lauf:** CTest (release voll), Rust (beide Modi), Repo-Gates, Framing-Test,
  WASM, APK-Bau, Secret-Scan, `git diff --check`. Roter Punkt → zurück in die Phase (≤3 Runden).
- **V45-007 Merge + Release:** PR mergen; Bump 17.0.2 (Gate-Dateien); Tag; Release-Workflow;
  Installer laden → signieren (`scripts/sign_release.ps1`) → Silent-Test → Asset ersetzen →
  SHA256SUMS neu → Download-Verifikation; Doku-PR (STATUS_CURRENT/RELEASE_NOTES/README);
  Abschlussbericht deutsch mit ehrlicher Offene-Punkte-Liste.

## 4. Stop-Regeln
Wie gehabt. „Besser“ nur gegen die in §0 genannten Schwellen im selben Protokoll.
Backend liest Artefakt-Metriken read-only — fehlt die Datei, fehlt das Feld (kein Ratefehler).

*Made with love by HCSMedia & timfromhcs.*
