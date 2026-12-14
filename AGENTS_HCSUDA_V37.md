# HCSUDA — AGENTS V37: Gesamtplan ab jetzt bis zum Ende — Teacher(ich)→Student(dQwen), Diffusion-Umwandlung, Custom-MoE-Pipeline, SWE/Agent-Bench, RSI-Loop, dann Merge + Release 17.0.0

> **Owner-Auftrag (2026-12-14):** Benchmarks + SWE-Bench + Agentic-Bench; Teacher-Student
> mit mir (Agent) als Teacher und dem Modell als Student; normale Modelle zu Diffusion/dQwen
> umwandeln; ich als Teacher für ein ganz eigenes 1B-AI-MoE-SHWY-Modell, von Grund auf
> trainiert, mit custom HCSUDA-Backend; mehr in GUI/UI/UX/Android/Windows/Installer,
> mehr Funktionen, Tests, Benchmarks, RSI-Train-Loop, alles Mögliche. Erst Projekt + Netz,
> 6 Runden offene Fragen; dann ein Plan ab jetzt bis ans Ende **aller** Pläne plus diesem,
> in Self-Healing-Loops, so ausführlich wie möglich; dann autonom abarbeiten.
> **Vorgänger:** V28 (Basis), V30 (Gates/Hardware), V33 (Noob-UX/Branding/Mobile/Release-OK),
> V34 (Codex-Look/Android-Browser/Eigen-Training/Docker/CUDA-RE/Parität),
> V35 (Train/Quantize/Merge/GGUF/PTX/MCP), V36 (Diffusions-Sampling/LoRA/MoE-Rezept/HF-Upload).
> Dieser Plan **vereint und beendet** sie: Phase 0 schließt ihre offenen Gates, Phase 1–4
> die neuen Forderungen, Phase 5 ist Merge + Release 17.0.0. Halts: **B-007**, A1, A2, A3, R-03.
> *Made with love by HCSMedia & timfromhcs.*

## 0. Ehrliche Leitplanken (vor allem anderen, nicht verhandelbar)
1. **1B-MoE „from scratch“ ist in dieser Session nicht trainierbar** — und wird nicht vorgetäuscht.
   Chinchilla-Größenordnung (~20 Tokens/Parameter → ~20 Mrd. Tokens für 1B) bei der auf
   dieser Maschine gemessenen Geschwindigkeit (CPU-Slice: ~450 Schritte/min bei winzigen
   Matrizen; Vollmodell seq16: ~2 s/Schritt) ergibt Tage- bis Monatsläufe. V37 liefert daher:
   (a) eine **echte, lauffähige From-Scratch-MoE-Trainings-Pipeline** (Token-Daten → Experten+Router →
   Loss-Kurve vs. dense Baseline gleicher Parameterzahl, auf Spielzeug-Sequenzen),
   (b) die ehrliche Hochrechnung auf 1B (Tokens, Zeit, Hardware), (c) den Weg über
   HF-Jobs als dokumentierte Option (nicht ausgeführt ohne Freigabe).
2. **„Ich als Teacher“** heißt konkret: Ich (der Agent) erzeuge einen klar gekennzeichneten
   Fixture-Datensatz (EN/DE/Tool/Copy-Muster als Token-Sequenzen im Slice-Vokabular plus
   eine Text-Variante für die Doku). Der Student ist das dQwen-Slice-Modell bzw. das
   LoRA-Modell. Gemessen wird nur gegen Baselines desselben Laufs. Meine erzeugten Daten
   sind **synthetisch** und werden als solche gelabelt — keine Qualitätsbehauptung gegenüber
   echten Benchmarks.
3. **Normale Modelle → Diffusion umwandeln:** Der ehrliche, existierende Pfad ist
   Post-Training (Maskierungs-Ziel auf AR-Gewichten), nicht „Umschreiben der Architektur“.
   `scripts/hcs_dlm_posttrain.py` zeigt auf ein nicht vorhandenes Basismodell
   (`models\Qwen3.5-0.8B-Base` fehlt; vorhanden ist dQwen) — V37-002 behebt Pfad/Klasse
   begrenzt oder dokumentiert den Blocker mit Log.
4. Kein neues Release-/Merge-Gate wird abgeschwächt, um schneller „fertig“ zu wirken.

## 1. Recherche — 6 Runden (3 Projekt, 3 Netz, 2026-12-14)

### Projekt-Runde P1 — Teacher/Student/Distillation-Bestand
`scripts/hcs_dlm_teacher_logits.py`, `hcs_dlm_trajectory_cache.py`, `hcs_dlm_distill.py`,
`hcs_distill_student.py`, `hcs_distill_run.py`, `hcs_sdturbo_distill.py` existieren;
`hcs_dlm_posttrain.py` (LoRA, `AutoModelForImageTextToText`, BASE-Pfad fehlt lokal).
→ V37 nutzt den bewährten V36-Slice-Harness als Student-Basis (läuft), statt die
älteren Skripte mit toten Pfaden blind zu reaktivieren; Posttrain-Pfad wird begrenzt geprüft.

### Projekt-Runde P2 — RSI-Train-Loop-Bestand
`hcs_rsi_loop.py`, `hcs_rsi2.py`, `hcs_v31_rsi.py` (zuletzt `RSI_HARNESS_PASS`,
`promotion:false` — der Agent promotet nie selbst). → V37 führt den RSI-Lauf frisch aus
und verknüpft ihn mit dem neuen Teacher-Datensatz (gleicher Seed-Rahmen, ehrliche Scores).

### Projekt-Runde P3 — Bench-Harnesses
`tools/agent_bench/{swe_local.py, agent_bench_v2.py, harness.py, fixtures/local_v1.json}`
laufen als CTest-Selftests (zuletzt grün in 23/23 bzw. 22/22). `hcsbench` frisch gemessen
(48 Kernel-Zeilen, `docs/v30s/bench/`). → V37-004 fährt SWE-local + Agent-Bench v2 frisch,
ergänzt sie um **von mir erzeugte, als synthetisch gelabelte Zusatz-Tasks** und berichtet
F2P/P2P + Partial Credit unverändert ehrlich (keine Hosted-Vergleichswerte).

### Web-Runde W1 — SWE-/Agent-Bench-Methodik 2026
Claw-SWE-Bench (arXiv:2606.12344) misst resolved-rate **plus Kosten**; SWE-bench Verified
trennt Tiers. → Unsere lokalen Zahlen bleiben „lokal, nicht vergleichbar“, werden aber
um Laufzeit/Token-Äquivalent (Steps) ergänzt, wo der Harness es hergibt.

### Web-Runde W2 — Self-Distillation (Born-Again)
Born-Again Networks (arXiv:1805.04770): Student = gleiche Architektur wie Teacher,
Self-Distillation kann den Teacher schlagen. → Genau unser V36-Muster (Basis-Slice =
Teacher, Delta = Student) bekommt in V37 eine zweite Generation: Student der Generation 1
wird Teacher für Generation 2 (Delta₂), gemessen gegen Generation 1. Das ist „ich als
Teacher“ auf Modelle-reinster Ebene zusätzlich zu meinen Fixture-Daten.

### Web-Runde W3 — Small-MoE-from-scratch-Realität
HF-MoE-Handbook, OLMoE (arXiv), Smol-Training-Playbook: MoE aus dem Nichts braucht
Datenmengen im Milliarden-Token-Bereich und Top-K-Router mit Aux-Loss/Load-Balancing.
→ V37-003 baut die Pipeline auf Spielzeug-Ebene echt (Router lernt, Experten spezialisieren
sich messbar), rechnet die 1B-Hochrechnung ehrlich vor und überlässt den echten Lauf
einem Folgeplan mit Daten-/Compute-Budget.

## 2. Pakete V37-000 … 009 (Self-Healing: je Paket Trigger→Hypothese→Fix→2-Ebenen-Verifier→Ledger)

### Phase 0 — Gate-Reparaturen (Blocker für alles)
- **V37-000a UI-Test-Fix.** `rest_serves_self_contained_local_ui` scheitert am
  `http://`-Verbot durch mein Logo-`xmlns` (inzwischen entfernt) → Rebuild
  `windows-release`, `hcs_tests` Exit 0 erwartet (281 passed / 4 skipped / 0 failed).
- **V37-000b Doc-Gate-Fix.** `check-doc-consistency.ps1`: Release-Identität aus
  `docs/release/RELEASE_NOTES.md` (auf 17.0.0 mitführen, Historie behalten) und
  Testmatrix-Zähler (`docs/TEST_MATRIX.md` + README-Paare) auf den **gemessenen**
  Endstand angleichen (erst nach 000a messen!). *Verifier:* `DOC_CONSISTENCY_PASS`.

### Phase 1 — Teacher(ich) → Student(dQwen)
- **V37-001 Teacher-Datensatz + Born-Again-Generation-2.** Ich erzeuge
  `docs/v37/teacher_fixtures.json` (EN/DE/Tool/Copy-Sequenzen im Slice-Vokabular, als
  agent-generiert gekennzeichnet) und erweitere den Trainer um: (a) Training auf
  Teacher-Fixtures, (b) Generation-2-Delta ausgehend vom V36-Attempt-2-Adapter
  (Teacher = Gen-1-Modell). Gemessen: Held-out-NLL vor/nach, Kriterium vorregistriert
  im Rezept (`docs/v37/TRAINING_RECIPE.md`) **vor** dem Lauf. Upload des besseren
  Adapters nach HF nur bei gemessener Verbesserung (Read-back-SHA).

### Phase 2 — Umwandlung normaler Modelle zu Diffusion
- **V37-002 Posttrain-Pfad reparieren oder blockieren.** `hcs_dlm_posttrain.py`:
  BASE auf das vorhandene dQwen-Verzeichnis zeigen, Klassen-Ladung wie im LoRA-Versuch
  (`AutoModel` + manuelles Loss-Ziel für Masken-Sequenzen), **ein** begrenzter Lauf
  (wenige Schritte, Memory-Wache). Erfolg = Loss-Zurve im Log; Misserfolg = Blocker
  mit exaktem Fehler (z. B. fehlender `causal_conv1d`-Kernel → Fallback-Kosten genannt).

### Phase 3 — Custom-MoE von Grund auf (Pipeline-Ebene)
- **V37-003 MoE-Scratch-Pipeline.** `scripts/hcs_v37_moe_scratch.py`: winziges
  Sprachmodell von zufälliger Initialisierung (Embedding, 4 Layer, MLP-Experten ×4,
  Top-2-Router mit Aux-Loss), Training auf generierten Token-Sequenzen (Copy/Pattern),
  Vergleich gegen dense Baseline gleicher Parameterzahl (anderer Seed-Rahmen, gleiches
  Datenbudget). Output: Loss-Kurven beider Modelle + Router-Auslastungs-Histogramm.
  *Erfolgskriterium:* MoE-Loss ≤ Dense-Loss bei gleichem Budget **oder** ehrlicher
  Negativbefund mit Zahlen. Dazu `docs/v37/MOE_1B_HOCHRECHNUNG.md` (Tokens/Zeit/Hardware
  für echtes 1B-MoE, aus den gemessenen Schrittraten extrapoliert).

### Phase 4 — Benchmarks & RSI
- **V37-004 SWE-local + Agent-Bench v2 frisch.** Beide Harnesses unverändert laufen lassen;
  zusätzlich 3 von mir erzeugte, als synthetisch markierte Zusatz-Tasks in einer Kopie
  der Fixture-Datei (Original bleibt unangetastet), Scores getrennt berichten.
- **V37-005 RSI-Loop frisch.** `hcs_v31_rsi.py` + `hcs_rsi2.py` (falls ohne tote Pfade
  lauffähig, sonst Blocker) — `promotion:false` bleibt Invariante.

### Phase 5 — Final-Gates, Merge, Release 17.0.0 (Abschluss aller Pläne)
- **V37-006 Finaler lokaler Lauf:** alle Gates (V30 §8.1 + CTest beide Presets + Rust +
  APK + Installer-Smoke + Python-Validatoren + neue V37-Skripte), frische Benchmarks,
  finale Screenshots (Studio + SHWTY-AVD), README-Endstand (17.0.0, V37-Abschnitt,
  Anti-Veraltungs-Gate PASS), `STATUS_CURRENT.md` auf den Endstand.
- **V37-007 Push → Cloud-CI → PR → Merge** (alle Jobs `success`, kein `cancelled`).
- **V37-008 Release 17.0.0:** Tag auf `main`, Release-Assets (Installer via
  `installer/make_installer.ps1` bzw. Workflow), SHA256SUMS-Download-Verifikation,
  Vercel-HTTP-200, Ledger-Fortschreibung, deutscher Abschlussbericht mit ehrlicher
  Offene-Punkte-Liste (B-007, A1–A3, R-03, 1B-MoE-Volltraining, QLoRA-binary, Termux-Lizenz).

## 3. Stop-Regeln
Je Paket ≤3 Versuche → Blocker-Record. Keine Behauptung ohne Messung im selben Ledger.
`SKIP ≠ PASS`. Der Release ist der letzte Schritt, nicht ein Zwischen-Label.

*Made with love by HCSMedia & timfromhcs.*
