# HCSUDA — AGENTS V33: Noob-fähige GUI/API/MCP, Branding überall, Mobile+dQwen per In-App-HF-Downloader, Release 17.0.0

> **Owner-Auftrag:** 2026-12-14 — GUI/API/MCP-Verbesserungen, automatische Workflows,
> Installer-GUI, Logos/Branding auf allen Plattformen, einfacher für Einsteiger („noobs“),
> schöne UI, pretrained dQwen-Modell in der Mobile-App, Modell-Downloads in der App als
> Paket verlinkt, automatischer HuggingFace-Downloader mit Model-Searcher.
> Danach: alles grün, `main`-Merge, **neues Release** (Owner hiermit autorisiert),
> Benchmarks + Beweise + neue README.
> **Basis:** `AGENTS_HCSUDA_V30.md` (Gates §8, Halts §1.3, Loop §1.1 gelten unverändert).
> Dieses Dokument ist die Erweiterung; bei Widerspruch gewinnt die strengere Regel.
> **Release-Autorisierung (scoped, nur durch diesen Auftrag):** Version-Bump auf 17.0.0,
> Tag `v17.0.0` auf dem gemergten `main`, GitHub-Release mit Installer+Wheel+SHA256SUMS.
> **Nicht** autorisiert bleiben: Signing mit Owner-Zertifikat (A1), HF-Uploads neuer
> Checkpoints, 9B-Läufe (B-007), Gewichte in Git/APK/Installer (Regel §0.3 des V30-Plans).
> *Made with love by HCSMedia & timfromhcs.*

---

## 1. Recherche — 4 Runden (Browse/Chrome, 2026-12-14, DuckDuckGo, HTTP 200)

### Runde 1 — MCP/API/IDE-Cockpit-UX
Suchbegriffe: „MCP server tools list UX AI IDE cockpit onboarding design 2026“.
Befunde: MCP ist 2026 Mainstream (Snyk/Builder-Material); der Wert liegt in kuratierten,
sicherheitsgeprüften Tool-Sets statt in Tool-Mengen. **Konsequenz V33:** Studio zeigt
Tools **live** per `tools/list` (bereits im Worktree verdrahtet, mit gelabeltem
Static-Fallback), dazu eine „First-run“-Ansicht, die nur 3 Aktionen anbietet
(Gerät prüfen → Modell wählen → Download) statt 12 Tool-Namen. Kein LLM-as-Judge-Gate.

### Runde 2 — Noob-Onboarding & Installer-First-Run
Suchbegriffe: „beginner friendly desktop app onboarding installer GUI first run experience 2026“.
Befunde: Progressive Disclosure, ein primärer CTA pro Schritt, sichtbare Konsent-/Kosten-
Information vor dem Download, Erfolg sichtbar machen (Userpilot/Appcues/Tim-Graf-Patterns).
**Konsequenz:** Studio-„Get Started“-Panel mit 3 Schritten + Fortschritt; Installer-Dialog
mit Footprint/Ziel/Backend **vor** Installation (V32-012 im Worktree) + `/q`-Silent-Pfad für Tests.

### Runde 3 — HuggingFace Hub API (Search/Download/Verify)
Suchbegriffe: „Hugging Face Hub API search models download revision sha256 python huggingface_hub 2026“.
Befunde: Offizielle `huggingface_hub`-Guides (download, snapshot), LFS-SHA-256 im
Tree/API-Metadaten als Verifikationsanker, Resume per Range. **Konsequenz:** Bestehende
Backend-Kette (REST `hf/search|tree|resolve|fit|download` + `scripts/hcs_hf_download.py`
mit `.part`+Range+SHA+Atomik) wird in Studio-UI **und** Android-App wiederverwendet —
kein dritter Downloader, kein Token auf der Kommandozeile (stdin/Header), Consent-Dialog
mit Repo/Datei/Größe/Revision/Digest vor jedem Start.

### Runde 4 — Mobile-On-Device-LLM, Icons/Branding, Release-Automatisierung
Suchbegriffe: „Android on-device LLM inference llama.cpp GGUF model download in app 2026“;
„app icon branding adaptive icon design system multiplatform Windows Android logo guidelines 2026“;
„GitHub Actions automated release workflow installer signing checksum SBOM 2026 best practice“.
Befunde: Android-GGUF-Apps (llama.cpp/JNI, z. B. SmolChat/kotlinllamacpp) laden Modelle
per In-App-Download in app-private Files; Adaptive Icons mit Safe-Zone/Foreground-Background
(Android-Doku); Release-Workflows mit SHA-256-Manifesten, SBOM (Syft/anchore) und
Post-Publish-Verifikation. **Konsequenz:** SHWTY lädt GGUF-Modelle per In-App-HF-Downloader
in `files/hcsuda-model/` (Katalog-Parser existiert), Anzeige ehrlich als „Katalog +
SHA-verifiziert“; kein `llama.cpp`-Android-Runtime-Neubau in V33 (eigene Runtime-Regel §0.3,
kein zweites Transformer-Runtime). Branding: eine SVG-Marke → Studio-Logo/Favicon,
Android-Adaptive-Icon (Vector-Drawable aus derselben Geometrie), Windows-Shortcut-Icon
(`ui/assets/brand/hcsuda-icon.ico` existiert bereits).

---

## 2. Ist-Zustand (gemessen 2026-12-14, Basis für die Pakete)

| Bereich | Vorhanden (beweisbar) | Lücke (V33-Paket) |
|---|---|---|
| Studio Model Hub | REST: search/tree/resolve/fit/inspect/download-Jobs mit Confirm+SHA; UI-JS ab `app.js:435` | Versteckt, Jargon (repo/quant), kein geführter Pfad → V33-001 |
| Studio MCP-Tools | Live-`tools/list` im Worktree (Fallback gelabelt „static“) | Live-Beweis im Browser fehlt → V33-001 |
| Studio Onboarding | Quick-Self-Test-Sektion vorhanden | Kein 3-Schritte-Get-Started, kein Logo im Header → V33-001 |
| Installer-GUI | Dialog (Footprint/Ziel) + `/q` im Worktree; Tests angepasst | Kein Icon-Branding am Shortcut; kein Dialog-Screenshot → V33-003 |
| Branding | `docs/brand/hcsuda-mark.svg`, `shwty-mark.svg`, `ui/assets/brand/hcsuda-icon.ico` | Nicht in Studio/Android/Windows-Shortcuts verdrahtet → V33-002 |
| SHWTY Mobile | ONNX-Kleinstmodell gebündelt (`model_int8.onnx`), GGUF-Katalog (nur Header), Option-C-Shell, FGS | Kein adaptives Icon, kein `strings.xml`, kein In-App-Downloader, kein dQwen-Angebot → V33-004 |
| dQwen pretrained | V32: consented 0.8B-Gewichte lokal, Micro-Step-Sweep selected=64, HF-Card publiziert (ohne Binary) | Kein Download-Pfad in die App; kein GGUF-File im HF-dQwen-Repo → V33-004 (Download aus gepinntem HF-Repo mit Consent; **kein** Gewicht im APK) |
| Release-Workflow | `ci.yml` (Installer-Job + SHA) + `wheels.yml` (release published) | Keine einheitliche tag-getriebene Release-Pipeline 17.0.0 → V33-005 |
| Version | 16.0.2 an 8 Stellen (Versions-Gate) | Bump 17.0.0 → V33-006 |

---

## 3. Arbeitspakete V33-001 … 008 (Reihenfolge bindend)

- **V33-001 Studio Noob-UX.** „Get Started“-Panel als erste Sektion: Schritt 1 Gerät prüfen
  (`/api/v1/health` + Modelle/Devices, Ergebnis in Normalsprache), Schritt 2 Modell wählen
  (3 kuratierte Karten: dQwen3.5-0.8B consented/pinned, Qwen3.5-0.8B-Base pinned, „Eigenes Repo
  suchen…“ → bestehende Suche), Schritt 3 Download mit Fortschritt/Cancel (bestehende Jobs).
  Header mit Logo+Name. Alles nur über vorhandene Endpoints; kein neuer Backend-Pfad.
  *Verifier:* Browser-Beweis (Klickpfad Schritt 1→2 sichtbar, Fit-Badge, Consent-Text),
  `hcs_ui_keyless`/CTest weiterhin grün, OpenAPI unverändert PASS (kein neuer Endpoint).
- **V33-002 Branding überall.** Studio: `<img>`-Logo (SVG aus `docs/brand/` in `studio/assets/`
  kopiert) + Favicon. Android: Adaptive Icon (`res/drawable/ic_launcher_foreground.xml` +
  `res/mipmap-anydpi-v26/ic_launcher.xml` + `round_icon`), Manifest `android:icon`/`roundIcon`,
  `res/values/strings.xml` (App-Name). Windows: Shortcut-Icon in `installer/install.ps1`
  auf vorhandene `hcsuda-icon.ico` setzen (falls in Payload enthalten; sonst Blocker-Eintrag).
  *Verifier:* APK-Bau grün inkl. aapt2-res; Studio-Screenshot mit Logo; Shortcuts-Test unverändert.
- **V33-003 Installer-GUI-Beweis.** Dialog-Screenshot (interaktiver Lauf ohne `/q`, per
  Browse/Automatisierung oder dokumentiertem manuellen Schritt mit Screenshot-Datei) oder,
  falls automatisiert unmöglich, ehrlicher PARTIAL-Eintrag. Silent-Test (`/q`) bleibt grün.
- **V33-004 SHWTY In-App-HF-Downloader + dQwen-Angebot.** Neue Java-Klasse
  `HfModelDownloader.java`: HF-API-Suche (`api/models?search=&limit=`), Tree (`api/models/{repo}/tree/main?recursive=true`)
  für GGUF-Dateien inkl. LFS-`oid` (SHA-256), Download nach `files/hcsuda-model/` über
  FGS-freundlichen Hintergrund-Thread, Fortschritt via Callback, SHA-Abgleich Pflicht
  (Mismatch → Datei löschen + Fehlertext), Consent-Dialog (Repo, Datei, Größe, SHA) vor Start.
  Kuratierter Einstieg: gepinntes dQwen-Modell aus `docs/v32/CONSENT.md` (Datei/Revision/SHA
  aus Consent-Tafel; falls das HF-dQwen-Repo kein GGUF enthält: Qwen3.5-0.8B-Base-GGUF des
  gepinnten Upstreams als Download-Ziel, im UI ehrlich benannt — **kein** falsches „dQwen-GGUF“).
  UI-Einstieg als Button „Modelle laden“ im Header; nach Download erscheint der Eintrag im
  bestehenden GGUF-Katalog („SHA-verifiziert“). **Kein Gewicht im APK, keine Runtime-Behauptung.**
  *Verifier:* APK-Bau grün; AVD-Lauf (Suche mit Test-Eintrag, Katalog zeigt SHA-Eintrag) oder
  ehrlicher SKIP-Eintrag mit Grund; `LocalGgufCatalog` bleibt unverändert als Verifier.
- **V33-005 Release-Workflow.** `.github/workflows/release.yml`: Trigger `push tags: v*`,
  Jobs: windows installer (`installer/make_installer.ps1` + Tests), wheel, SHA256SUMS,
  SBOM aus `docs/release/sbom.json` als Asset, `gh release create` nur mit `contents: write`
  im Tag-Lauf. Langsam-Pfad (volle CI) bleibt `ci.yml`. *Verifier:* YAML-Parse + lokaler
  Trockenlauf der enthaltenen Skripte; erster echter Lauf = Release 17.0.0.
- **V33-006 Version-Bump 17.0.0.** Alle 8 Gate-Stellen (CMake, Header, pyproject, `__init__`,
  CITATION, SBOM, Cargo-Root, README-Badge) + Cargo.lock on demand; danach Version-/Doc-Gates
  + CTest + Rust + Installer-Smoke. *Verifier:* `VERSION_MANIFEST_PASS base=17.0.0`.
- **V33-007 Final-Gates + Benchmarks + Screenshots + README.** Wie V30 §8/§13/§14: frische
  `hcsbench`-JSON (CPU+Vulkan), Studio-Screenshots inkl. Get-Started + Logo, README auf
  17.0.0 + V33-Abschnitt (ehrlich: dQwen per Download, Toy-Fixture-Grenzen), Anti-Veraltungs-Gate.
- **V33-008 Merge + Release + Post-Beweis.** PR → grüne CI → Merge `main` → Tag `v17.0.0` →
  Release-Workflow/Assets → Downloads hash-verifizieren → Vercel-HTTP-200-Check →
  `STATUS_CURRENT` + Ledgers fortschreiben (Folge-PR falls nötig) → Abschlussbericht.

### Stop-Regeln
Je Paket max. 3 Reparaturversuche, dann Blocker mit Owner-Aktion. Kein Merge mit roter
Pflicht-CI. Kein Release mit roten lokalen Gates. Ein SKIP ist ein dokumentiertes SKIP.

---

## 4. Gate-Definition „alles grün“ (V33)

Lokal: alle V30-§8.1-Gates auf dem finalen Tree + APK-Bau + Installer-Silent-Test +
Studio-Browser-Beweis V33-001. Cloud: PR-CI **alle** Jobs `success` (inkl. Rust-Ubuntu nach
V30-002-Fix), `main`-CI nach Merge `success`, Release-Assets heruntergeladen + SHA-geprüft,
Vercel-Alias HTTP 200. Benchmarks/Screenshots/README: frisch, gehasht, §8.3-Wahrheitsgate PASS.

*Made with love by HCSMedia & timfromhcs.*
