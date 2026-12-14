# HCSUDA — AGENTS V35: Vereinigter Gesamtplan (Stand 2026-12-14) — Train/Quantize/LoRA-Merge/GGUF-Converter, Backend/API/MCP, UI/UX, CUDA-Taktik auf Pascal, dann Merge + Release 17.0.0

> **Owner-Auftrag:** 2026-12-14 — im Web + nach eigenem Ermessen weitere Ausbau-Features
> suchen (Train, Quantize, LoRA-Merge, GGUF-Converter, Backend/API, MCP, UI/UX/Frontend,
> alles, was besser/einfacher macht; CUDA-Taktiken „wie ZLUDA, nur besser“), 5 Recherche-Runden,
> dann **ein neuer Plan, der alles vom alten und neuen Plan vereint**, dann autonom bis zum Ende abarbeiten.
> **Vorgänger (alle bleiben gültig, dieser Plan konsolidiert sie):**
> `AGENTS_HCSUDA_V28.md` (Basis), `AGENTS_HCSUDA_V30.md` (Gates/Loop/Hardware/Widersprüche),
> `AGENTS_HCSUDA_V33.md` (Noob-UX, Branding, Mobile-HF-Downloader, Release-Autorisierung),
> `AGENTS_HCSUDA_V34.md` (Codex-Look, Android-Browser, Eigen-Training, Docker, CUDA-RE, Parität).
> Bei Widerspruch gewinnt die strengere Regel. Halts: **B-007** (kein 9B-Full-Lauf),
> A1 Signing, A2 Clean-VM, A3 Physical QA, R-03 (`cudaLaunchKernel`) — alle unverändert.
> Release-Autorisierung 17.0.0 aus V33 gilt fort: Tag+Release erst nach grüner Merge-CI.
> *Made with love by HCSMedia & timfromhcs.*

---

## 1. Was dieser Plan vereint (Stand bei Erstellung, gemessen)

| Linie | Stand | Ledger |
|---|---|---|
| Published truth | v16.0.2 @ `73774cb` auf `main`; Branch `feat/v29-platform-lane` @ `3933d75` + uncommitted V30–V34-Arbeit | `docs/STATUS_CURRENT.md`, `docs/v30s/STATUS.md` |
| Lokale Gates | Repo-Contract-Gates grün; CTest cpu-only 22/22 + release 23/23 (je 3 SKIP); Rust inkl. Ubuntu-Link-Fix grün (mit/ohne Shim) | `docs/v30s/GATES.md` |
| Cloud-Ist | `main`-Run `48660157365` FAILURE (Rust-Ubuntu-Link, Windows-Rust cancelled); Vercel-Demo HTTP 200 | V30 §2.2 |
| Noob-UX/Branding (V33) | Studio Get-Started + Logo, Android Adaptive Icon + strings.xml + In-App-HF-Downloader (dQwen gepinnt), Installer-Dialog + Icon-Payload — gebaut, Browser-Einzelbeweis vorhanden | `docs/v30s/SCREENSHOTS.md`, V33 Pakete |
| Eigen-Training (V34) | 240 Iterationen: Held-out-NLL 3,462565 → **1,523570** (schlägt V32-Baseline 2,956753), Adapter SHA `2769d55f…` in `artifacts/v34/` | `docs/v34/TRAINING_RESULT.md` |
| Docker/CUDA (V34) | Docker-CPU läuft; GPU-Passthrough `nvml error` (Blocker); CUDA-RE-Probe: P4 cc6.1, Matmul-Diff 3,81e-05, kein Toolkit/nvcc auf dem Host | `docs/v34/CUDA_RE_PROBE.md` |
| Unified Parität (V34) | C++-CPU = Vulkan P400 = Rust-FFI = C-ABI auf gemessenen Kernen belegt | `docs/v34/PARITY.md` |
| Offen bei Erstellung | APK-Rebuild mit Browser-Tool, AVD-Beweis (Emulator bootet), finale Screenshots, Push→CI→PR→Merge, LoRA-Merge/Converter (dieser Plan), Release 17.0.0 | Phase 0 + §3 |

---

## 2. Recherche — 5 Runden (Browse/Chrome, 2026-12-14)

### Runde 1 — ZLUDA-Prinzipien (Clean-Room-Grenzen)
Suchbegriff: „ZLUDA architecture how it works PTX translation CUDA on ROCm AMD 2026“.
Befund: ZLUDA fängt CUDA-Calls in der Anwendung ab und übersetzt PTX→ROCm zur Laufzeit
(System-Architecture-Dokus). **V35-Taktik („wie ZLUDA, nur besser“ — ohne Kopie):**
Wir bauen **keine** Binary-Interception und keine DLL-Hijacks (verboten: System-DLL-Regel).
Besser im Sinne der Projekt-Regeln heißt: (a) Source→PTX→HCSIR-Übersetzung mit
CPU-Oracle-Parität je Operator, (b) fail-closed statt silent wrong answers,
(c) Abdeckung wird gemessen (Korpus-Quote, V35-004), (d) läuft auf der vorhandenen
Hardware (P400-Vulkan + P4-Torch) statt nur auf AMD/ROCm. ZLUDAs Stärke (unmodifizierte
Apps) wird ehrlich als Nicht-Ziel geführt.

### Runde 2 — GGUF-Converter (llama.cpp, gepinnt)
Suchbegriff: „llama.cpp convert_hf_to_gguf Qwen3.5 safetensors GGUF quantization Q4_K_M 2026“.
Befund: Offizieller Weg `convert_hf_to_gguf.py` (liest config+tokenizer aus dem
Merged-Verzeichnis) → F16/BF16-GGUF, danach `llama-quantize` → Q8_0/Q4_K_M.
Repo-Pin existiert bereits (AGENTS §1: `ggml-org/llama.cpp` b13099 @ `6668410446…`, MIT).
Converter braucht `transformers/tokenizers/sentencepiece/numpy` in der Python-Umgebung.
**Konsequenz:** V35-002 als begrenzter Versuch mit Memory-Plan (0,8B CPU-Konvertierung),
Verifikation über unser eigenes `hcsgguf` (Header/Tensoren) — kein Behauptungs-Review.

### Runde 3 — LoRA-Merge + Quantisierungsgüte
Suchbegriff: „LoRA merge GGUF quantize AWQ GPTQ benchmark quality loss 2026“.
Befund: GGUF ist der CPU/Vulkan-Pfad (llama.cpp); AWQ/GPTQ zielen auf GPU-Server (vLLM).
Merge muss **vor** der Quantisierung passieren (erst fusionieren, dann quantisieren).
Ist-Zustand: `scripts/hcs_lora_merge.py` zeigt auf tote Pfade
(`D:\AI\work\qvac-fabric\convert_hf_to_gguf.py`, `D:\AI\bin\llama-prism-vulkan\llama-quantize.exe`
— beide gemessen **nicht vorhanden**) → V35-001 macht die Pfade konfigurierbar + fail-closed,
oder der Konverter-Pfad aus V35-002 ersetzt sie.

### Runde 4 — MCP-Spezifikation 2026
Suchbegriff: „Model Context Protocol MCP specification 2026 tools/resources/prompts“.
Befund: Spec **2026-07-28** (stateless core, Multi-Round-Trip) ist erschienen; unser
Studio sendet bereits `MCP-Protocol-Version: 2026-07-28`. Server hat 12 echte Tools
(`tools/list`+`tools/call`, `src/api/mcp/mcp_server.cpp`). **Konsequenz V35-005:**
Nur ein additiver, read-only Zuwachs wird geprüft (HF-Search als MCP-Tool über den
bestehenden REST-HF-Helfer, falls ohne Transport-Umbau möglich); WOW-Faktoren ohne
Verifier (z. B. neuer Transport) bleiben draußen.

### Runde 5 — CUDA/Pascal-Zukunft (warum PTX-Translation die Taktik ist)
Suchbegriff: „CUDA 13 Pascal sm_61 deprecated support dropped 2026“.
Befund: **CUDA 13.0 entfernt das Offline-Kompilieren für Architekturen vor `sm_75`**
(NVIDIA-Developer-Blog); Pascal-Consumer-Karten verlieren neue Toolkit-Unterstützung.
Auf dieser Maschine: Treiber 582.78 (CUDA 13.0) + torch 2.7.1+cu126 läuft auf der P4,
aber ein CUDA-13-`nvcc` könnte `sm_61` gar nicht mehr kompilieren — und ist ohnehin
nicht installiert. **Konsequenz:** Der dauerhafte Weg auf diesem Setup ist
PTX (aus vorhandenen Quellen/Binaries) → HCSIR → Vulkan/CPU mit Parität — exakt unsere
`hcsport`/`hcsuda-ptx`-Linie. V35-004 misst ihre Abdeckung ehrlich.

---

## 3. Arbeitspakete (Ausführungsreihenfolge; je Paket: Verifier → Fix → Beweis)

### Phase 0 — V30/V33/V34-Abschluss (kein neues Feature vor grünem Ist)
- **V35-000 Rebuilds + AVD-Beweis.** APK mit Browser-Tool bauen; Emulator `hcsuda_v26`
  headless, APK installieren, App startet, Modelle-Dialog sichtbar (Screenshot),
  Shell-Option-C (`echo`/`pwd`) Exit 0, Web-Opt-in-Smoke (oder ehrliches SKIP).
  *Verifier:* `adb`+`screencap`-Artefakte unter `docs/screenshots/v30s/`, Log-Zeilen im Ledger.
- **V35-000b Studio-Finalscreenshots.** Nach Rebuild: Get-Started (geprüfter Zustand),
  Model-Hub mit dQwen-Direktdownload-Confirm (Dialog sichtbar, **nicht** bestätigt),
  MCP-live-Tabelle, Mobile-Viewport. SHA-Index fortschreiben.
- **V35-000c Branch-Push + Cloud-Beweis.** Checkpoint-Commit(s) nur bei grüner lokaler
  Matrix; `git push origin feat/v29-platform-lane`; Actions-Lauf abwarten (Pflicht-Jobs
  inkl. Rust-Ubuntu `success`, Windows-Rust nicht `cancelled`). Rote Jobs → Phase-0-Schleife (≤3).

### Phase 1 — Train → Merge → Convert → Quantize (die neue Feature-Linie)
- **V35-001 LoRA-Merge-Pfade reparieren.** `scripts/hcs_lora_merge.py`: tote `D:\AI\…`-Pfade
  durch Env-Auflösung (`HCSUDA_LLAMA_CPP_DIR` für `convert_hf_to_gguf.py`,
  `HCSUDA_LLAMA_QUANTIZE` für das Binary) mit fail-closed Fehlermeldung ersetzen;
  Default-Pfad = gepinntes llama.cpp-Verzeichnis aus V35-002, sonst strukturierter Fehler,
  niemals stiller Erfolg. *Verifier:* `--help`/Missing-Tool-Lauf liefert klaren Fehler-JSON-Text;
  kein Pfad `D:\AI\` mehr im Skript (grep-Beweis).
- **V35-002 GGUF-Converter-Versuch (begrenzt, Memory-Plan vor Start).** llama.cpp exakt bei
  Pin `6668410446f992b372f645730ba25ec98c2439ea` (b13099, MIT) in `external/` klonen
  (gitignored? — falls nicht gitignored: nur Submodule-Verweis/Blocker-Eintrag statt Vendor-Kopie;
  Lizenz+NOTICE+SBOM-Zeile sind Pflicht), Deps in `.venv-cuda-pascal` ergänzen
  (`transformers`, `tokenizers`, `sentencepiece`, `numpy` — Versionen im Ledger),
  `convert_hf_to_gguf.py` auf `models/dQwen3.5-0.8B-Base/model.safetensors` (F16) laufen lassen.
  Memory-Plan: Input 1,5 GB, F16-Output ~1,6 GB, freies RAM ≥ 8 GB vor Start gefordert;
  Abbruch bei Unterschreitung. *Verifier:* Ausgabedatei + `hcsgguf`-Inspektion (Magic, Version,
  Tensor-Count > 0) + SHA-256 im Ledger. Scheitern (Deps/Architektur `qwen3_5` sei im Converter
  des Pins nicht unterstützt) = Blocker mit Log-Auszug — kein Fake-GGUF.
- **V35-003 Quantisierung + Größenvergleich.** Falls `llama-quantize` aus demselben Pin
  gebaut ist (CPU-only, begrenzt): Q8_0 erzeugen, Größen + `hcsgguf`-Verify aller Stufen
  tabellieren; Laufzeit-Behauptung nur, wenn ein echter Inference-Lauf gemessen wird
  (sonst explizit „nur Paket-Eigenschaften gemessen“). *Verifier:* `docs/v35/GGUF_PIPELINE.md`.

### Phase 2 — CUDA-Taktik (ZLUDA-Richtung, clean-room)
- **V35-004 PTX-Abdeckungs-Korpus.** Bestehende Korpus-/Testbasis (`crates/hcsuda-ptx/tests/parity.rs`,
  `hcsport --scan`) um `sm_61`-Pascal-Snippets ergänzen (handgeschriebene PTX-Stichproben:
  add/mul/fma/ld/st/branch), Übersetzungs-Quote + Fail-Closed-Verhalten messen und als
  Tabelle führen. *Verifier:* `cargo test -p hcsuda-ptx` grün + `docs/v35/PTX_COVERAGE.md`
  mit n übersetzt / n fail-closed / n falsch (muss 0 sein).
- **V35-005 MCP/API-Add-on (nur additiv).** Prüfen, ob `hcsuda_hf_search` als read-only
  MCP-Tool ohne Transport-Umbau über den vorhandenen C++-HF-Pfad geht; falls ja: Tool mit
  Consent-freier Nur-Lese-Semantik + Studio-Live-Beweis (`tools/list` zeigt 13 Tools).
  Falls nein: Blocker-Eintrag mit Begründung (kein Umbau in V35). OpenAPI bleibt unverändert
  (47 Pfade), falls kein neuer REST-Pfad entsteht.

### Phase 3 — UI/UX-Feinschliff (nur mit Beweisnutzen)
- **V35-006** Keine neuen Panels. Nur: Get-Started-Text auf den realen Stand bringen
  (falls V35-002 ein GGUF erzeugt hat: Karte „dQwen GGUF (lokal konvertiert)“ statt
  Safetensors-Direktdownload, mit SHA aus V35-002 — sonst bleibt der V34-Fix bestehen).

### Phase 4 — Final-Gates, Merge, Release (wie V34 §3 Phase 6, jetzt endgültig)
- **V35-007 Finaler lokaler Lauf** (alle Gates aus V30 §8.1 + V33/V34/V35-Validatoren auf
  dem finalen Tree), frische Benchmarks falls Kernel-Flächen berührt, finale Screenshots,
  README-Endrewrite (17.0.0, V35-Abschnitt, Anti-Veraltungs-Gate `README_TRUTH_PASS`).
- **V35-008 PR + Merge** gegen `main` (volle CI grün, kein `cancelled`).
- **V35-009 Release 17.0.0**: Tag auf `main`, Release-Workflow/Assets,
  SHA256SUMS-Download-Verifikation, Vercel-HTTP-200, `STATUS_CURRENT.md` + Ledgers
  fortschreiben (Folge-PR), deutscher Abschlussbericht.

---

## 4. Stop-Regeln & Evidence
Je Paket ≤3 Reparaturversuche, dann Blocker-Record (V30 §1.2 + Erweiterung V34 §5).
Jede Behauptung mit Kommando/Datum/Exit/Hash im Ledger (`docs/v35/EVIDENCE_INDEX.md`).
SKIP ist niemals PASS. Keine Gewichte in Git (`artifacts/`, `models/`, `external/`-Vendor
sind zu gitignoren oder als Pin-Referenz zu führen — nie als kopierte Quellbäume ohne
Lizenzakte). B-007 bleibt: kein 9B-Lauf, auch nicht „nur zum Konvertieren“.

*Made with love by HCSMedia & timfromhcs.*
