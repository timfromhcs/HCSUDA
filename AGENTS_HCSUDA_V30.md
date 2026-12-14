# HCSUDA — AGENTS V30: Self-Healing Loop „Alles gebaut, alles grün, alles bewiesen“

> **Owner / Attribution:** HCSMedia & `timfromhcs`
> **Erstellt:** 2026-12-14 (Analyse-Stand, vor jeder Code-Änderung dieses Zyklus)
> **Stil-Vorlage:** die längsten, besten historischen Pläne — `docs/v24/AGENTS_V24_ORIGINAL.md`
> (1850 Zeilen), `AGENTS_HCSUDA_V28.md` (919 Zeilen, research-backed amendment),
> `docs/v27/MASTERPLAN_SELF_HEALING_LOOP_V27.md` (Self-Healing-Kern), `AGENTS_HCSUDA_V32.md`
> (typed loop). Dieser Plan ist bewusst länger und vollständiger als jeder einzelne davon,
> weil er **alle** Vorläufer-Verdicts in einem ausführbaren Ledger vereint statt sie zu ersetzen.
> **Nummern-Kollision (ehrlich benannt):** `docs/v30/` ist historisch das Ausführungs-Ledger
> des V29-Plans. Das neue Ledger dieses Plans liegt deshalb unter `docs/v30s/`; die
> Paket-IDs `V30-…` bezeichnen ausschließlich diesen Plan.
> **Aktiver Branch bei Plan-Erstellung:** `feat/v29-platform-lane` @ `3933d75`
> (= `origin/feat/v29-platform-lane`), mit uncommitted Owner-Arbeit (V31/V32) im Worktree.
> **Published truth:** `docs/STATUS_CURRENT.md` — v16.0.2 @ `73774cb`, Tag `v16.0.2` auf `main`.
> **Ziel dieses Plans (Definition of Done in einem Satz):** Am Ende ist jede im Repo
> behauptete Fähigkeit lokal **und** in der Cloud mit frischen, reproduzierbaren Beweisen
> belegt, die README ist nachweislich nicht veraltet, Benchmarks und Screenshots sind neu
> gemessen/erzeugt, **alle** harten Gates sind grün, und der Stand ist per PR nach `main`
> gemergt — ohne eine einzige ungeprüfte Behauptung.
> **Made with love by HCSMedia & timfromhcs.**

---

## 0. Mission und Erfolgsdefinition

### 0.1 Mission

HCSUDA ist ein local-first, user-mode Vulkan/CPU-Compute-Runtime-Projekt mit HCSIR-Compiler,
CUDA-Source-Migration, Studio-Cockpit (lokale REST-API + Web-UI), Rust-CUDA-Port
(`crates/…`, 5 Crates, keine externen Deps) und Android-Companion SHWTY Mobile.
Der V30-Zyklus baut **nicht** „noch ein Feature auf Verdacht“, sondern schließt die seit
V24–V32 dokumentierte Beweis-Schuld: Was gebaut ist, wird hart bewiesen; was rot ist, wird
repariert (max. 3 evidenzbasierte Versuche, dann Blocker); was nicht beweisbar ist, wird
ehrlich als Blocker/Non-Claim geführt — niemals als PASS um-etikettiert.

### 0.2 Erfolgsdefinition (alle Punkte sind Pflicht, keiner ist optional)

1. **Lokal grün:** Alle Repo-Presets, die auf dieser Hardware laufen können
   (`windows-cpu-only`, `windows-tests`/`windows-validation` soweit Vulkan verfügbar,
   Rust `cargo test/fmt/clippy -D warnings`, alle `scripts/check-*.ps1`/Python-Gates,
   `git diff --check`) enden mit Exit 0 auf dem finalen Tree. `SKIP` wird als SKIP
   berichtet, nie als PASS.
2. **Cloud grün:** Der GitHub-Actions-Lauf des finalen Commits (Branch + PR + `main` nach
   Merge) ist für **jeden** Job `success` — explizit inklusive des aktuell roten
   `Rust crates (ubuntu-latest)`-Jobs (Run `48660157365`, s. §2.4) und der
   `windows-2022`-Rust-Lane (`cancelled` im selben Lauf).
3. **Cloud-Demo live:** `https://hcsuda-webgpu-demo.vercel.app` liefert HTTP 200 von dem
   Deployment, das auf dem gemergten Commit steht (Vercel-Deploy oder, falls der Merge
   die Demo nicht berührt, der unveränderte, verifizierte Alias mit dokumentierter
   Commit-Zuordnung).
4. **Benchmarks neu:** CPU- + Vulkan-Benchmarks dieser Maschine werden frisch gefahren
   (definiertes Protokoll §13), als Roh-JSON + Tabelle committed und die README-Zahlen
   gegen genau diese Dateien geprüft (kein Kopieren historischer Zahlen).
5. **Screenshots neu:** Studio (dark/light, Desktop/Tablet/Mobile/Reduced-Motion) und
   SHWTY (Selftest/Service/Modelle/Skills) werden in diesem Zyklus neu erzeugt, mit
   SHA-256-Index, Capture-Protokoll und „kein totes UI“-Check (§14).
6. **README nicht veraltet — bewiesen:** Jede README-Behauptung (Version, Counts, Links,
   Pfade, Benchmark-Werte, Screenshot-Pfade, Release-Status) wird per Skript/Manuel-Check
   gegen den finalen Tree verifiziert; die Prüfkommandos stehen im Evidence-Ledger.
7. **`main`-Merge:** Der Branch wird als PR gegen `main` geöffnet, CI auf dem PR ist grün,
   dann wird gemergt (kein Force-Push, kein Direkt-Push auf `main`, kein Tag/Release ohne
   separates Owner-Gate — s. §16). Nach dem Merge: `main`-CI erneut prüfen, Ledger auf
   den Merge-Commit aktualisieren.

### 0.3 Nicht-Ziele / verbotene Behauptungen (Non-Claims, für immer)

- Kein Fake-CUDA: keine Kernel-Treiber, kein `vulkan-1.dll`/`nvcuda.dll`-Ersatz auf
  Systemebene, kein CUBIN/SASS-Emulator-Anspruch. User-Mode Vulkan/CPU + CUDA-Source-Migration.
- Kein zweites Transformer-Runtime: llama.cpp bleibt AR-Teacher-Engine; HCSUDA besitzt
  Orchestrierung, Vault, Memory-Planning, APIs, UI, Tools, Metriken.
- Kein 9B-/Full-Modell-Vulkan-Lauf auf diesem PC ohne begrenzten Memory-Plan + explizite
  Owner-Freigabe (Halt **B-007**, §1.3/§3.4). Tiny bounded Kernel-Tests (`hcsdlm`) bleiben erlaubt.
- Keine erfundenen Zählungen, Hashes, Speedups, Trainings-Erfolge, CI-Status oder Benchmarks.
- Keine Gewichte/Adapter/Checkpoints/Datasets/`.part`-Dateien in Git oder Installern.
  Downloads nur mit sichtbarer Consent-Tafel (Repo, Datei, Größe, Lizenz, Revision, Digest).
- Kein „Release/stable“-Claim durch Agenten. Owner kontrolliert Release-Ausnahmen.
- Keine Hosted-Benchmark-Werte (SWE-bench/Terminal-Bench/τ-bench) für lokale Harnesses behaupten.
- Keine Modell-Qualitätsaussage aus Toy-Fixtures (V32-Lektion, s. §2.5).

---

## 1. Nicht-verhandelbare Regeln (geerbt aus V24–V29, niemals aufweichen)

1. **Inspect first** — Git-Stand, Branch, SHA, Presets, Tests, lokale Diffs, Docs, Hardware.
2. **User-Arbeit erhalten** — kein Reset/Clean/Force-Push/Überschreiben/Löschen uncommitted
   Arbeit oder lokaler Modelle. Die bei Plan-Erstellung uncommitteden V31/V32-Dateien sind
   Owner-Arbeit und werden als Paket `V30-001` inventarisiert, nicht still verworfen.
3. **Branch only, reviewbarer PR**, kein Force-Push auf `main`. Merge nur über PR mit grüner CI.
4. **Ein aktives Arbeitspaket zur Zeit** (sequentiell), unabhängige Read-only-Probes parallel erlaubt.
5. **Evidence before claims** — kein „Tests grün“ ohne Kommando, Count, Exit-Code, Environment.
6. **Fail closed** — unsupported Arch, Tokenizer-Mismatch, Mask-Leakage, malformter Checkpoint,
   Memory-Budget-Überschuss → strukturierter Fehler, kein stiller Fallback auf „irgendwas“.
7. **Keine maschine-riskierenden Experimente** — keine BIOS/Treiber/Pagefile/System-DLL/
   globale-Env-Änderungen; niemals OOM erzwingen (B-007-Ursache: PC-Crash durch OOM-Schutz).
8. **Unbegrenzte Loops verboten** — pro Failure max. 3 verschiedene, evidenzbasierte Reparaturen,
   danach präziser Blocker-Eintrag (ID, Root Cause, Evidence, Owner-Aktion).
9. **Local-first** — Loopback/lokal für Training/Inferenz; kein Cloud-Training, kein Remote-Inference,
   kein Daten-Upload ohne explizite, scoped Owner-Freigabe. Ausnahme ausschließlich das in V32
   consented veröffentlichte HF-Model-Card-Repo (kein Binär-Upload ohne Owner-Login, §17).
10. **Kein totes UI** — jedes stabile Control hat eine getestete Wirkung.
11. **Externe Deps gepinnt** per exakter Commit/Tag + Lizenz, NOTICE, SBOM, Retrieval-Datum.
12. **SKIP ist niemals PASS.** Übersprungene Tests werden mit Grund berichtet.

### 1.1 Self-Healing-Loop-Vertrag (aus V27/V28/V32 übernommen, verschärft)

Jedes Paket durchläuft denselben geschlossenen Kreis `T → K → A → V → S → W`:

| Schritt | Bedeutung | Pflicht-Artefakt |
|---|---|---|
| **T** Trigger | Konkreter Fehler/fehlender Beweis/Audit-Fund mit ID | Eintrag in `docs/v30s/FAILURES.md` |
| **K** Kontextprojektion | Nur relevante Evidenz (Log-Auszug, Diff, Messung) — kein Chat-Gedächtnis | Evidence-Zeile E-… in `EVIDENCE_INDEX.md` |
| **A** Aktion | Kleinste Änderung, die T kausal behebt; Hypothese vorher aufgeschrieben | Diff + Begründung im Ledger |
| **V** Verifikation | Zwei-Ebenen-Prüfung (§9.3): Ebene 1 deterministisch (Tests/Gates), Ebene 2 Provenance (SHA/Run-ID/Digest) | Kommando + Exit-Code + Output-Hash |
| **S** Stop | Erfolg = alle Verifier grün; Misserfolg nach 3 Versuchen = Blocker mit Owner-Aktion | Status im `STATUS.md`-Ledger |
| **W** Write-back | Ledger, README-Claims und STATUS führen den neuen Stand; Widersprüche werden korrigiert, nicht kommentiert | aktualisierte Ledgers |

### 1.2 Failure-Taxonomie (jede neue Beobachtung bekommt eine ID hier)

`BUILD_*`, `TEST_*`, `CI_*` (inkl. Runner-Image-Drift), `LINK_*` (FFI/Symbol), `MEM_*`,
`OomHardware` → `MEM_OOM_RISK`, `DOC_*` (veraltete Behauptung), `UI_*`, `SHOT_*`,
`REL_*` (Tag/Asset/Hash), `CLOUD_*` (Vercel/Alias), `CONSENT_*`, `BLOCKED_OWNER_*`.
Blocker-Record-Schema: `ID | Trigger | Root Cause (Hypothesen + Ausschluss) | Versuche (≤3) |
Finaler Status | Owner-Aktion | Evidence-Link`.

### 1.3 Geerbte Halts (gelten unverändert in V30)

| ID | Halt | Aufhebung nur durch |
|---|---|---|
| B-007 | Kein Vulkan-9B/Full-Model-Lauf auf diesem PC (OOM-Crash 2026-12-09) | Begrenzter Memory-Plan + explizite Owner-Freigabe + Tiny-Probe zuerst |
| R-03 | `cudaLaunchKernel`-Parität nicht gemessen | Gemessene Parität auf Tesla P4 (cc 6.1) mit toleranzgedecktem Diff |
| A1 | Installer unsigniert (kein Authenticode) | Owner-Zertifikat/KMS — Agenten-Doku reicht nicht |
| A2 | Kein Clean-VM-Lauf des Installers | Disposable-VM-Nachweis (Owner/CI-Service) |
| A3 | Kein physikalischer Intel/Phone-QA | Hardware-QA-Protokoll mit Fotos/Logs |
| B-006 | WSL-Pfad-Test 81/1 offen | Reproduzierter, gefixter oder als Blocker bestätigter WSL-Lauf |
| Q-NEW-01 | dQwen3.5/llama.cpp-Diffusion-Pfad unverifiziert | End-to-End-Probe mit echten Gewichten (nur consented) |

---

## 2. Repository-Wahrheit bei Plan-Erstellung (2026-12-14, gemessen, nicht kopiert)

### 2.1 Git- und Release-Stand

| Item | Gemessener Wert |
|---|---|
| Aktiver Branch | `feat/v29-platform-lane` |
| HEAD | `3933d75 feat(v29): platform lane with app shell, HF contract and agentic studio` |
| `origin/main` | `08fe43d` (docs-only nach v16.0.2) — Branch-Divergenz: 33 Dateien, +1219/−69 ggü. `origin/main...HEAD` |
| Published Release | **v16.0.2** @ `73774cb`, Tag auf `main`, Assets hash-verifiziert (`STATUS_CURRENT.md`) |
| Ungecommitted (Worktree) | 10 modifizierte Dateien (+225/−8): `ci.yml`, `CMakeLists.txt`, `README.md`, Android-Java (2), `build_android_apk.ps1`, Studio-`app.js`/`index.html`, Installer-Test, `tools/hcsuda_setup/main.cpp`; dazu ~45 untracked Dateien (V31/V32-Pläne, Ledgers, Screenshots, `scripts/hcs_v3*.py`, `android/.../jni/train_bridge.cpp`) |
| Offene PRs | Keine. Historische PRs #2–#6 alle `MERGED` |
| GitHub-Repo | `timfromhcs/HCSUDA`, `defaultBranch=main`, Homepage `https://hcsuda-webgpu-demo.vercel.app`, latestRelease `v16.0.2` |

**Konsequenz:** Der Worktree enthält zwei uncommitted Generationen Arbeit (V31 + V32,
 untracked) auf einem committeten V29-Branch. V30-001 muss diesen Bestand vollständig
 inventarisieren und in committbare Pakete schneiden — nichts geht verloren, nichts wird
 „aus Versehen“ mitcommitted.

### 2.2 Cloud-Stand (gemessen 2026-12-14)

| Check | Ergebnis |
|---|---|
| `hcsuda-webgpu-demo.vercel.app` | **HTTP 200**, 25 319 B, OG-/Description-Meta korrekt (standalone WebGPU-Demo, nicht Native Runtime) |
| Letzter `main`-CI-Lauf | **Run `48660157365` FAILURE** (2026-12-10T22:14Z, `feat(v28.1): reconcile…`) |
| Lauf davor | `48655024406` success (docs-reconcile) — d. h. `main` war zuletzt grün, dann rot geworden |
| Branch-CI `feat/v29-platform-lane` | **Kein Lauf** (`gh run list --branch` leer) — die auf `origin/feat/v29-platform-lane` liegende Arbeit wurde nie in CI geprüft |

### 2.3 Der rote `main`-CI-Lauf im Detail (Root Cause bereits eingegrenzt)

Job-Ergebnisse von Run `48660157365`: Windows-Tests, MSVC-Static-Analysis, WebGPU-Gate,
Repo-Contract-Gates, Linux-CPU-Gate, Windows-Vulkan-Validation, Windows-Installer: **success**.
`Rust crates (windows-2022)`: **cancelled**. `Rust crates (ubuntu-latest)`: **failure** mit:

```text
warning: hcsuda-rt@16.0.2: hcsuda_shim import library not found; FFI tests will SKIP
error: linking with `cc` failed: exit status: 1
rust-lld: error: undefined symbol: hcsShimGetVersionString   (crates/hcsuda-rt/src/lib.rs:627)
rust-lld: error: undefined symbol: hcsShimInit / hcsShimCreateContext / hcsShimDispatch / …
error: could not compile `hcsuda-rt` (test "ffi_smoke")
```

**Root Cause (Hypothese H1, durch Code bestätigt):** `crates/hcsuda-rt/build.rs` emittiert
bei fehlender Shim-Lib nur eine Warnung und **kein Link**, aber `src/lib.rs` referenziert
`hcsShim*` unconditional via `extern`. Das `ffi_smoke`-Test-Binary linkt deshalb gegen die
`hcsuda_rt`-RLib und scheitert am Linker — **bevor** der Runtime-SKIP-Pfad in
`tests/ffi_smoke.rs:47-50` je laufen kann. Die SKIP-Absicht ist im Code dokumentiert,
aber nicht implementiert. Auf Windows lokal existiert die Shim-DLL in Build-Verzeichnissen,
deshalb fällt der lokale Lauf grün aus und der Bug blieb bis zum `main`-CI-Lauf verborgen.

**Fix-Richtung (Paket V30-002, Details §10):** `build.rs` emittiert ein Cargo-Cfg
(z. B. `hcsuda_shim_linked`), wenn die Lib gefunden wurde; `ffi_smoke.rs` wird mit
`#![cfg(hcsuda_shim_linked)]` gegated und erhält einen ehrlichen SKIP-Stub-Test für den
Nicht-Link-Fall; optional die `hcsShim*`-Aufrufe in `lib.rs` hinter demselben Cfg mit
`unimplemented`-bzw. Err-Pfad fail-closed kapseln. Danach lokaler Beweis: `cargo test`
**ohne** Shim im Pfad (temporär umbenannt/isoliertes `CARGO_TARGET_DIR`) **und** mit Shim.

### 2.4 Was laut Ledgers als gebaut gilt — und was offen ist

| Quelle | Built (committet, Branch) | Offen / BLOCKED / PENDING |
|---|---|---|
| V29/V30-Ledger (`docs/v30/STATUS.md`) | Android-NDK/AVD-Beweise, Option-C-Shell, Skills-Registry+OpenAPI 47/47, HF-Pinning (Token off argv), SSE+Threads, SVG-Marks, APK debug `fdee52a5…` | V29-003 Termux-Lizenz (Owner), V29-014/015 Push/Tag/Release (Owner) |
| V31 (`docs/v31/STATUS.md`, untracked) | Model-Vault-Metadaten, JNI-Micro-Step, Skills-Picker+CTest/CI, RSI-Harness, Research-Ledger (13 Quellen), CTest 23 (3 SKIP), Final-Gates E-13 | **BLOCKED:** V31-003/007 Weights+Consent, V31-008 SSE buffered, V31-009 Authorization-Gate; **PENDING:** V31-010 REST-Diff/Worktree/Plan, V31-012 Live-MCP, V31-015 Adaptive Icon, V31-016 Rust-Parity-Shapes |
| V32 (`docs/v32/STATUS.md` + `FINAL_GATES.md`, untracked) | Consented Download dQwen3.5-0.8B (SHA `ef14cffb…`), Real-Weight-Micro-Step, Sweep 64→32→16→8, Tool-Contract-Validator, HF-Repo+Card+`metrics.json` publiziert, Screenshot-Galerie (67 indexiert) | **FAIL:** G8 EN/DE-Adherence 0.0 beim gewählten 8-Step-Checkpoint (Toy-Fixtures); **PARTIAL:** G12 Installer-GUI (kein Dialog-Screenshot), G14 HF-Binary-Upload fehlt (CLI unauthenticated, MCP-base64 3× rejected); **PENDING/BLOCKED:** G9 Live-Tool-Schema, G10 Server-Authorization |
| DLM (`docs/dlm/STATUS.md`) | CPU-Referenz, Vulkan-Tiny-Ops mit CPU-Oracle-Parität | Kein prä-trainiertes DLM-Modell, kein 9B, kein Vision-DLM, Q-NEW-01 offen |

### 2.5 Widerspruchs-Register (Plan-Erstellung) — wird in V30-001/012 geschlossen

| # | Widerspruch | Auflösung in V30 |
|---|---|---|
| W-01 | `README.md` behauptet V32-Sweep „selected: 64“, `docs/v32/FINAL_GATES.md` sagt „selected 8“ mit G8 FAIL | V30-012: eine Wahrheit aus `metrics.json`/Receipts; README oder Gates korrigieren |
| W-02 | `docs/v30/STATUS.md` sagt „branch build/mingw-portability“, real ist `feat/v29-platform-lane` aktiv | Ledger-Kopf in V30-001 korrigieren |
| W-03 | `docs/STATUS_CURRENT.md` (2026-12-10) kennt V31/V32 nicht; README (uncommitted) schon | STATUS_CURRENT in V30-012 auf finalen Stand ziehen (Datum + SHA) |
| W-04 | `docs/v32/STATUS.md` Kopf behauptet „IN PROGRESS“, `FINAL_GATES.md` desselben Ordners ist final gelaufen | V30-001: Status-Kopf aus Gates ableiten |
| W-05 | V31-STATUS: APK `67a14a46…`; `artifacts/` enthält `SHWTY-Mobile-v17.0.0.apk` — Zugehörigkeit/Hash muss frisch gerechnet werden | V30-011: SHA neu messen, ggf. neu bauen |
| W-06 | Vulkan: `vulkaninfo` listet nur Quadro P400, `nvidia-smi` zeigt Tesla P4 (TCC) + P400 (WDDM) | V30-003: Geräteinventar mit beiden APIs dokumentieren (TCC-GPU nicht als Vulkan-Device behaupten) |

---

## 3. Hardware-Profil dieser Maschine (gemessen 2026-12-14, read-only)

### 3.1 Inventar

| Komponente | Wert (gemessen) | Bedeutung für V30 |
|---|---|---|
| CPU | Intel Xeon E5-1620 0 @ 3.60 GHz, **4 Kerne / 8 Threads** (Sandy-Bridge-EP, AVX, **kein AVX2/FMA**-Nachweis — muss per Probe verifiziert werden, s. §3.3) | CPU-Lane ist der verlässliche Referenzpfad; AVX2-Claims aus README-Badges gegen tatsächliche ISA prüfen (Anti-Claim-Gate) |
| RAM | **15,93 GiB** gesamt (6× Micron DDR3-1600, gemischt 2+4+2+4+2+2 GiB), ~8,1 GiB frei im Messmoment | Hardes Budget: alles, was >~10 GiB resident will, ist auf dieser Maschine nicht seriös testbar |
| Pagefile | 4 608 MiB allokiert, Peak 67 MiB | Pagefile ist **kein** RAM-Ersatz für Modelle; mmap-Bytes ≠ resident (Regel §1) |
| GPU 0 (Display) | NVIDIA Quadro P400, **2 GiB**, WDDM, Treiber 582.78 (CUDA 13.0 laut `nvidia-smi`), Vulkan 1.4.312, Conformance 1.4.1.3 | Vulkan-Device für `windows-validation`/`windows-tests`-Lanes und Benchmarks; 2 GiB deckelt jede Vulkan-Allokation |
| GPU 1 (Compute) | NVIDIA Tesla P4, **7 680 MiB**, TCC-Mode, cc 6.1 (Pascal), 27 °C idle | CUDA-Probe-Pfad (historisch: torch 2.7.1+cu126, FP32-Diff 4,58e-05); **nicht** in `vulkaninfo` sichtbar → nie als Vulkan-Device führen |
| Anzeige/Extra | Parsec Virtual Display Adapter (Remote-Desktop) | Screenshots entstehen über den lokalen Loopback-Server, nicht über Parsec |
| Disk C: | 256-GB-SSD (P3-256), 237,3 GiB gesamt, **78,9 GiB frei** | Build-Verzeichnisse + Toolchain; Freiraum-Gate vor jedem Full-Build |
| Disk D: | 1-TB-HDD (WD10EZEX), 931,5 GiB gesamt, **851,5 GiB frei** | Modell-/Artifact-Ablage (`D:\HCSModels`, `models/`), HDD-lazy-Strategie (V24 §6) |
| OS | Windows 11 Pro für Workstations, Build 26200, x64 | Presets `windows-*` sind der Primärpfad; `linux-cpu` nur über CI/WSL beweisbar |

### 3.2 Toolchain (gemessen)

CMake 4.4.4 · Git 2.55 · GitHub CLI 2.106.1 (authentifiziert als `timfromhcs`, Token in
keyring + `GH_TOKEN`) · Python 3.11.9 (`python`, **ohne torch** im Default-Env) ·
Python 3.14.7 (`python3`, WindowsApps-Shim) · Rust/cargo 1.100.1 (2026-11 nightly-Stil) ·
Node 26.15 / npm 11.21 · **kein `ninja` im PATH** (Linux-Preset braucht Ninja → nur CI) ·
Vulkan SDK 1.4.363 (`vulkaninfo` vorhanden) · `nvidia-smi` 582.78/CUDA 13.0.
`.venv-cuda-pascal` existiert im Repo (torch-Pascal-Umgebung, historisch) — Nutzung nur
nach frischer Versionsmessung, nie aus dem Gedächtnis behaupten.

### 3.3 Hardware-Sicherheitsregeln für V30 (aus B-007 gelernt)

1. Vor jedem Lauf, der Modelle lädt: Memory-Plan schriftlich (Dateigröße, erwarteter
   Resident-Anteil, KV/Workspace, Puffer ≥ 4 GiB frei erwartet nach dem Lauf).
2. `mmap` ≠ RAM: Dateigröße eines GGUF/Safetensors ist **kein** Resident-Beweis. JVM/Python-
   Heap + Treiber-Allokationen zählen mit.
3. Tesla P4 (TCC) wird exklusiv von Compute-Prozessen genutzt; Display bleibt auf der
   P400. Kein Lauf darf die Display-GPU mit Compute belegen, während gescreenshottet wird.
4. Vulkan-Validation-Läufe sind tiny/bounded (≤256 MiB Allokationen) — dieselbe Disziplin
   wie die `hcsdlm`-Kernel-Tests.
5. Jeder Benchmark-Lauf protokolliert: Geräte-ID, Takt/Temperatur (`nvidia-smi`), freies RAM
   vorher/nachher, Pagefile-Peak. Läufe mit Thermal-Throttling werden verworfen und wiederholt.

### 3.4 Budget-Rechnung (warum B-007 auf dieser Maschine zwingend ist)

9B-Teacher Q4_K_M = 5 627 044 704 B ≈ 5,24 GiB rein an Gewichten. Dazu KV-Cache,
Compute-Workspace, Python/C++-Runtime, OS (~7–8 GiB belegt) und der von `llama.cpp`-Vulkan
historisch beobachtete Mehrfach-Allokationspfad: Auf 15,93 GiB RAM + 2 GiB P400-VRAM ist ein
„full offload“-Lauf rechnerisch nicht sicher darstellbar — exakt der B-007-Crash-Mechanismus.
Die 0,8B-Schüler-Gewichte (1,75 GB Safetensors-Basis; V32-Download 1 504 822 808 B,
SHA `ef14cffb…`) sind dagegen mit ≥ 6 GiB Reserve sicher betreibbar und bleiben der
einzige erlaubte Real-Weight-Pfad in V30 (nur mit vorhandener Consent-Zeile, §11/§17).

---

## 4. Recherche-Basis — 3 Runden offene Fragen (Browser, 2026-12-14)

Durchgeführt über den vom Owner verbundenen Chrome (Browse-Extension, `browse 0.4.0`),
DuckDuckGo-HTML, HTTP 200 je Runde. Nur Titel/Domänen übernommen; keine Behauptung aus
Such-Snippets ohne Primärquelle wird als Fakt geführt — die Quellen sind Arbeits-Hypothesen
für die Pakete, die sie betreffen.

### 4.1 Runde R1 — Self-Healing-Loops, Verifikation, Vulkan/Memory, dLLM-Step-Sweeps

| Offene Frage | Gefundene Richtung (Quelle) | Konsequenz für V30 |
|---|---|---|
| Warum „reflection“ allein scheitert, grounded verification gewinnt | „Why naive self-critique fails and grounded reflection wins“ (taskade.com); arXiv 2607.25152 „causal structure of self-healing“; arXiv 2605.06737 reliability-aware framework | V30 §1.1: Verifier sind deterministische Kommandos + Digests, **kein** LLM-as-Judge als Gate (vgl. agdex.ai „LLM-as-a-Judge fails“). Stagnation-Erkennung: 3-Versuchs-Regel +expliziter Blocker statt Endlosschleife |
| Memory-Budget für LLM-Inferenz korrekt rechnen (Weights+KV+Workspace, Quant-Tabellen) | llama.cpp-VRAM-Guides 2026 (localllm.in, spheron.network, insiderllm.com Qwen3.5-Tabellen) | V30-003/§3.4: Budget-Formel wird im Hardware-Probe-Artefakt mit echten Zahlen dieser Maschine geführt; B-007 bleibt bis zu einer gerechneten Gegenprobe |
| Step-Sweep bei Masked-Diffusion-LLMs (adaptive Schritte, Remasking-Confidence) | Step-dLLM arXiv:2611.01320; OpenReview „Re-evaluating Confidence Remasking“; dllm-hub Qwen3-0.6B-diffusion | V30-010: Sweep-Ergebnis (64 v.s. 8) wird nicht als Qualitäts-Aussage verkauft; Remasking-Strategie als **gemessene** Variable im Bench-Protokoll führen, Pre-Registered Selection Rule (V32 §13) beibehalten |
| Confidence-Triggered Self-Verification | curvelabs.org Research 2026-03 | Für teure Verifier (Full-Build) Trigger-Schwellen definieren: nur bei Diff in betroffenen Targets volle Lane, sonst contract gates (§15) |

### 4.2 Runde R2 — Reproduzierbarkeit, Artefakt-Provenance, GitHub-Releases

| Offene Frage | Gefundene Richtung | Konsequenz |
|---|---|---|
| Artefakte in GH-Actions beweisbar an Commits binden | GitHub Artifact Attestations (`docs.github.com` …/use-artifact-attestations), Actions-Digest-Feature 2025-03 | V30-015: Installer/APK/Wheel mit SHA-256-Manifest **und** — wo ohne Owner-Credentials möglich — Attestation; mindestens `SHA256SUMS` + Run-ID im Ledger |
| Bit-für-bit-Reproduzierbarkeit (SOURCE_DATE_EPOCH, gepinnte Action-SHAs) | Docker-Docs „Reproducible builds with GitHub Actions“; diverse 2026-Guides | V30-014: `SOURCE_DATE_EPOCH` im Release-Job fixieren, Action-Pins prüfen; Repeat-Build-Gleichheit (v16.0.2-Muster `796ebd9e…` ×2) als Gate wiederholen |
| SHA-256-Manifests pro Release-Set post-publish verifizieren | GitHub-Issue-Muster „Reproducible distribution inputs“ | V30-015: Post-Publish-Verifikation (Download → Hash → Ledger) ist Teil von DoD, nicht optional |

### 4.3 Runde R3 — Android-Foreground-Services, Playwright-Visual-QA, Termux-Lizenz

| Offene Frage | Gefundene Richtung | Konsequenz |
|---|---|---|
| FGS-Deklarationstypen + `USE_EXACT_ALARM` unter modernen Targets | developer.android.com „Declare foreground services“, „Schedule alarms“; Google-Play-Policy FGS | V30-011: Manifest-Types gegen Play-Policy prüfen; Option-C-Shell bleibt (kein Termux-Bundling ohne Lizenz-ADR, V29-003) |
| Deterministische Screenshot-Baselines in CI | Playwright `toHaveScreenshot`, Masking dynamischer Inhalte, Docker-für-CI-Muster (playwright.dev/docs/test-snapshots) | V30-013: Capture-Protokoll mit fixen Viewports, Seed/Clock-Freeze-Versuch, Maskenliste; lokale Baselines ≠ CI-Baselines unkommentiert mischen |
| Termux-API als Bibliothek einbetten vs. externe App | Termux-API-Permission-Modell (deepwiki/termux-api) | Lizenz-Entscheidung bleibt Owner-Gate (§17); V30 baut daran **nichts** vorbei |

**Recherche-Disziplin:** Jede Runde oben steht mit Datum, Werkzeug (Browse/Chrome) und
Suchbegriffen im Evidence-Ledger (`docs/v30s/RESEARCH_ROUNDS.md`). Behauptungen aus
Sekundärquellen werden in Paketen nur als Hypothese mit Verifier geführt.

---

## 5. Zielarchitektur (unveränderte Lanes, jetzt mit Beweis-Pflicht je Lane)

```text
┌────────────────────────────────────────────────────────────────────────┐
│ Studio (loopback REST, src/api/rest) ── SSE/Threads/Tools/Skills       │
│   ├─ Ebene 1 Verifier: OpenAPI-Contract, CTest, check-*.ps1            │
│   └─ Ebene 2 Provenance: Run-ID, SHA-256, plan_state_hash              │
├────────────────────────────────────────────────────────────────────────┤
│ Compute: CPU-Referenz (oracle) ══ Vulkan (P400, tiny/bounded)          │
│          HCSIR-Subset · CUDA-Source-Migration · Rust-Crates (5)       │
├────────────────────────────────────────────────────────────────────────┤
│ DLM-Lane: consented 0.8B-Gewichte · CPU-Micro-Step · Sweep · Bench     │
│ HF-Vault: nur Metadaten lokal; Weights nie in Git (Consent-Tafel)      │
├────────────────────────────────────────────────────────────────────────┤
│ Android SHWTY: Option-C-Shell · FGS · JNI-Bridge · AVD-Beweise        │
└────────────────────────────────────────────────────────────────────────┘
Cloud: GitHub Actions (8+ Jobs) · Vercel-Demo (HTTP 200) · GH-Release (Owner)
```

Keine neue Lane wird in V30 eröffnet. V30 ist ein **Beweis-, Reparatur- und Merge-Zyklus** —
Feature-Tiefe (Live-MCP, SSE-Transport-Refactor, Termux-Lizenz) bleibt als Blocker mit
Owner-Aktion stehen, falls die Zeit/Beweislage nicht reicht (§17), statt halbfertig gemergt zu werden.

---

## 6. Das Ledger-System (durable files, ab V30-000)

| Datei | Inhalt |
|---|---|
| `AGENTS_HCSUDA_V30.md` | Dieser Plan (normativ) |
| `docs/v30s/STATUS.md` | Paket-Ledger V30-000…030 mit Status + Evidence-Links |
| `docs/v30s/EVIDENCE_INDEX.md` | E-01…: jede Messung mit Kommando, Datum (UTC), Exit-Code, Kurz-Hash |
| `docs/v30s/FAILURES.md` | Failure-Taxonomie + Blocker-Records (§1.2) |
| `docs/v30s/GATES.md` | Gate-Matrix: Gate, Kommando, Erwartung, Ergebnis (lokal + Cloud getrennt) |
| `docs/v30s/HARDWARE_PROBE.md` | Maschineninventar §3 mit Roh-Kommandos |
| `docs/v30s/RESEARCH_ROUNDS.md` | R1–R3 mit Suchbegriffen, Quellen, Konsequenzen |
| `docs/v30s/BENCHMARKS.md` + `bench/*.json` | Roh-Benchmarks + Auswertung |
| `docs/v30s/SCREENSHOTS.md` + `docs/screenshots/v30s/` | Shot-Liste, Viewports, SHA-256, Capture-Protokoll |
| `docs/v30s/RELEASE.md` | Merge-/PR-/Cloud-Nachweis; Owner-only-Aktionen |
| `docs/STATUS_CURRENT.md` | Wird am Zyklus-Ende auf den finalen Stand fortgeschrieben (W-03) |

Checkpoint-Format je Paket (aus V27 §8 übernommen): `UTC, HEAD-SHA, Branch, aktive Pakete,
geänderte Dateien, ausgeführte Kommandos mit Exit-Codes, Blockers, nächste Aktion`.

---

## 7. Arbeitspakete V30-000 … V30-030 (Ausführungsreihenfolge, je Paket: Verifier → Fix → Beweis)

### Phase 0 — Inventar & Ledger (kein Code)

- **V30-000 Ledger-Anlage.** `docs/v30s/*` anlegen, §2-Wahrheit als E-01..E-05 eintragen,
  Widerspruchs-Register W-01…W-06 als FAILURES mit Owner `V30-001/012`.
  *Verifier:* Dateien existieren, `git status` zeigt sie als untracked, kein Code geändert.
- **V30-001 Uncommitted-Bestand schneiden.** Jede der 10 modifizierten + ~45 untracked
  Dateien wird klassifiziert: (a) gehört zu V31, (b) zu V32, (c) zu V30-Seed (z. B.
  `ci.yml`-Skills/Research-Steps, `CMakeLists`-Tests). Ergebnis: Commit-Kandidaten-Liste
  in `EVIDENCE_INDEX`, Entscheidungs-Spalte je Datei. *Verifier:* Liste deckt `git status
  --porcelain -uall` zu 100 % ab (Skript-Abgleich). **Nichts wird committet, bevor die
  lokalen Gates (Phase 1) auf genau diesem Bestand gelaufen sind.**

### Phase 1 — Lokale harte Gates auf dem realen Worktree (der „Ist-Zustand“, ehrlich)

- **V30-002 Rust-Link-Bug (CI_BLOCKER aus §2.3).** Fix nach §2.3: Cfg-Gate in `build.rs` +
  `ffi_smoke.rs`-Stub; danach `cargo test --workspace` (1) mit Shim auffindbar,
  (2) in isoliertem Target-Dir **ohne** Shim — beide Exit 0, Fall (2) berichtet SKIP im
  Log. `cargo fmt --check`, `cargo clippy --workspace --all-targets -- -D warnings`.
  *Stop:* nach 3 Fehlversuchen Blocker `LINK_UBUNTU_FFI` mit Log-Auszug.
- **V30-003 Hardware-Probe-Artefakt.** §3 als `HARDWARE_PROBE.md` mit Roh-Outputs
  (`vulkaninfo --summary`, `nvidia-smi`, CPU/RAM/Disk), ISA-Nachweis (AVX2 ja/nein per
  CPUID/Compiler-Probe), Memory-Budget-Tabelle für 0,8B/9B. *Verifier:* Datei enthält
  Kommandos + Datum; keine Zahl ohne Messung.
- **V30-004 Repo-Contract-Gates.** `check-secrets.ps1`, `check-openapi.ps1`,
  `check-doc-consistency.ps1`, `check-version-manifest.ps1`, `check-shader-coverage.ps1`,
  `check_bench_table.py`, `check_supply_chain.py`, `check_skills_registry.py`,
  `check_research_ledger.py`, `git diff --check` — sequentiell, Exit-Codes ins Ledger.
  *Hinweis:* Version-Gate erwartet 16.0.2; falls V31/V32-Bestand sie bricht, ist das ein
  `DOC_VERSION_DRIFT`-Fail mit Fix in V30-012, keine stille Anpassung des Gates.
- **V30-005 C++-Builds lokal.** `windows-cpu-only` (Pflicht) und, soweit Vulkan-Device
  verfügbar, `windows-tests`/`windows-validation` aus den Presets; CTest mit
  `--output-on-failure`. UI-Tests (3) dürfen SKIP sein — gezählt, begründet, nie PASS.
  *Verifier:* `ctest` Summary-Zeile im Evidence-Index (passed/skipped/failed getrennt).

### Phase 2 — Funktionale Lücken, die das Merge blockieren würden

- **V30-006 CI-Vertrag auf dem Branch.** Nach V30-002/004 committet der Agent einen
  **Checkpoint-Commit** (nur wenn Gates grün) und pusht den Branch; GitHub Actions muss
  auf `feat/v29-platform-lane` laufen (Trigger prüfen, ggf. `ci.yml`-Trigger ehrlich
  dokumentieren — kein Gate wird abgeschwächt, um es grün zu bekommen).
  *Verifier:* Run-ID + Job-Tabelle in `GATES.md`. Dies ist der erste Cloud-Beweis des Zyklus.
- **V30-007 Android-Nachweis auffrischen.** `scripts/build_android_apk.ps1` neu laufen
  lassen; APK-SHA-256 frisch messen (W-05), AVD-Install/Selftest/Service-Start/Stop
  wiederholen oder — falls AVD nicht verfügbar — als `SKIP` mit Grund führen. Debug-
  Signing bleibt explizit Non-Claim.
- **V30-008 DLM-Konsistenz (W-01).** Sweep-Receipts (`docs/v32/RECEIPTS.md`,
  `artifacts/v32/`) als Quelle der Wahrheit: 64-vs-8-Frage aus `metrics.json` beantworten,
  README- und Gates-Texte angleichen, G8-FAIL (EN/DE 0.0 @ 8 Steps) bleibt sichtbar stehen.
  Kein neues Training in V30 ohne neue Consent-Zeile.

### Phase 3 — Benchmarks (neu gemessen, §13)

- **V30-009 CPU+Vulkan-Bench.** Frische Läufe: 30 Wiederholungen / 5 Warm-ups (V27-Protokoll),
  Roh-JSON unter `docs/v30s/bench/`, Tabelle in `BENCHMARKS.md`, README-Zahlen danach
  ersetzen (nicht mitteln mit Historischem). Thermik-/RAM-Protokoll §3.3.5 einhalten.
- **V30-010 Tool-/Sprach-Contract-Messung.** Bestehende Validatoren (`hcs_v32_bench.py`,
  `hcs_v32_tool_call.py`) unverändert erneut laufen lassen; Ergebnis 1.0/0.0 ehrlich
  berichten; keine Fixture-Änderung zur Schönfärbung. *Verifier:* Exit-Codes + `metrics.json`-Hash.

### Phase 4 — Visual Proof (neu erzeugt, §14)

- **V30-011 Studio-Screenshots.** Lokalen Loopback-Server starten (kein Cloud, kein Login),
  Shots: Desktop-dark, Desktop-light, Tablet, Mobile-390, Reduced-Motion,
  Agent-Stream/Tool-Card, Skills-Picker. Pro Shot: Viewport, Datum, SHA-256 in
  `SCREENSHOTS.md`. „Kein totes UI“: je Control ein Klick-/Funktions-Beweis (Playwright
  oder manueller Browse-Klick mit Snapshot-Vorher/Nachher).
- **V30-012 SHWTY-/Galerie-Screenshots.** Vorhandene v30/v31-PNGs inventarisieren; AVD-
  Shots nur mit frischem Datum als „current“ führen, sonst als historisch labeln.
  Bildfehler (leere Panels, tote Buttons) werden als `UI_*`-Failures mit Fix oder
  Blocker geführt — Screenshots werden **vor** dem Fix und **danach** erzeugt.
- **V30-013 README-Wahrheit (W-03 + Anti-Veraltung).** Jedes README-Claim gegen Dateisystem/
  Ledger prüfen: Version (16.0.2 vs. Dev-Identitäten kennzeichnen), Test-Counts (256 C++ /
  53 Rust nur, wenn frisch gezählt), Benchmark-Zahlen (= V30-009), Screenshot-Pfade
  (= V30-011/012), Release-Status (= `STATUS_CURRENT`, §16-Stand). Prüf-Skriptauszug ins
  Evidence-Ledger; Datum im README-„Visual proof“-Block auf den Capture-Tag setzen.

### Phase 5 — Harte End-Gates (lokal + Cloud, §15)

- **V30-014 Lokaler Final-Run.** Alle Gates aus Phase 1 auf dem **finalen** Tree erneut
  (keine Wiederverwendung alter Logs): C++-Presets, CTest, Rust komplett, alle
  `scripts/check-*`, V31/V32-Validatoren, `git diff --check`, Secret-Scan auf
  `git ls-files` (inkl. neu committeter Dateien — Token-/Key-Leak-Check vor Push!).
- **V30-015 Cloud-Final-Beweis.** PR-Stand: alle Actions-Jobs grün (inkl. Rust-Ubuntu +
  Windows), Vercel-Alias HTTP 200 mit Commit-Zuordnung, GH-Release-Assets des
  **publizierten** v16.0.2 unverändert (kein Überschreiben). Artefakt-SHAs der CI-Uploads
  mit lokalem Repeat-Build vergleichen, wo das deterministische Setup es hergibt
  (`SOURCE_DATE_EPOCH` fixiert, §4.2).

### Phase 6 — Merge nach `main` (Owner-Autorisierung durch diesen Auftrag)

- **V30-016 PR öffnen.** Titel aus den Paket-IDs, Body = Gate-Tabelle + Non-Claims +
  Widerspruchs-Auflösungen. Base `main`, Head `feat/v29-platform-lane` (oder der dann
  aktive Feature-Branch — **kein** Direkt-Push, **kein** Force).
- **V30-017 Merge-Gate.** PR-CI muss auf dem exakten Merge-Commit grün sein; rote Jobs =
  zurück in Phase 5 (max. 3 Runden, dann Blocker-Bericht an Owner statt Merge).
- **V30-018 Merge + Post-Merge-Beweis.** Merge (Merge-Commit, keine Squash-Historie-
  Zerstörung der Ledger-Kette), danach: `main`-CI-Lauf abwarten + verifizieren,
  `origin/main` ziehen, `STATUS_CURRENT.md` + `docs/v30s/RELEASE.md` mit Merge- und
  CI-SHA fortschreiben, Vercel-Deploy-Stand erneut HTTP-200-prüfen.
  **Kein neuer Tag, kein neues GitHub-Release, kein Signing** in V30 — das ist ein
  separates Owner-Gate (§17), auch wenn der Merge selbst autorisiert ist.

### Phase 7 — Abschluss & Übergabe

- **V30-019 Abschluss-Ledger.** `STATUS.md` final: je Paket DONE/BLOCKED/SKIP-mit-Grund,
  offene Owner-Aktionen nummeriert. Jede README-/STATUS-Behauptung final gegen den
  Merge-Commit geprüft (Anti-Veraltungs-Gate, §15.4).
- **V30-020 Übergabe an Owner.** Kurzer Abschlussbericht im Chat (deutsch): was gebaut/
  gefixt/gemessen wurde, Cloud-Status, was **bewusst offen** bleibt (Blocker-Liste §17),
  und die nächsten empfohlene Schritte — ohne Schönfärbung.

---

## 8. Gate-Matrix (normativ — „alles grün“ heißt genau diese Liste)

### 8.1 Lokale Gates (alle Exit 0, auf dem finalen Tree)

| Gate | Kommando (Referenz) | Erwartung |
|---|---|---|
| Whitespace | `git diff --check` | Exit 0 |
| Secrets | `scripts/check-secrets.ps1` | `SECRET_SCAN_PASS` |
| OpenAPI | `scripts/check-openapi.ps1` | `OPENAPI_PASS` (Pfad-Count = Ist) |
| Doc-Konsistenz | `scripts/check-doc-consistency.ps1` | `DOC_CONSISTENCY_PASS` |
| Version | `scripts/check-version-manifest.ps1` | `VERSION_MANIFEST_PASS` (16.0.2, solange kein Release-Gate) |
| Shader-Coverage | `scripts/check-shader-coverage.ps1` | Exit 0 |
| Skills/Research | `check_skills_registry.py`, `check_research_ledger.py` | `*_PASS` |
| Bench-Tabelle | `check_bench_table.py` | Exit 0 (gegen V30-009-Rohdaten) |
| Supply-Chain | `check_supply_chain.py` | Exit 0 |
| C++ CPU | Preset `windows-cpu-only` Build + CTest | 0 failed; SKIP gezählt |
| C++ Vulkan | Preset `windows-validation` (P400, bounded) | 0 failed |
| Rust | `cargo test --workspace`, `fmt --check`, `clippy -D warnings` | Exit 0 (mit **und** ohne Shim, V30-002) |
| V31/V32-Validatoren | `hcs_v31_rsi.py`, `hcs_v32_*.py` | je nach Fixture-Stand ehrlich (G8-FAIL bleibt FAIL, kein Gate-Betrachten) |

### 8.2 Cloud-Gates (alle `success`, keine `cancelled`-Jobs)

GitHub Actions auf dem PR-Commit **und** auf `main` nach dem Merge: Windows-Tests,
Windows-CPU-only, Windows-Vulkan-Validation, MSVC-Static-Analysis, Linux-CPU (Ninja),
Rust (windows-2022 **und** ubuntu-latest), WebGPU-Demo-Gate, Repo-Contract-Gates,
Installer-Job. Zusätzlich: Vercel-Alias HTTP 200 (Commit-Zuordnung dokumentiert),
GitHub-Release-Seite v16.0.2 unverändert erreichbar.

### 8.3 Anti-Veraltungs-Gate (README/STATUS, wird als eigenes Gate gezählt)

Skriptgestützte Prüfung: (1) alle internen README-Links existieren, (2) jede im README
genannte Datei (`docs/…`, Screenshots, `*.json`) existiert, (3) Versionsstrings in
README/STATUS_CURRENT/CITATION/pyproject/Cargo/CMake sind konsistent oder als
Dev-Identität markiert, (4) Benchmark-Zahlen im README == `BENCHMARKS.md` == Roh-JSON
Mittelwerte, (5) Screenshot-Datumsangaben ≤ 7 Tage vor dem Merge-Tag oder als historisch
gelabelt. Ergebniszeile `README_TRUTH_PASS`/`FAIL` ins Ledger.

---

## 9. Verifikations-Disziplin

### 9.1 Evidence-Regeln
Jede E-Nummer: `Datum-UTC | Kommando | Exit | Output-Kurzform | Datei-Hash (falls Artefakt)`.
Logs > 200 Zeilen werden als Datei unter `docs/v30s/evidence/` committed (klein halten:
nur relevante Auszüge + Hash der Voll-Logs, falls diese lokal verbleiben).

### 9.2 Zwei-Ebenen-Verifikation (aus V28)
Ebene 1 = deterministische Verifier (Tests/Gates). Ebene 2 = Provenance (SHA-256 des
Artefakts, Run-ID der CI, `plan_state_hash` des Ledgers). Ein Paket ist erst DONE, wenn
beide Ebenen im Ledger stehen.

### 9.3 Retry-Regel
Pro Failure ≤ 3 evidenzbasierte Reparatur-Versuche, jede mit neuer Hypothese. Danach:
Blocker-Record (§1.2) und weiter zum nächsten Paket — kein stilles Weitermachen auf roter Basis.

---

## 10. Paket V30-002 im Detail (Rust-Link-Fix, erster Code-Eingriff)

1. `crates/hcsuda-rt/build.rs`: bei gefundenem Shim zusätzlich
   `println!("cargo::rustc-cfg=hcsuda_shim_linked");` und
   `cargo::rerun-if-changed` für die Shim-Pfade; sonst nur die Warnung (unverändert ehrlich).
2. `crates/hcsuda-rt/tests/ffi_smoke.rs`: Kopf `#![cfg(hcsuda_shim_linked)]` hinter den
   Doc-Kommentar; darunter ein alternativer Test ohne Cfg, der
   `eprintln!("SKIP: hcsuda_shim not linked …")` ausgibt und als PASS-im-Skip-Sinn (ehrlich
   als SKIP im Log, nicht als FFI-Beweis) endet.
3. Optional (nur falls Lib-Unit-Tests ohne Shim ebenfalls link-fehlschlagen):
   FFI-Aufrufe in `lib.rs` fail-closed kapseln — `#[cfg(hcsuda_shim_linked)]`-Pfad =
   Status quo; ohne Cfg = Err(`HCS_E_NOT_AVAILABLE`-artiger Fehlerstring), keine Panic.
4. Beweise: (a) `cargo test --workspace` lokal mit Shim, (b) `CARGO_TARGET_DIR` isoliert
   ohne Shim-Pfad, (c) CI-Lauf auf dem Branch (V30-006) mit Ubuntu-Job grün.
5. **Verboten:** den Ubuntu-Job aus der CI zu streichen oder `continue-on-error` zu setzen,
   um „grün“ zu simulieren. Der Job bleibt Pflicht-Gate (§8.2).

---

## 11. DLM-/Modell-Regeln in V30

- Einziger erlaubter Real-Weight-Pfad: die bereits consented geladenen/vorhandenen
  0,8B-Gewichte (`models/dQwen3.5-0.8B-Base` bzw. `D:\HCSModels`, SHA gegen
  `docs/v32/CONSENT.md` prüfen). Kein neuer Download ohne neue Consent-Tafel (§0.3).
- Kein Training über den V32-Micro-Step hinaus als „Qualität“ verkaufen; Sweep- und
  Tool-/Language-Messungen (V30-010) werden mit ihren echten Scores (inkl. 0.0) geführt.
- HF-Binary-Upload bleibt Owner-Gate (CLI-Login). Der Agent veröffentlicht in V30 nichts
  Neues auf Hugging Face und pusht keine Checkpoints.

---

## 12. Android-Regeln in V30

- Option-C-Shell (app-private, kein Root, kein Termux-Bundling) bleibt der beweisbare Pfad.
- AVD-Beweise sind x86_64-Emulator-Beweise; physikalische arm64-QA (A3) wird nie daraus abgeleitet.
- Manifest/FGS-Typen gegen aktuelle Android-Policy (R3) prüfen; fehlende `strings.xml`/
  Adaptive-Icon-Items (V31-014/015) sind entweder kleine ehrliche Fixes **mit** AVD-Beweis
  oder bleiben nummerierte Blocker — kein stilles Weglassen.

---

## 13. Benchmark-Protokoll (V30-009)

1. Maschine in definierten Zustand bringen: keine anderen Lastprozesse, GPU-Temperatur
   notieren, freies RAM + Pagefile-Peak vorher notieren.
2. Pro Backend (CPU, Vulkan/P400): 5 Warm-ups verwerfen, 30 Läufe messen, Median +
   Mittelwert + Min/Max + Streuung berichten (VK: Wall-Clock um Submit+Wait, da keine
   Timestamp-Queries — bekannte Limitation aus `KNOWN_LIMITATIONS.md`, im Bericht nennen).
3. Roh-JSON je Lauf (Commit, Geräte-ID, Takt, Temp, RAM vorher/nachher, Exit) unter
   `docs/v30s/bench/`; `BENCHMARKS.md` daraus generiert/tabelliert; README-Zahlen = diese
   Tabelle. Historische v27-Zahlen werden als historisch gekennzeichnet, nicht überschrieben.
4. Mobile-Zahlen (falls AVD verfügbar): Prozess-Neustart-Samples mit Thermal-State,
   Non-Comparability-Hinweis wie in `docs/v30/MOBILE_BENCHMARKS.md`.

---

## 14. Screenshot-Protokoll (V30-011/012)

1. Determinismus: feste Viewports (1280×800, 768×1024, 390×844), Theme/Skala fixiert,
   dynamische Inhalte (Uhrzeit, Zufalls-IDs) in der Shot-Liste als Masken deklariert.
2. Je Shot: PNG + Eintrag in `SCREENSHOTS.md` (Pfad, Viewport, UTC, SHA-256-Kurzform,
   was der Shot beweist). Galerie-Seite (`SCREENSHOTS.html`-Muster aus V32) aktualisieren.
3. Kein totes UI: Jeder sichtbare Button/Tab im Shot muss in einem der Beweise
   (Playwright-Klick, AVD-`uiautomator`, REST-Call) eine Wirkung gezeigt haben.
4. README „Visual proof“-Block verlinkt nur aktuelle (`v30s/`) Shots; historische
   Ordner (`v27/` etc.) im Text als historisch benennen.

---

## 15. Release-/Merge-Protokoll (§8-Gates sind die einzige Eintrittskarte)

1. **Vor Push:** Secret-Scan über `git ls-files` + gestagten Bestand (Token stehen in
   keiner Datei; `GH_TOKEN` nur Env). `git diff --check`, Doc-/Version-Gates grün.
2. **Branch-Push + PR:** nur mit grüner lokaler Gate-Matrix (§8.1). PR-Body enthält die
   Gate-Tabelle (lokal/Cloud getrennt), Non-Claims und offene Blocker.
3. **Merge-Bedingung:** PR-CI vollständig `success` (kein `cancelled`), mindestens die
   automatischen Contract-Gates grün. Rot = Phase-5-Schleife (max. 3 Runden).
4. **Nach Merge:** `main`-CI abwarten, `STATUS_CURRENT.md`/`RELEASE.md` fortschreiben
   (eigener Docs-Commit auf `main` ist **nicht** erlaubt → Folge-PR oder der Merge-Commit-
   Dokumentation im selben PR vor dem Merge finalisieren; die Ledger im PR müssen den
   Zustand „Merge steht aus, CI-Run-ID folgt“ ehrlich führen und werden nach dem Merge
   per kleinem Folge-PR auf `main` mit den Run-IDs geschlossen).
5. **Explizit nicht in V30:** neuer Tag/Release, Authenticode-Signing, Vercel-Promotion
   auf einen neuen Commit ohne Owner-Freigabe, HF-Uploads, Binary-Commits.

---

## 16. Sicherheits- & Ownership-Matrix

| Aktion | Agent (V30) | Owner |
|---|---|---|
| Lokale Builds/Tests/Benchmarks/Screenshots | ✅ autonom | — |
| Branch-Commit + Push (`feat/…`) | ✅ nach grüner lokaler Matrix | informiert im Bericht |
| PR öffnen + mergen (nach grüner PR-CI) | ✅ durch diesen Auftrag autorisiert | kann jederzeit stoppen |
| Tag / GitHub-Release / Vercel-Promotion | ❌ | ✅ explizit |
| Modell-Download / HF-Upload / Checkpoint-Publikation | ❌ (außer Bestand unverändert lassen) | ✅ Consent-Tafel + Login |
| 9B/Vulkan-Full-Run (B-007-Aufhebung) | ❌ | ✅ Memory-Plan + Freigabe |
| Termux-Lizenz-Entscheidung (V29-003) | ❌ | ✅ ADR |
| Signing (Authenticode/Keystore) | ❌ | ✅ Zertifikat bereitstellen |
| Löschen/Reset/Force-Push jeder Art | ❌ | ✅ |

---

## 17. Offene Fragen & Owner-Blocker bei Plan-Erstellung (ehrliche Liste, keine PASS-Behauptungen)

| ID | Frage/Blocker | Zuständig | Nächster Beweis, der ihn schließt |
|---|---|---|---|
| Q-01 | Warum wurde der Rust-Windows-Job in Run `48660157365` `cancelled`? (Timeout? Runner?) | Agent (V30-006, Logs lesen) | Job-Log-Zitat im Ledger |
| Q-02 | Sweep-Wahrheit 64 vs. 8 (W-01) | Agent (V30-008) | `metrics.json`/Receipts als Quelle |
| Q-03 | SSE ist buffered (`Content-Length`), nicht chunked — Transport-Refactor nötig? | Agent schätzt, Owner entscheidet Scope | ADR + Zwei-Ebenen-Beweis mit Zeitstempeln |
| Q-04 | Server-seitiges Autorisierungs-Gate für Tool-Side-Effects (V31-009) | Owner-Scope-Freigabe | Negativ-Test: unautorisierter Call wird abgelehnt |
| Q-05 | Live-MCP `tools/list|call` statt statischer Studio-Tabelle (V31-012) | Agent (optional, nur mit Zeitbudget nach Pflicht-Paketen) | Live-Call-Beweis im Studio |
| Q-06 | Termux A/B vs. Option C (V29-003) | Owner (Lizenz/ADR) | ADR-Datei |
| Q-07 | HF-Binary-Upload des V32-Checkpoints | Owner (`hf auth login`) | Read-back-SHA auf HF |
| Q-08 | EN/DE-Qualität des DLM (G8 FAIL @ 8 Steps) | Owner (Trainings-Scope/Budget) | Neuer Sweep mit ehrlichem Score |
| Q-09 | Installer-GUI-Dialog-Screenshot (G12 PARTIAL) | Agent (V30-011-Scope) falls GUI-Build existiert, sonst Blocker | Screenshot vom echten Dialog |
| Q-10 | Clean-VM-Installertest (A2), Signing (A1), Physical QA (A3) | Owner | QA-Protokolle |
| Q-11 | B-007-Aufhebung (9B auf dieser Maschine) | Owner + Memory-Plan | Gerechnetes Budget + Tiny-Probe + explizite Freigabe |
| Q-12 | `cudaLaunchKernel`-Parität R-03 auf Tesla P4 | Agent (optional, nur bounded) | Diff-Messung §10-analog |
| Q-13 | WSL-Pfad-Test B-006 (81/1) | Agent/CI | WSL-Lauf-Protokoll |

---

## 18. Historische Evidenz (wird zitiert, nicht neu behauptet)

- v16.0.2-Publikation, Repeat-Build-Hash `796ebd9e…`, CI-Run `48651425614` success — `docs/v29/*`.
- V28-Trainings-/Bench-Beweise (synthetisch, lokal) — `docs/v28/{TRAINING_PROOF,BENCH_PROOF}.md`.
- Tesla-P4-CUDA-Probe (cc 6.1, torch 2.7.1+cu126) — `docs/v11.3/evidence/cuda-probe.json`.
- V29/V30-Platform-Beweise (APK, SSE, Skills) — `docs/v30/EVIDENCE_INDEX.md`.
- V31/V32-Beweise (Consent, Sweep, HF-Card) — `docs/v31/EVIDENCE_INDEX.md`, `docs/v32/RECEIPTS.md`.
- Ältere Masterpläne V9–V27 bleiben historisch; dieser Plan ersetzt keine davon rückwirkend.

---

## 19. Terminal-Kommando (GOAL, für den ausführenden Agenten)

> Führe V30-000 → V30-020 in Reihenfolge aus. Beginne mit V30-000/001 (Ledger +
> Inventar des uncommitted Bestands), dann Phase 1 (lokale Gates inkl. Rust-Link-Fix
> V30-002). Commite nur Gate-grüne Checkpoint-Stände auf den Feature-Branch, pushe,
> beweise die Cloud-Gates (§8.2), messe Benchmarks und Screenshots frisch (V30-009…013),
> mache den finalen lokalen + Cloud-Lauf (§8.1/8.2, §15), öffne den PR, merge nur bei
> vollständig grüner PR-CI, verifiziere `main`-CI + Vercel danach und schließe mit dem
> Abschluss-Ledger (V30-019/020). Halts B-007/R-03/A1–A3 und jede Owner-Aktion aus §16/§17
> bleiben unverändert. SKIP ist niemals PASS. Keine Behauptung ohne Evidence-Zeile.

*Made with love by HCSMedia & timfromhcs.*
