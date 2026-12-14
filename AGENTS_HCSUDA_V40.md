# HCSUDA — AGENTS V40: GPU-Bridge-Fehlerdiagnose (beide Karten, Setup komplett), GUI-Tests auf allen Plattformen, Vercel-Parität, Android-APK-Test, API/MCP-Sync, Unified-CUDA-Port — dann bis zum Ende

> **Owner-Auftrag:** Die Fehler zu den Karten und dem Setup „bridgen“ — Suche in Netz +
> Projekt + Stand + anderen Plänen (10 Runden), dann neuer Plan als MD-Datei, noch
> ausführlicher, dann autonom abarbeiten: GUI/UI/UX, API, MCP, Dokumentation, Backend,
> unified CUDA-Port, Android-APK-Test, neue Screenshots, GUI-Test auf allen Plattformen,
> Vercel ausbauen auf Parität, hosten + testen.
> **Vorgänger:** V28–V39 (V39: Signatur-Skript, Agent-Terminal, neue Modelle, Docker-Befund).
> Veröffentlicht: **v17.0.0**; v17.0.1-Bump läuft als PR #12 (Phase 0 schließt ihn ab).
> Halts unverändert: **B-007**, A2, A3. Treiber-Änderungen bleiben Owner-Sache (Diagnose ja, Umbau nur mit ihm).
> *Made with love by HCSMedia & timfromhcs.*

## 0. GPU-Bridge-Befund (vorweg, aus V38/V39 + dieser Runde)
Beide Wege zu Linux-GPU sind auf diesem Host gemessen **blockiert**:
1. **Docker (Legacy):** `nvidia-container-cli: detection error: nvml error: unknown error`
   — für P4 (TCC) **und** P400 (WDDM) gleichermaßen, auch mit nur-P400-UUID.
2. **Docker (CDI):** `CDI device injection failed: unresolvable devices` (keine CDI-Spec für GPU-PV).
3. **WSL2 nativ (Ubuntu, neu installiert):** `/dev/dxg` + `libcuda` vorhanden, aber
   `nvidia-smi`: „Unable to determine the device handle“ für **beide** PCI-Adressen.
4. **Moduswechsel:** `nvidia-smi -g 0 -dm 0` (erhöht, UAC bestätigt) →
   `Unable to set driver model … Not Supported`; P4 bleibt TCC (Current/Pending).
   Der exakte Forum-Thread (W3) beschreibt dieselbe Meldung für TCC-Karten.
**Brücke statt Umbau (V40-Antwort):** Die Windows-Seite (Torch-CUDA auf P4, Vulkan auf P400)
ist der funktionierende Compute-Pfad; die Linux-Seite bleibt CPU-Lane (`Dockerfile.lkm`).
V40-001 schreibt diese Diagnose als kartenübergreifende Bridge-Doku mit Owner-Hebeln
(Treiberwechsel als einzige echte Option, mit Risiko-Hinweis) — kein Treiber-Eingriff durch Agenten.

## 1. Recherche — 5 Projekt-Runden (2026-12-14)
- **P1 GPU/Treiber:** P4 cc6.1 TCC GPU0, P400 cc6.1 WDDM GPU1, Treiber 582.78;
  `driver_model`-CSV-Abfrage liefert nur Header (TCC-Query-Eigenheit), `-q` zeigt Modi.
- **P2 WSL:** Distros `docker-desktop` + `Ubuntu` (neu, V39), beide Version 2;
  `.wslconfig` existiert nicht; `/dev/dxg` in beiden Gästen vorhanden.
- **P3 Web-Demo:** `webgpu-demo/` (app.js, kernel.wasm/.wat, 21 Kernel, Parity-/Bench-Tabs
  existieren bereits live); kein `vercel.json` im Root — Deployment über Dashboard-Konfig
  (Root = `webgpu-demo`), Auto-Deploy bei Merge auf `main` (PR-Preview-Beweise in CI).
- **P4 Studio-Responsive:** Breakpoints bei 960 px und 640 px + Reduced-Motion-Regeln
  (`studio.css:402/409`); Headless-Edge-Screenshots mit `--window-size` sind der
  reproduzierbare Weg für Viewport-Matrix (W4), Browse nur für Interaktion.
- **P5 API/MCP-Stand:** OpenAPI 47 Pfade (Gate grün); MCP `tools/call` + Live-Tabelle
  im Studio dee45ede; SSE jetzt chunked gerahmt (V38). Drift-Prüfung V40-004 vergleicht
  registrierte Routen gegen `openapi.json` (Pfadanzahl + Stichproben).

## 2. Recherche — 5 Web-Runden (Browse/Chrome, 2026-12-14)
- **W1 GPU-PV/Pascal:** Microsoft Learn + NVIDIA CUDA-on-WSL-Guide: GPU-PV braucht
  WDDM-Treiber und unterstützte Architekturen; Pascal (`sm_6x`) ist der schwächste Pfad.
- **W2 Treiber-582/WSL-Fehlerbild:** „Unable to determine the device handle“ ist ein
  bekanntes WSL2-NVML-Symptom (NVIDIA-Forum, GitHub-Issues zu `wslc --gpus`); NVIDIA:
  Windows-Treiber ist der einzig benötigte, keine Linux-Treiber installieren.
- **W3 Exakter Thread:** Forum-Beitrag zur identischen Meldung mit TCC-Karte, deren
  Modus sich nicht ändern lässt — deckungsgleich mit unserem `Not Supported`.
- **W4 Headless-Screenshots:** `--window-size` steuert Viewport; bekannte Grenze:
  Media-Queries folgen der Fenstergröße, Geräte-Emulation (DPR/Touch) nur über CDP.
- **W5 Vercel-Static:** Git-Auto-Deploy auf `main` + Preview pro PR ist der Standardweg;
  Status-/Paritätsseiten als statische Inhalte sind der projektkonsistente Ausbau.

## 3. Pakete V40-000 … 008
### Phase 0 — v17.0.1 zu Ende bringen (aus V39)
- **V40-000** PR #12 mergen (CI grün abwarten), Tag `v17.0.1` auf Merge-Commit,
  Release-Workflow (Installer+Wheel+SBOM+SHA256SUMS), Installer lokal mit
  `scripts/sign_release.ps1` signieren, Silent-Test, Asset per `--clobber` ersetzen,
  SHA256SUMS neu erzeugen/hochladen, Download-Verifikation, Doku-PR (Hashes/Status).

### Phase 1 — GPU-Bridge-Diagnose
- **V40-001** `docs/v40/GPU_BRIDGE.md`: beide Karten × alle Wege (Docker legacy/CDI,
  WSL nativ, Moduswechsel) als Matrix mit exakten Fehlermeldungen, Forum-Abgleich (W3),
  was funktioniert (Windows-Torch/Vulkan, Linux-CPU-Container), Owner-Hebel
  (Treiberwechsel mit Risiko, native Linux-VM, Cloud-GPU) — ohne einen davon auszuführen.

### Phase 2 — GUI-Tests auf allen Plattformen
- **V40-002 Headless-Viewport-Matrix.** `scripts/capture_headless.ps1`: lokaler Server
  (loopback), Edge headless mit `--window-size` für 1440×900, 1280×800, 820×1180,
  390×844 (Studio) + 390×844/1280×800 (Vercel-Demo-Seite lokal aus `webgpu-demo/`);
  Shots + SHA-Index in `docs/v40/SCREENSHOTS.md`. Light-Theme-Shot via Browse-Toggle.
  *Verifier:* alle Dateien existieren, Bruchweiten-Breakpoints (960/640) je sichtbar getestet.

### Phase 3 — Vercel auf Parität ausbauen
- **V40-003 Demo-Paritäts-Sektion.** In `webgpu-demo/index.html`: statische Sektion
  „Native parity (measured)" mit der Vier-Flächen-Tabelle (CPU/Vulkan/Rust/C-ABI aus
  `docs/v34/PARITY.md`, Zahlen aus `docs/v30s/BENCHMARKS.md`), Release- + HF-Links und
  der ehrlichen Nicht-Claim-Zeile; `node test-wasm.mjs` muss grün bleiben.
  Nach Merge: Vercel-Deploy abwarten, HTTP 200 + Sektions-Text im Live-HTML verifizieren.

### Phase 4 — Backend/API/MCP/Doku-Sync
- **V40-004 API-Drift-Check.** Registrierte Routen in `rest_server.cpp` (Pfade) gegen
  `docs/api/openapi.json` zählen und Stichproben diffen; Befund in `docs/v40/API_SYNC.md`.
  Bei Drift: openapi.json korrigieren und OpenAPI-Gate erneut grün fahren (kein Gate-Abschwächen).

### Phase 5 — Android-APK-Test (17.0.1-Identität)
- **V40-005** APK mit neuer Versionsidentität bauen (170001), AVD-Install + Start +
  Selftest-/Shell-Smoke (`/shell df` wie V39), Screenshot `shwty-avd-v40.png`.
  Debug-Signierung bleibt ehrlich gelabelt.

### Phase 6 — Unified CUDA-Port
- **V40-006** Paritäts-Frischlauf: `cargo test -p hcsuda-ptx` (13), Rust-FFI (Vulkan-Pass),
  `hcsbench` Stichprobe (vecadd/matmul, beide Geräte) → `docs/v40/PARITY_REFRESH.md`
  als Fortschreibung von `docs/v34/PARITY.md` mit Datum + Deltas.

### Phase 7 — Final-Gates + Merge
- **V40-007** Alle Gates (CTest, Rust, Repo-Skripte, WASM-Test, APK, Installer-Silent),
  PR nach `main`, volle Cloud-CI, Merge, `main`-CI-Abgleich, Vercel-Live-Check,
  Abschlussbericht. Kein neues Release in V40 (nächste Version entscheidet der Owner;
  v17.0.1 aus Phase 0 bleibt die publizierte Linie).

## 4. Stop-Regeln
Wie gehabt: ≤3 Versuche je Paket, dann Blocker mit Evidenz. Treiber-/BIOS-/Feature-Umbauten
nur mit Owner-Klick (UAC) und dokumentiertem Rückweg; GPU-PV-Diagnose ersetzt keinen Umbau.

*Made with love by HCSMedia & timfromhcs.*
