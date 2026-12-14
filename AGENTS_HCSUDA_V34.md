# HCSUDA — AGENTS V34: Codex-Look Visual-QA, Android-Browser/MCP, Eigenes Qwen-Finetuning, Docker+CUDA-RE auf der Tesla P4, Unified C/Rust/Vulkan/CPU-Parität — dann Merge + Release 17.0.0

> **Owner-Auftrag:** 2026-12-14 — Visual QA und Look wie Codex (ChatGPT), Termux-Shell,
> MCP-Browser-Use built-in in Android, custom fine-getunte/trainierte Qwen-Modelle
> mitliefern, hier selbst trainieren und benchmarken „bis besser“, in Android-VM getestet,
> Docker auf Windows, alles „on par“: C-API, Rust, Vulkan, CPU, unified HCSUDA,
> mehr CUDA-Bridge mit Local Runs und Reverse Engineering auf diesem CUDA-Setup.
> Recherche: 4 Runden (s. §2). Danach neuer Plan (dieses Dokument), dann autonom abarbeiten.
> **Basis:** `AGENTS_HCSUDA_V30.md` (Gates/Loop/Halts) + `AGENTS_HCSUDA_V33.md` (Noob-UX,
> Branding, Mobile-Downloader, Release-Autorisierung 17.0.0). Bei Widerspruch gewinnt die
> strengere Regel. **Phase 0 dieses Plans ist der noch offene Abschluss von V30/V33**
> (Screenshots, Push, CI, PR-Merge) — V34 baut darauf, ersetzt es nicht.
> **Branch-Lage bei Erstellung:** `feat/v29-platform-lane` @ `3933d75` + uncommitted
> V30/V31/V32/V33-Arbeit (s. `docs/v30s/STATUS.md`).
> *Made with love by HCSMedia & timfromhcs.*

---

## 0. Mission & ehrliche Grenzen (vor jedem Code)

1. **Visual QA wie Codex:** Studio bekommt ein dichtes, dunkles IDE-Layout nach Codex-Vorbild
   (linke Section-Navigation, zentrale Arbeitsfläche, Composer unten, Tool-/Diff-Karten),
   **ohne** OpenAI-Markenassets zu kopieren (Look ≠ Logo-Klau; eigene HCSUDA-Marke aus V33-002).
   Beweis: frische Screenshots in 4 Viewports + Reduced Motion + A11y-Snapshot, „kein totes UI“.
2. **Termux-Shell:** Die app-private Option-C-Shell (V29-004) bleibt der beweisbare Pfad.
   Offizielles/Standalone-Termux-Bundling bleibt Owner-Lizenz-ADR (V29-003) — V34 ändert daran nichts.
3. **MCP-Browser-Use in Android:** Eingebauter, opt-in Web-Tool im SHWTY-Agenten
   (Titel + Link-Extraktion statt Roh-HTML-Flut), begrenzt (Größe, Zeit, nur http/https,
   keine Cookies/Session). Kein Playwright-in-Android, keine WebView-Automatisierungs-Behauptung.
4. **Eigenes Fine-Tuning:** Hier auf diesem PC wird ein eigenes Qwen-Modell trainiert und
   **gemessen besser** gemacht (Held-out-NLL/Vergleich gegen Baseline aus derselben Messung).
   „Bis besser“ endet nach max. 3 evidenzbasierten Versuchen — dann steht der gemessene
   Stand als Blocker/Ergebnis im Ledger, keine Schönfärbung. Lieferung = Adapter/Metriken
   in `artifacts/` (gitignored) + reproduzierbares Rezept + SHA; **keine Gewichte in Git/APK**,
   HF-Binary-Upload bleibt Owner-Login-Gate.
5. **Docker auf Windows:** Docker Desktop 29.7.2 + WSL2 sind installiert (Daemon bei
   Plan-Erstellung **aus**). V34 versucht einen begrenzten GPU-Smoke; schlägt der Daemon-Start
   fehl, wird ein Dockerfile + ehrlicher Blocker-Eintrag geliefert statt einer Fake-Behauptung.
6. **CUDA-Bridge / Reverse Engineering auf diesem Setup (Tesla P4, cc 6.1, TCC, Treiber 582.78):**
   Erlaubt und getan wird nur User-Mode: Treiber-/Runtime-Inventar, Torch-CUDA-Parität
   (CPU vs. P4, gemessene Diffs), PTX-Subset-Prüfung der Repo-Kernel gegen `sm_61`,
   `nvidia-smi`-Topologie. **Kein** nvcc (nicht installiert, kein Toolkit-Verzeichnis),
   keine Treiber-/BIOS-/Systemänderungen, kein CUBIN/SASS-Anspruch. R-03 (`cudaLaunchKernel`)
   wird als *gemessene Torch-Parität* abgegrenzt — nicht als Kernel-Launch-Beweis umetikettiert.
7. **Unified Parität C-API = Rust = Vulkan = CPU:** Ein Paritäts-Ledger, das dieselbe
   Operation (vecadd + matmul-Stichprobe) über alle vier Flächen mit identischen Toleranzen
   vergleicht: C++ CPU-Referenz (Oracle), Vulkan P400, Rust-FFI (`ffi_smoke`), C-ABI-Smoke.
   Abweichung > Toleranz = Fail-Closed-Eintrag, kein Mittelwert-Trick.
8. Halts aus V30 gelten: **B-007** (kein 9B-Full-Lauf), A1/A2/A3, keine Gewichte in Git,
   `SKIP ≠ PASS`, max. 3 Reparaturen je Failure, Evidence vor Behauptung.

---

## 1. Maschinenfakten für V34 (gemessen 2026-12-14, in `docs/v30s/HARDWARE_PROBE.md` vertieft)

| Item | Fakt | Konsequenz |
|---|---|---|
| Docker | 29.7.2 CLI vorhanden, WSL2-Distro `docker-desktop`, Daemon aus (`dockerDesktopLinuxEngine` nicht erreichbar) | V34-001: Startversuch begrenzt; sonst Dockerfile+Blocker |
| CUDA-Toolkit | **Kein** `C:\Program Files\NVIDIA GPU Computing Toolkit\CUDA`, `nvcc` nicht im PATH | RE nur via Treiber/Torch/PTX-Dateien; kein Compile von `.cu` in V34 |
| Torch | `.venv-cuda-pascal`: torch 2.7.1+cu126 (peft/transformers fehlen) | Fine-Tuning über V32-Harness (kein peft) oder begrenzte Installation (Entscheid in V34-005) |
| Android | SDK `D:\Android\sdk`, AVD `hcsuda_v26` existiert, Emulator läuft nicht | V34-004: Headless-Start begrenzt, sonst SKIP mit Grund |
| Modelle lokal | `models/dQwen3.5-0.8B-Base` (safetensors, SHA `ef14cffb…`) + `models/dlm_runs`; `Qwen3.5-0.8B-Base` fehlt | Training auf dQwen-Gewichten (consented Bestand), kein neuer Download ohne Consent-Zeile |
| GPUs | Tesla P4 7 680 MiB TCC cc6.1 (Compute) + Quadro P400 2 GiB WDDM (Display/Vulkan) | Torch-CUDA auf P4; Vulkan auf P400; Display nie mit Compute belegen, während gescreenshottet wird |

---

## 2. Recherche — 4 Runden (Browse/Chrome, 2026-12-14)

### Runde 1 — Codex-Look / Agent-IDE-Layout
„ChatGPT Codex IDE interface design dark dense layout agent panel 2026 UI patterns“.
Befunde: OpenAI-UI-Guidelines (developers.openai.com/plugins), Agent-Skin-Galerien
(gitHub agentskins), Codex-Design-Prompts. **Konsequenz:** Dichtes dunkles Theme, hohe
Informationsdichte ohne Dekoration, Composer-zentrierte IDE — umgesetzt als CSS-Klasse
„codex density“ über dem vorhandenen Token-System (kein Rewrite, keine fremden Assets),
Beweis über Visual-QA-Screenshots + A11y.

### Runde 2 — MCP-Browser-Use (Desktop + Android)
„Android app built-in browser MCP tool WebView automation on-device agent 2026“;
„MCP Browser Automation 2026: Chrome DevTools & Playwright“ (Microsoft Edge DevTools MCP,
Playwright MCP mit Accessibility-Trees, WebMCP/`navigator.modelContext`).
**Konsequenz:** Desktop bleibt beim vorhandenen Browse/Playwright-Pfad (diese Recherche selbst!).
Android bekommt das schlanke Äquivalent: opt-in `web`-Tool mit Titel/Link-Extraktion —
bewusst kein vollwertiges Browser-Runtime auf dem Handy.

### Runde 3 — Eigenes Qwen-Fine-Tuning, „bis besser“ messen
„fine tune Qwen 0.8B LoRA training benchmark heldout loss improvement small GPU 2026“
(Unsloth Qwen3.5-Guide, DataCamp QLoRA-0.8B, QwenLM-Finetuning-Guide).
Befunde: 0,8B-Klasse ist lokal schnell trainierbar; QLoRA ist der übliche VRAM-sichere Pfad;
Entscheidend ist die Held-out-Messung statt Trainings-Loss. **Konsequenz:** Baseline zuerst
messen (V32-Stand: selected 64, Held-out-NLL 2,956753 auf Toy-Fixtures), dann begrenzte
Trainingsläufe mit mehr Iterationen, Auswahl nur per Held-out; Toy-Fixture-Grenze wird im
Modellrezept ausdrücklich benannt (keine Qualitätsbehauptung gegenüber echten Aufgaben).

### Runde 4 — Docker/WSL2-GPU + CUDA-RE auf Pascal
„Docker Desktop Windows WSL2 GPU CUDA container Tesla P4 passthrough 2026“
(Docker-Desktop-GPU-Doku, NVIDIA CUDA-on-WSL-Guide, Tesla-P40-WSL2-llama.cpp-Erfahrungsberichte).
Befunde: GPU-Passthrough unter Windows nur via WSL2-Backend; Pascal (`sm_61`) läuft mit
Treibern der 57x/58x-Linie weiter, ist aber von neueren CUDA-Toolkits zunehmend abgeklemmt.
**Konsequenz:** Docker-Smoke mit kleinem CUDA-Image + `--gpus all` als *Versuch* mit
ehrlichem Ausgang; CUDA-RE bleibt auf Treiber-/Torch-/PTX-Ebene (kein Toolkit vorhanden).

---

## 3. Arbeitspakete V34-000 … 010

### Phase 0 — V30/V33-Abschluss (Pflicht vor allem anderen)
- **V34-000 Screenshot- & Server-Beweis.** Windows-Release-Rebuild, lokaler Loopback-Server,
  frische Studio-Screenshots (Desktop dark/light, Tablet, Mobile, Reduced Motion,
  Get-Started-Panel, MCP-live-Table). SHA-Index in `docs/v30s/SCREENSHOTS.md`.
  *Verifier:* PNGs existieren neu (Datum heute), Hashes im Ledger, kein totes Control im Shot ungenutzt.
- **V34-001A Branch-CI-Beweis.** Checkpoint-Commit (nur bei grüner lokaler Matrix), Push,
  GitHub-Actions-Lauf auf dem Branch abwarten; Rust-Ubuntu muss `success` sein (V30-002-Fix).
  *Verifier:* Run-ID + Jobtabelle in `docs/v30s/GATES.md`.

### Phase 1 — Docker + CUDA-RE (diese Maschine)
- **V34-001 Docker-GPU-Smoke.** Docker Desktop begrenzt starten (max. 1 Versuch, kein
  System-Umbau), `docker run --rm --gpus all` mit kleinstem verfügbaren CUDA-Image
  `nvidia-smi` ausführen. *Verifier:* Container-Output im Evidence-Ledger — oder Blocker
  `DOCKER_DAEMON_NOT_RUNNING` mit Dockerfile (`Dockerfile.lkm` im Repo-Root als Artefakt:
  Basis `nvidia/cuda` + Repo-CPU-Lane, rein deklarativ) und Owner-Aktion.
- **V34-002 CUDA-RE-Probe.** Inventar: Treiber/CUDA-Version (`nvidia-smi`), Architektur/TCC,
  Torch-CUDA-Matmul CPU-vs-P4 mit max. Absolutdiff + Toleranzurteil, PTX-`sm_61`-Listenprüfung
  der Repo-Shader gegen die vorhandene Allowlist (Skriptauszug). Output: `docs/v34/CUDA_RE_PROBE.md`.
  *Verifier:* Messwerte mit Kommando/Datum; R-03-Status wird präzisiert (Parität gemessen ja/nein).

### Phase 2 — Codex-Look Visual-QA
- **V34-003 Studio Codex-Density.** CSS: dichteres dunkles IDE-Theme (geringerer Zeilenabstand,
  Composer/Chat-Zone betonen, Karten ohne Dekorations-Schatten), Umschalter über vorhandenen
  Density-Toggle („codex“ als aktiver Modus-Name im UI-Text ehrlich als „Studio density“ benannt —
  kein OpenAI-Branding im Produkt). *Verifier:* Vorher/Nachher-Screenshots, `hcs_ui_a11y` +
  `hcs_ui_capture` grün, Kontrast-Stichprobe notiert.

### Phase 3 — Android: Browser-Tool + AVD-Beweis
- **V34-004 Browser-Tool.** `LocalTools.web()` auf Titel + extrahierte Links (begrenzt:
  64 KiB, nur http/https, Opt-in-Pref bleibt Pflicht) umbauen; Chip-Text im UI ehrlich
  („Web (opt-in)“). *Verifier:* APK-Bau grün; AVD-Lauf: Emulator `hcsuda_v26` headless starten,
  APK installieren, Modelle-Dialog öffnen (Screenshot), Web-Opt-in + Abruf einer Testseite
  (oder ehrliches SKIP mit Grund, z. B. kein Netz im Emulator).
- **V34-005 Termux-Shell-Nachweis.** Bestehende Option-C-Shell im AVD erneut beweisen
  (`echo`/`pwd`/`ls` Exit 0) und im Ledger mit Datum führen; Termux-Lizenz-Frage bleibt
  unverändert Owner-ADR (kein Bundling in V34).

### Phase 4 — Eigenes Fine-Tuning „bis besser“
- **V34-006 Trainieren & messen.** Baseline = V32-Messung (selected 64, Held-out-NLL 2,956753,
  `artifacts/v32/benchmark.json`). Lauf A: vorhandenes `scripts/hcs_v32_train.py` mit erhöhten
  Iterationen (Rezept + Seed + alle Parameter im `docs/v34/TRAINING_RECIPE.md` vor dem Lauf
  festgeschrieben). Bewertung ausschließlich Held-out-NLL + Tool-/Sprach-Fixtures wie V32.
  *Erfolg:* neue Held-out-NLL < 2,956753 (streng) **und** SHA-256 des neuen Adapters im Ledger,
  Adapter unter `artifacts/v34/` (gitignored). Misserfolg nach ≤3 Versuchen → Ergebnis ehrlich
  als „nicht besser“ mit den gemessenen Zahlen führen (kein Training ohne Messung behaupten).
  Lauf B (nur falls A scheitert und Zeitbudget es trägt): peft-Installation in die venv +
  `hcs_dlm_lora_micro.py`-Pfad auf dQwen-Gewichte umgebogen — mit Budget-Check (P4 8 GiB,
  seq32, wenige Steps) **vor** Start.

### Phase 5 — Unified Parität
- **V34-007 Paritäts-Ledger.** Dieselbe Stichprobe (vecadd n=1M + matmul 256³) über:
  C++-CPU (Oracle), Vulkan P400 (`hcsbench` verified), Rust-FFI (`ffi_smoke`), C-ABI-Smoke.
  Tabelle mit Toleranzen in `docs/v34/PARITY.md`; jede Zeile mit Kommando + Exit.
  *Verifier:* `PARITY_PASS` nur wenn alle vier Flächen innerhalb der Toleranz übereinstimmen.

### Phase 6 — Final-Gates, Merge, Release 17.0.0
- **V34-008 Finaler lokaler Lauf.** Alle V30-§8.1-Gates + V33/V34-Validatoren auf dem finalen
  Tree (keine Log-Wiederverwendung), frische Benchmarks + Screenshots falls Flächen sich
  geändert haben, README-Endrewrite (17.0.0-Status ehrlich, V33/V34-Abschnitte, historische
  16.0.2-Stellen korrekt, Anti-Veraltungs-Gate PASS).
- **V34-009 PR + Merge.** PR gegen `main`, volle Cloud-CI grün (kein Job `cancelled`),
  Merge, `main`-CI-Abgleich.
- **V34-010 Release 17.0.0.** Tag `v17.0.0` auf `main`, Release-Workflow (V33-005) oder
  Release-Assets lokal gebaut + hochgeladen, SHA256SUMS-Download-Verifikation,
  Vercel-Alias-Check, `STATUS_CURRENT.md` + Ledgers auf Merge-SHA fortschreiben
  (Folge-PR), Abschlussbericht auf Deutsch.

---

## 4. Gate-Definition „alles grün“ (V34, kumulativ mit V30 §8 / V33 §4)

Lokal: V30-§8.1-Matrix + APK-Bau + Installer-Test + Studio-Browser-Beweis + Docker/CUDA-Probe
(ausgeführt **oder** ehrlich blockiert mit Artefakt) + Fine-Tuning-Messung (besser **oder**
ehrlich „nicht besser“) + Paritäts-Ledger. Cloud: PR-CI alle Jobs `success`, `main`-CI nach
Merge `success`, Release-Assets hash-verifiziert heruntergeladen, Vercel HTTP 200.
README: Anti-Veraltungs-Gate `README_TRUTH_PASS` auf dem finalen Tree.

## 5. Failure-Taxonomie-Erweiterung
`DOCKER_*`, `CUDA_RE_*`, `TRAIN_*` (inkl. `TRAIN_NOT_BETTER`), `UI_CODEX_*`, `PARITY_*`,
`AVD_*`. Je Failure: max. 3 Versuche, dann Blocker-Record nach V30-§1.2.

*Made with love by HCSMedia & timfromhcs.*
