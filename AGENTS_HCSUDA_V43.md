# HCSUDA — AGENTS V43: Trainieren bis gut ist (gemessen), SWE-/Agent-Bench mit echten Repo-Bugs, RSI/Self-Learning, GUI-Phasen — Self-Healing-Loop bis alles geht, Hard Gates am Ende

> **Owner-Auftrag:** Solange trainieren, bis das Custom-Modell gut ist, und es auf
> SWE-Bench + Agentic-Bench mit echten Programmierfehlern und anderen Tests benchmarken.
> 10 Runden Suche (Benchmark, Train, RSI, Self-Learning, LoRA/QLoRA, Backend, GUI/UI/Frontend,
> MCP), dann ein besserer, längerer, neuerer Plan, in dem alles gehen muss ohne Blocker,
> autonom bis alles geht, Hard Gates am Ende im Loop — danach abarbeiten.
> **Vorgänger:** V28–V42 (V42: CSS-Modernisierung, Teacher-Skill, Gen4-Negativbefund).
> Veröffentlicht: **v17.0.1** (signiert). Halts: **B-007**, A2, A3.
> *Made with love by HCSMedia & timfromhcs.*

## 0. Was „gut“ hier heißt (vorregistriert, nicht verhandelbar)
Ein Custom-Modell gilt in V43 als **gut**, wenn **alle** folgenden Messwerte in ein und
demselben Lauf-Bericht stehen und die Schwellen reißen:
1. **Slice:** Held-out-NLL < 1,128787 (V36-Beststand) bei Sampling-Eval mitprotokolliert
   (Exact darf 0,0 bleiben — strukturell dokumentiert, aber dann ist „gut“ nur NLL-basiert und wird so benannt).
2. **LoRA (Vollmodell):** Held-out-Pattern-Loss fällt über ≥200 Schritte monoton fallend bis
   zu einer Plateau-Phase (relative Verbesserung < 1 % über 50 Schritte) — Endwert wird berichtet,
   egal ob 8,751 (V39-Stand) unterschritten wird oder nicht.
3. **Bench:** Die neuen SWE-Local-Aufgaben (echte Bug-Muster aus der Repo-Historie) werden vom
   Harness mit Gold-Patch 100 % resolved und mit No-op 0 % — sonst ist der Harness-Aufbau falsch,
   nicht das Modell.
„Bis alles geht“ heißt: Jeder Loop endet in einem der drei Zustände **PASS (gemessen)**,
**NEGATIV (gemessen schlechter, mit Zahlen)** oder **BLOCKER (mit Evidenz)** — nie in einer Behauptung.

## 1. Recherche — 5 Projekt-Runden (2026-12-14)
- **P1 SWE-Harness:** `tools/agent_bench/swe_local.py` — FIXTURES mit `base_files`,
  `test_files`, `f2p`/`p2p`, `gold_patch` via `patch()`-Helper; `selftest()` schreibt
  `predictions.jsonl` (Gold + No-op), materialisiert in Temp-Verzeichnisse, graded mit
  F2P×0,7 + P2P×0,3. Erweiterbar, ohne den Bestand zu brechen (Runner-Skript hängt Fixtures an).
- **P2 Agent-Bench:** `agent_bench_v2.py` + `harness.py` + `fixtures/local_v1.json`
  (3 Aufgaben mit Sub-Checks/Partial Credit); CTest-Selftests grün.
- **P3 RSI:** `hcs_v31_rsi.py` (PASS, promotion:false) + `hcs_rsi2.py --self-test`
  (PASS) + `hcs_rsi_loop.py` (braucht peft/transformers — jetzt installiert, aber
  trajectory-pflichtig; bounded nur, wenn Datenlage es hergibt, sonst Blocker-Vermerk).
- **P4 LoRA-Trainer:** `hcs_v36_lora.py` — SGD lr 1e-3, r8 q/v, seq16, ~2,1 s/Schritt CPU;
  200 Schritte ≈ 7 min. Periodisches Held-out-Eval fehlt (nur Ende) → V43-002 ergänzt es.
- **P5 GUI-Stand:** Studio-CSS modernisiert (V42-001, fluide Typo/Focus/Blur), Headless-Matrix
  steht; Android-17.0.1-APK im AVD verifiziert. GUI-Restarbeit in V43 ist nur Re-Shoot + Doku.

## 2. Recherche — 5 Web-Runden (Browse/Chrome, 2026-12-14)
- **W1 SWE-Bench-Methodik:** FAIL_TO_PASS/PASS_TO_PASS-Trennung, Harness-Ausführung in
  isolierten Umgebungen, `resolved` nur bei beiden Listen — unser lokaler Harness spiegelt das.
- **W2 Bench-Design:** Spec-Oracle-Lücken (arXiv:2606.12344-Umfeld) und Judge-Bias warnen:
  Tests müssen die Spezifikation wirklich prüfen; Gold-Scores sind kein Modell-Beweis.
  → Unsere neuen Aufgaben bekommen je einen Negativ-Test (No-op muss scheitern).
- **W3 RSI/Self-Learning:** Bounded Self-Refinement mit Promotions-Gates (Gain + Safety +
  Entropy) ist der dokumentierte Stand; unbegrenzte Selbst-Promotion ist ein Anti-Pattern.
  → `promotion:false` bleibt Invariante, RSI-Läufe werden als Messungen geführt.
- **W4 LoRA-Hyperparameter:** LR ist der dominante Hebel (Unsloth-Guide, arXiv „Vanilla LoRA
  may suffice“); Plateau-Erkennung über Held-out statt Trainings-Loss ist der ehrliche Stopp.
- **W5 QLoRA/Pascal:** bitsandbytes-Kernel für Pascal (cc 6.1) sind historisch, in aktuellen
  Builds der Community-Listen nicht mehr erste Klasse — QLoRA auf der P4 bleibt ein
  dokumentierter Nicht-Lauf, bis jemand die Kernels darauf beweist; LoRA-fp32 ist der Pfad.

## 3. Pakete V43-000 … 007 (Self-Healing: je Paket Trigger→Hypothese→Lauf→Verifier→Ledger)
### Phase 0 — V42-Abschluss
- **V43-000** CSS-Rebuild-Screenshots: Nach dem `windows-release`-Rebuild (läuft) Headless-Matrix
  erneut fahren (4 Studio-Größen), Hashes in `docs/v42/SCREENSHOTS.md`; CTest-UI-Tests grün halten.
  Gen4-Befund (1,190810, nicht publiziert) ist in `docs/v42/STATUS.md` zu führen.

### Phase 1 — SWE-Bench mit echten Repo-Bugs
- **V43-001 Real-Bug-Aufgaben.** `scripts/hcs_v43_swe_realbugs.py`: hängt 3 Fixtures an den
  SWE-Local-Harness an, die **echte, in dieser Session gefundene Bugs** als Python-Miniaturen
  nachbauen: (1) `http://`-Substring im Inline-SVG bricht den Self-Contained-UI-Test,
  (2) Resume-Offset im Downloader (`.part`-Größe wird doppelt gezählt),
  (3) Versions-Drift (Header 17.0.1 vs. Release-Notes 17.0.0 muss fehlschlagen).
  Je Fixture: buggy `base_files`, Tests (`f2p` schlägt fehl, `p2p` läuft), `gold_patch`.
  *Verifier:* Runner meldet Gold = alle resolved, No-op = 0 resolved, Partial-Credit-Zahlen im Log.

### Phase 2 — Trainieren, bis gut ist (mit Plateau-Stopp)
- **V43-002 LoRA-Langlauf.** `hcs_v36_lora.py` um periodisches Held-out-Eval (alle 25 Schritte)
  und Plateau-Stopp (< 1 % über 50 Schritte, max 300) ergänzen — als separate Kopie
  `scripts/hcs_v43_lora_long.py`, Original unverändert. Daten: Pattern-Sequenzen (wie V39)
  plus Teacher-Fixure-Tokenfolgen als zweiter Held-out-Satz. *Verifier:* Loss-Kurve im JSON,
  End-Adaper nur bei Held-out < 8,751 (V39-Stand) nach HF-MCP hochladen (Read-back).
- **V43-003 Slice-LR-Sweep.** Zwei kurze Läufe ab Basismodell (lr 0.05 und 0.2, 480 it.,
  V34-Fixtures, Teacher-KL 0.25): Hypothese — der V36-Beststand (lr 0.4) ist lokal optimal;
  wenn keiner < 1,128787 landet, ist der Beststand als „gut“ bestätigt und Gen-Zweig endet.

### Phase 3 — RSI/Self-Learning
- **V43-004 RSI-Läufe.** `hcs_v31_rsi.py` + `hcs_rsi2.py --self-test` frisch ausführen und
  protokollieren; `hcs_rsi_loop.py` nur angehen, wenn Trajektorien-Daten im Repo existieren
  (sonst Blocker-Vermerk „keine Traces“ statt Scheinlauf).

### Phase 4 — GUI/Android-Stand schärfen
- **V43-005** Nach den V42-Screenshots: README-GUI-Abschnitt auf die neue Matrix zeigen
  (Links/Hashes), Android-Status (17.0.1-APK) in `docs/v42/STATUS.md` spiegeln.

### Phase 5 — Hard Gates (Loop-Ende, alle müssen grün sein)
- **V43-006 Hard-Gate-Lauf:** CTest (release, voll), Cargo-Workspace (beide Shim-Modi),
  Repo-Gates komplett, SWE-Runner (V43-001) grün, WASM-Test, APK-Bau, Secret-Scan,
  `git diff --check`. Jeder rote Punkt = zurück in die jeweilige Phase (max. 3 Runden,
  dann Blocker-Record statt Merge).
- **V43-007 PR + Merge + Abschlussbericht** (deutsch, ehrliche Offene-Punkte-Liste).

## 4. Stop-Regeln
Wie gehabt. „Gut“ ist nur, was §0 gemessen erfüllt; Plateau ist ein legitimes Ende,
kein Fehlschlag — und kein Grund, die Schwelle nachträglich zu senken.

*Made with love by HCSMedia & timfromhcs.*
