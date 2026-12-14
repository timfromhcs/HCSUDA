# HCSUDA — AGENTS V42: Modernere responsive GUI (Studio + Android), Teacher-Skill (Agent→Student via MCP/API), Gen4-Training, Bug-Hunt, README on par

> **Owner-Auftrag:** GUI in App + PC moderner, responsiver, schöner (alle Teile);
> mehr Diffusion-LLMs + normale LLMs mit Trainer-LLMs und mir selbst als Teacher
> per API und MCP als Skill; ausbauen/verbessern (CUDA-Clone, Backend, Tests, Bugs);
> README besser on par. 10 Runden Web + Lokal, dann Self-Healing-Plan bis alles geht,
> alles erlaubt (Admin), dann autonom abarbeiten.
> **Vorgänger:** V28–V41 (V41: ZLUDA-Vergleich, Modell→Vulkan, PTX-Korpus).
> Veröffentlicht: **v17.0.1** (signierter Installer, self-signed chain).
> Halts unverändert: **B-007**, A2, A3. Diese Runde liefert Dev-Stand ohne neues Release.
> *Made with love by HCSMedia & timfromhcs.*

## 0. Leitplanken
- GUI-Änderungen sind CSS/HTML-begrenzt (kein Framework-Umbau), mit Vorher/Nachher-Beweis
  (Headless-Viewport-Matrix) und bestehenden UI-Tests (Capture/A11y/Keyless) als Regressionsschutz.
- Der Teacher-Skill beschreibt den **realen** Pfad: Agent erzeugt Fixtures → Trainer-Skripte
  (`hcs_v37_train.py`, `hcs_v36_lora.py`, `hcs_dlm_posttrain.py`) → Messung → Upload nur bei
  Verbesserung. MCP-Tools im Skill sind die echten (`hcsuda_status`, `hcsuda_list_devices`,
  `hcsuda_list_models`, `hcsuda_inspect_model`, `hcsuda_probe_backends` … aus `mcp_server.cpp`).
- Trainingserfolg wird nur gegen die vorregistrierte Baseline (1,128787) behauptet.
- Alles Erlaubte (Admin) wird nur über UAC-mit-Owner-Klick oder revertible Schritte genutzt.

## 1. Recherche — 5 Projekt-Runden (2026-12-14)
- **P1 Studio-CSS:** 411 Zeilen, Breakpoints 960/640, Reduced-Motion vorhanden,
  Grid mit `auto-fit/minmax` gut — aber keine fluiden Schriftskalierungen (`clamp`),
  kein `:focus-visible`-System, Appbar ohne Blur/Sticky-Feinschliff.
- **P2 Skills:** 2 Skills registriert (`hcsuda-core`, `hcsuda-app-shell` mit Frontmatter
  name/description); Registry-Gate zählt und parst sie. Ein dritter Skill ist additiv sicher.
  Korrektur am Bestand: `hcsuda-core/SKILL.md` nennt MCP-Tools falsch (`hcs_runtime_info`
  statt real `hcsuda_status` …) — V42-002 korrigiert das mit.
- **P3 MCP-Tests:** `test_stdio.py` prüft `tools/list` nicht hart auf 12 (nur Existenz),
  Live-Tabelle im Studio zeigt alle Tools — ein neuer Skill braucht keine Server-Änderung.
- **P4 Test-Inventar:** `tests/{api,inference,installer,android,python}` + CTest (23) +
  Rust-Workspace; der Framing-Test erzwingt OpenAPI-Routen-Abdeckung (in V40 genutzt).
- **P5 Trainer:** Gen2 (lr 0.4 auf Gen1) wurde schlechter — Hypothese für Gen4:
  niedrigere LR (0.1) beim Fortsetzen vermeidet Überschießen; gleiche Fixtures/Seed-Familie.

## 2. Recherche — 5 Web-Runden (Browse/Chrome, 2026-12-14)
- **W1 Responsive 2026:** Fluid Typography (`clamp()`), Container-nahe Layouts statt
  nur Breakpoints, Motion mit Reduced-Motion-Respekt — direkt auf unser Token-System anwendbar.
- **W2 Agent Skills:** Progressive Disclosure (Metadaten→Body→Ressourcen), kleine
  SKILL.md mit klaren Triggern; Skills ≠ MCP (Skills = Wissen, MCP = Tools).
- **W3 Teacher-Student:** On-Policy-/Multi-Teacher-Distillation (MOPD, arXiv:2606.30406)
  und Trace-Based-Distillation für Masked-Diffusion — unser Gen-Ziel (Teacher-Fixtures +
  KL-Term) ist die lokale Miniatur davon.
- **W4 Visual Regression:** Baseline-Screenshots pro Viewport, CI-Diffs, A11y-Checks;
  unsere Headless-Matrix (V40) ist die lokale Entsprechung — V42 ergänzt Light-Theme.
- **W5 README 2026:** Value Proposition oben, Quickstart in <5 Min, Beweise statt
  Behauptungen, Badges nur für Wahres — unsere Struktur trägt das bereits; V42 schärft
  die V42-Sektion + Screenshot-Verlinkung nach.

## 3. Pakete V42-001 … 006
- **V42-001 Studio-CSS-Modernisierung.** In `studio.css`: fluide Typo-Skala via `clamp()`
  für h1/h2/KPI, sichtbare `:focus-visible`-Ringe, sticky Appbar mit Backdrop-Blur
  (mit Fallback), sanftere Karten-Hover (nur transform/opacity, Reduced-Motion-sicher),
  `scroll-behavior` nur ohne Reduced-Motion. Keine HTML-Strukturänderung.
  *Verifier:* Headless-Matrix neu gefangen (4 Größen), `hcs_ui_capture/a11y/keyless` grün.
- **V42-002 Teacher-Skill + Core-Korrektur.** Neuer Skill `skills/hcsuda-trainer-teacher/SKILL.md`
  (Trigger: Training/Distillation/Teacher→Student; Body: Fixture-Erzeugung → Trainer-Aufruf →
  Messung → Upload-Kriterien → Stop-Regeln; Ressourcen: Rezepte V36/V37/V39).
  `hcsuda-core/SKILL.md`: falsche Tool-Namen auf die echten (`hcsuda_*`) korrigieren.
  *Verifier:* `check_skills_registry.py` PASS mit count=3; Studio-Skills-Dropdown zeigt 3 (Browser-Beweis optional).
- **V42-003 Gen4-Training.** Init = V36-Best-Adapter (`c2707cc1…`), Fixtures = kombiniert
  (V39), iterations 480, **lr 0.1**, Teacher-KL 0.25. Kriterium vorregistriert:
  Held-out-NLL < 1,128787. Upload nur bei Erfolg (Read-back-SHA). Sonst ehrlicher Negativbefund.
- **V42-004 Bug-Hunt.** Volle Suiten: CTest (release), Cargo-Workspace (beide Shim-Modi),
  `tests/python`, Framing (via CTest), WASM-Test. Gefundene Fehler im Scope (≤3 Versuche)
  fixen; Flakes als solche benennen (hcs_unit-Segfault-Vorfall aus V37 im Blick).
- **V42-005 README on par.** V42-Abschnitt (GUI/Skill/Training), Screenshot-Links auf die
  frische Matrix, HF-/Release-Links unverändert wahr; Doc-Gate grün halten.
- **V42-006 Final-Gates + Merge.** Secret-Scan nach Staging, PR nach `main`, volle Cloud-CI,
  Merge, `main`-Abgleich, Vercel-HTTP-Check, Abschlussbericht. Kein neues Release.

## 4. Stop-Regeln
Wie gehabt (≤3 Versuche, SKIP≠PASS, Evidence im Ledger `docs/v42/STATUS.md`).

*Made with love by HCSMedia & timfromhcs.*
