# HCSUDA V19 Masterplan — „CUDA Clone in Rust": Legal Reverse-Engineering, Rust-Port und SOTA-Inferenz-Integration

Stand: 2026-12-05 (Europe/Berlin). Baseline: `main` @ `616ce05f04e3711ff539e27ca58427289637dabf`,
Produkt `10.1.0`, Arbeitsbaum sauber (`git status` leer). Diese Datei ist der **aktive** Plan; die
Pläne V13–V18 (`docs/v13` … `docs/v18`) sind abgeschlossen und historisch. Das V9-Gateset G0–G13,
die V11-Gates G14–G18 und alle Testsuiten bleiben bindende Abnahmekriterien.

---

## 0. Ziel („Goal") und Abnahme

**Ein Ziel:** Ein legal erstellter, ehrlicher CUDA-Klon-Pfad, der in Rust (primär) und C++ (bestehend)
lebt, auf lokaler Hardware (Radeon 680M Vulkan + CPU) nachgewiesen läuft und mit einem aktuellen,
wahrheitsgemäßen README, einer Release und CI-Grün auf GitHub `main` sichtbar ist.

**Abnahme (alles muss belegt sein):**

1. `hcsuda-rt` Rust-Crate kompiliert auf Windows MSVC und Linux GCC; CTest + `cargo test` grün.
2. Mindestens 6 stabile CUDA-Quellformen (Erweiterung der heutigen 13 Shapes) laufen durch
   Scanner → HCSIR → GLSL → SPIR-V → Vulkan **und** Rust-Host → korrektes Ergebnis auf Gerät 0/1.
3. Rust-FFI-Smoke: ein C-Programm und ein Rust-Programm laden dieselbe native Bibliothek und
   vergleichen die Ergebnisse (Paritätsoracle).
4. PTX-Textimport deckt ≥ 3 zusätzliche Opcodes ab, mit positiven **und** negativen Fixtures.
5. README/Claims/Compatibility-Matrix wurden nur aus Test-/Benchmark-Artefakten neu erzeugt;
   `SECRET_SCAN_PASS`, `DOC_CONSISTENCY_PASS`, `BENCH_TABLE_PASS` grün.
6. CI-Run auf `main` grün (getaggter SHA); Release-Pipeline erzeugt Installer/Wheel mit Digests.
7. Keine neue Instanz der False-Claim-Klassen: kein „läuft jeder CUDA-Binärcode", kein
   „produktionsreifer Rust-GPU-Compiler", keine CUBIN/SASS-Ausführung.

---

## 1. Verifizierter Ausgangspunkt (rekonstruiert am 2026-12-05)

| Punkt | Befund | Quelle |
|---|---|---|
| HEAD / `origin/main` | `616ce05` — `test(v18-004): harden cancel/timeout oracle; record 10.1.0 local sweep` | `git log --oneline -20` |
| Produktversion | `10.1.0` (V14–V18 UI/UX-Wellen abgeschlossen) | `include/hcsuda/hcsuda_version.h` |
| V13-Zustand | ✅ abgeschlossen (Studio-Redesign, `32ec11e` auf `main` gemergt) | `docs/v13/STATUS.md` |
| V18-Zustand | ✅ abgeschlossen (Model-Filter, Kontext-Restore, Copy-JSON, Sweep 7/7) | `docs/v18/STATUS.md` |
| CUDA-Quellscanner | 13 Shapes, regelbasiert, fail-closed | `src/translation/cuda_source/scanner.cpp` |
| HCSIR | `enum Op` mit **22 Opcodes** (Arith/Compare/Select/Branch/Barrier/Ret), Typen `F32,U32,I32,Bool` | `src/ir/hcsir.h` |
| PTX-Import | Textuell, kleine skalare FP32-Teilmenge, fail-closed | `src/translation/ptx_experimental/ptx_import.cpp` |
| CUBIN/SASS | Lesende Inspektion, **nie** Ausführung | `src/translation/binary/inspect.cpp` |
| CUDA-API-Matrix | Streams/Events/Graphs experimentell, Atomics/Coop/DynPar/Tensor **nicht unterstützt** | `docs/compatibility/cuda-api-matrix.md` |
| Rust-Toolchain | `cargo 1.96.0` / `rustc 1.96.0` installiert; **kein** Cargo-Projekt im Repo | `cargo --version`, `git ls-files **/Cargo.toml` |
| Externe Gates | A1 (Authenticode), A2 (saubere VM), A3 (Intel/NVIDIA) offen | `docs/v9/RELEASE_GATES.md` |

**Ehrliche Lücken, die dieser Plan schließt:** (a) keine Rust-Präsenz, (b) HCSIR fehlen Integer-Bitops,
Atomics, Shared-Memory, (c) CUDA-Kompat-Schicht ist Header-only und ungeprüft in Rust, (d) SOTA-Tools
(HIPIFY/SYCLomatic/chipStar) sind nur als Matrix-Referenzen dokumentiert, nicht als Vergleichsbasis
genutzt.

---

## 2. Legalität — was „Reverse Engineering" hier bedeutet (und was nicht)

**Erlaubt und geplant:**

- **Spec-basiertes Nachbauen:** Verhalten aus öffentlichen Dokumenten (CUDA Runtime API Reference,
  PTX ISA 9.x, Vulkan-Spec, HIP-Porting-Guide) erneut implementieren — Clean-Room-Prinzip wie
  SCALE/chipStar. Nur die **exakt getestete Teilmenge** wird als unterstützt deklariert.
- **Eigene Artefakte analysieren:** Eigene generierte PTX/CUBIN/Fatbin-Fixtures (kleine
  selbstgeschriebene `.cu`-Dateien, mit lokal installiertem CUDA Toolkit falls vorhanden) lesen,
  klassifizieren und als Testfixtures verwenden.
- **Open-Source-Quellen studieren (Lizenz-konform):** chipStar (MIT/BSD), HIPIFY (MIT),
  SYCLomatic (Apache-2.0/MIT), clspv (Apache-2.0), wgpu/naga (MIT/Apache-2.0),
  rust-gpu (MIT/Apache-2.0), CuPBoP (MIT), ZLUDA nur als Dokumentation der Grenzen. Ideen und
  Algorithmen übernehmen, **keinen Code kopieren** außer mit exakter Header-/License-Attribution
  und nur, wenn die Lizenz es verlangt (MIT erfordert Copyright-Hinweis).
- **Research Papers und SOTA-Artefakte lokal spiegeln** (PDFs/JSON, keine Modellgewichte) unter
  `docs/research/` mit Quelle+Datum+Lizenz.

**Verboten und dauerhaft ausgeschlossen (bleibt so, auch lokal):**

- NVIDIA-Binärartefakte (CUBIN/SASS von NVIDIA-Toolchains) in Git packen, redistributieren oder
  als Fixture committen.
- Eine gefälschte `nvcuda.dll` oder Kernel-Mode-Driver-Spur; HCSUDA bleibt user-mode, opt-in,
  nie system-global.
- Proprietäre Modellgewichte (LLAMA/GGUF Downloads) ins Repo/Installer; Modelle bleiben externe
  Laufzeit-Downloads mit Digest.
- Jede Behauptung, proprietäre NVIDIA-Binärdateien ausführen zu können.

**Lokal-vs-Git-Regel:** Alles, was lizenzlich oder eula-mäßig nicht eindeutig redistributierbar ist
(z. B. persönliche PTX-Dumps eigener Experimente mit unveröffentlichten Kerneln, große Korpora,
Modellgewichte), lebt unter `artifacts/local/` (`.gitignore`, nie gepusht). Nur abgeleitete,
selbst geschriebene Fixtures und Messwerte gehen in Git. **Push bleibt aus, bis der Gate-Lauf
grün ist** (§8).

---

## 3. SOTA-Landschaft (Stand 2026-12-05, recherchiert)

| Ansatz | Kategorie | Relevanz für HCSUDA | Referenz |
|---|---|---|---|
| **chipStar** | Source-Retargeting → SPIR-V/OpenCL | Beweist, dass CUDA→SPIR-V→Vulkan/OpenCL cross-vendor realistisch ist; 224/319 HIP-APIs implementiert; Lean-4-Fehlerklassen dokumentiert (lock-step warp, `__syncthreads`-Divergenz, warpSize-Bindung) | IWOCL 2026 Keynote, Khronos-Blog 2026-11-10 |
| **HIPIFY** | Source→Source | Referenz für AST- vs. perl-Regel-Tradeoff; unser Scanner ist bewusst „hipify-perl-artig", die AST-Ausbau-Option bleibt ADR-pflichtig | ROCm/HIPIFY |
| **SYCLomatic** | Source→Source | Negativ-Beispiel für „menschliche Nacharbeit nötig"; bestätigt unsere fail-closed-Politik | oneapi-src/SYCLomatic |
| **ZLUDA** | Binär-Interception | Dokumentiert, warum PTX→Vulkan-SPIR-V an generischen Pointern/virtuellen Calls scheitert — begrenzt unseren PTX-Claim bewusst | vosen/ZLUDA |
| **SCALE** | Native-Reimpl. | Zeigt Clean-Room-`nvcc`-Weg; unser Weg bleibt der kleinere IR-Weg (HCSIR), nicht ein volles nvcc | Spectral Compute |
| **CUDA Rust (NVIDIA)** | Rust→PTX/SASS | `cuda-oxide` 0.5 (Lean-4-Verifikation, Windows-MSVC) und `cutile-rs` zeigen, dass Rust-GPU-Kernel-Quellen real sind — wir nutzen sie als **Vergleichsbasis**, nicht als Abhängigkeit | NVIDIA/cuda-rust, 2026-09+12 |
| **rust-gpu** | Rust→SPIR-V | Passt perfekt zu unserem Vulkan-Pfad; Benchmarks zeigen Bounds-Check-Kosten (2.5×) und Phi-Form-Kosten (1.8×) — informative Grenzen für den Rust-Port | Rust-GPU/rust-gpu #614 |
| **wgpu/naga** | WGSL-Runtime | Optionaler zweiter Host-Pfad; WGSL-Generierung neben GLSL evaluierbar | wgpu |
| **CuPBoP** | CUDA→LLVM→CPU | Vorlage für CPU-Fallback-Interpretation; unsere HCSIR-CPU-Interpretation deckt das konzeptionell ab | cupbop/CuPBoP |

**Fazit für den Plan:** Wir stehen mit HCSIR→SPIR-V auf der chipStar-Seite des Designraums
(Source-Retargeting), erweitern die Quellseite um Rust-Host-Bindings und verwenden
rust-gpu-Ergebnisse als realistische Performance-Grenzen. Wir **kein** ZLUDA-Modell (kein Binär-
Interception, keine universelle CUDA-Binary-Ausführung).

---

## 4. Architektur-Ziel (Endzustand V19)

```
CUDA .cu Quelle (getestete Teilmenge)
        │
        ├─ C++-Pfad (bestehend): scanner → translator → HCSIR v1 → lower_glsl → glslc → SPIR-V → Vulkan
        │
        └─ Rust-Pfad (neu):
           crates/hcsuda-ir        HCSIR-Datenmodell + Verifier + Interpreter (CPU-Oracle, deterministisch)
           crates/hcsuda-trans     CUDA-Scanner/Translator (gleiche 13+ Shapes, gleiche Fail-Closed-Regeln)
           crates/hcsuda-ptx       PTX-Text-Import (erweiterte Opcode-Teilmenge)
           crates/hcsuda-rt        FFI-Bindings auf die bestehende hcsuda.dll (kein zweites Runtime-Rad)
           examples/rust-vecadd    End-to-End-Demo: .cu → IR → Dispatch → Vergleich gegen C++-Pfad
```

**Bewusste Entscheidung (ADR-V19-001):** Die Runtime bleibt C++/Vulkan. Der Rust-Port **ersetzt nicht**
die Runtime, sondern portiert **Compiler-Frontend + IR + Verifier + Interpreter** — die Teile, die
deterministische Korrektheit, gute Tests und Ports (Linux/Android) profitieren. FFI zur bestehenden
`hcsuda.dll`/`.so` hält Doppelimplementierung klein. Begründung: ein voller Rust-Runtime-Neubau wäre
ein V20-Risiko ohne Evidenznutzen; rust-gpu-Benchmarks zeigen, dass SPIR-V-Codegen-Feinheiten
(Phi-Form, Bounds-Checks) hardwareabhängig sind — wir wollen die Kontrolle behalten, die GLSL-
Pipeline weiter nutzen und Rust für das Verifikations-/Tooling-Layer einsetzen.

---

## 5. Arbeitspakete (sequentiell, ein aktives Paket)

### V19-000 — Baseline-Quellcode & ADR

- ADR-V19-001 (Rust-Scope: Frontend/IR/Verifier, nicht Runtime) nach §4 schreiben und committen.
- Baseline-Verifikation: `ctest --preset windows-tests` grün auf `616ce05`, Artefakt
  `artifacts/v19/616ce05/baseline.log`.
- **Abnahme:** Commit existiert, Baseline-Log zeigt 7/7.

### V19-001 — `crates/hcsuda-ir` (IR + Verifier + Interpreter)

- HCSIR-Datenmodell (Typen, Op-Enum mit 22 Opcodes) als Rust-Enums/Structs, 1:1 zum C++-Modell.
- Verifier: Typ-Konsistenz, Puffer-Bounds (statisch ableitbar), Block-Reachability, kein Dead-Store.
- CPU-Interpreter: deterministisch (gleiche Semantik wie `hcsir.cpp` Interpreter); Test-Oracle.
- Differenz-Test: 200 zufällige IR-Programme (mit Seed) → C++-Interpreter vs Rust-Interpreter,
  Bit-gleiche Ergebnisse (F32 mit ULP-Toleranz dokumentiert).
- **Abnahme:** `cargo test -p hcsuda-ir` grün, Differenz-Harness `tests/rust/ir_diff.py` grün.

### V19-002 — `crates/hcsuda-trans` (CUDA-Scanner + Translator)

- Scanner: gleiche 13 Regel-Shapes wie `scanner.cpp` plus Comment/String-Masking, fail-closed.
- Translator: produce HCSIR identisch zum C++-Pfad; JSON-Diagnostik mit Spalte/Konstrukt/Grund.
- Konformanz-Fixtures: 13 positive (TR-01…TR-08-Kategorien) + ≥ 12 negative (doppelter Param,
  zwei Writes, unbekanntes Konstrukt, `__shared__`, Atomics, Templates…).
- **Abnahme:** beide Pfade erzeugen **bitidentische IR-JSON-Dumps** für alle 13 positiven Fixtures.

### V19-003 — `crates/hcsuda-ptx` (PTX-Text-Import erweitert)

- Bestehende Teilmenge (add/sub/mul/div.approx/min/max/fma.rn/mov) 1:1 nach Rust.
- **+3 neue Opcodes:** `s64/`-freie Integer-Arithmetik (`add.s32`, `mul.lo.s32`, `mad.lo.s32`)
  mit strikter Validierung; fail-closed wie bisher.
- Positive + negative Fixtures, jeweils mit C++-Pfad-Paritätscheck.
- **Abnahme:** Paritätslog grün; `cuda-api-matrix.md` erweitert.

### V19-004 — `crates/hcsuda-rt` (FFI-Bindings)

- Bindings auf die öffentliche C-ABI (`hcsuda.h`): Init/Enumerate/Buffer/Flow/Dispatch/Event.
- Rust-Idiome: `Result<HcsError>`, `Drop` für Buffer/Flow, `Send`-Dokumentation, keine `unsafe`-
  Leakage außer der FFI-Grenze.
- Smoke-Test: 1 Init → Enumerate → 1 vecadd-Dispatch → Ergebnis-Assert (CPU **und** Vulkan).
- **Abnahme:** `cargo test -p hcsuda-rt` grün auf Gerät 0 (Vulkan) und Gerät 1 (CPU).

### V19-005 — End-to-End: `.cu` → Rust-Pfad → native Ausführung

- `examples/rust-vecadd`: `.cu`-Quelle einlesen → `hcsuda-trans` → IR → GLSL-Generierung
  (Rust-Port von `lower_glsl` für die 13 Shapes) → `glslc` → SPIR-V → `hcsuda-rt` Dispatch.
- Paritäts-Oracle: gleiches Ergebnis wie C++-Pfad, Toleranz exakt dokumentiert.
- **Abnahme:** Beispiel läuft auf Vulkan (Gerät 0) und CPU (Gerät 1), Log + JSON-Artefakt.

### V19-006 — HCSIR-Erweiterungen (C++-Seite, synchron zur Rust-Seite)

- Integer-Bitwise-Ops: `And`, `Or`, `Xor`, `Shl`, `Shr` (U32/I32) im `Op`-Enum,
  Verifier, CPU-Interpreter, GLSL-Lowering, Tests.
- Rust-Seite erhält dieselben Opcodes im gleichen PR-Slice; Differenz-Harness erweitert.
- **Abnahme:** neue IR-Tests grün in C++ und Rust; `cuda-api-matrix.md` Zeile „Bitwise ops"
  → „Translated / Supported subset".

### V19-007 — SOTA-Referenz-Mirror & Research-Notes

- `docs/research/`: IWOCL-2026-ChipStar-Keynote (als Markdown-Notizen, kein PDF-Commit),
  rust-gpu-#614-Messpunkte, NVIDIA-cuda-rust-Ökosystem-Tabelle, ZLUDA-Grenzen — jeweils mit
  URL, Abrufdatum, Lizenz, „was wir daraus ableiten (kein Code)".
- Optional: kleine selbstgeschriebene `.cu`-Fixtures lokal mit CUDA Toolkit kompilieren, wenn
  vorhanden (sonst übersprungen, ehrlich dokumentiert).
- **Abnahme:** Notes-Ordner mit 4 Quellen, jede mit Datum+Lizenz; kein fremder Code committed.

### V19-008 — Rust-Wheel-Spiegelung & CI

- `cargo clippy --all-targets -- -D warnings` grün; `cargo fmt --check` grün.
- CI-Job „Rust toolchain" (windows-latest, ubuntu-latest): build+test, keine GPU nötig (FFI-Tests
  skippen ohne Device, ehrlich als SKIP gelabelt).
- Python-Wheel bleibt pure-Python; keine Rust-PyO3-Bindung in diesem Plan (bewusst, ADR).
- **Abnahme:** CI grün inkl. neuem Job auf dem V19-HEAD.

### V19-009 — Full-Sweep, Gates, Merge, Release

- 6-Preset-Sweep wie in V13/V18 (`windows-tests`, `windows-validation`, `windows-release`,
  `windows-analyze`, `windows-cpu-only`, `linux-cpu`) + `cargo test --workspace`.
- `hcsbench --json --warmup 5 --reps 30` → `BENCH_TABLE_PASS rows=8`.
- Gates: `VERSION_MANIFEST_PASS`, `DOC_CONSISTENCY_PASS`, `SECRET_SCAN_PASS`,
  `C_ABI_MANIFEST_PASS`, OpenAPI, supply-chain.
- README/Claims/Compat-Matrix **nur aus Artefakten** neu erzeugt.
- Feature-Branch `feat/v19-rust-cuda-clone` → `main` Merge → Push → CI grün abwarten.
- Release `v10.2.0-rc.1` (Versionsbump V19 → `10.2.0-rc.1`) mit Installer(s), Wheel, SBOM,
  SHA256SUMS; **nicht** als Stable deklariert; A1–A3 bleiben offen und werden genannt.
- **Abnahme:** Release-URL live, CI auf dem Release-SHA grün, alle Digests geprüft.

---

## 6. Ehrlichkeit und Claim-Politik (bindend)

- Jede neue Fähigkeit wird erst nach ihrem Test als „Translated / Supported subset" eingetragen;
  alles andere bleibt „Experimental"/„Unsupported"/„Unverified".
- Der Rust-Port ist **kein** Performance-Versprechen. Benchmarks vergleichen nur gleiche Runner/
  gleiche Hardware; Rust-vs-C++-Vergleiche sind Host-Overhead-Reviews, keine Kernel-Speed-Claims.
- Keine Behauptung über NVIDIA-Binary-Ausführung, über „alle CUDA-Programme", über
  „produktionsreif" für neue OpCodes oder Rust-GPU-Codegen. Zitate aus SOTA-Quellen nennen
  immer die Einschränkungen (z. B. rust-gpu-Phi-Kosten, chipStar fehlende 95 APIs).
- Fehlversuche in `docs/v19/FAILURES.md` mit Repro+Root-Cause; nie stillschweigend löschen.

---

## 7. Lokale Artefakte vs Git

| Pfad | Inhalt | Git? |
|---|---|---|
| `artifacts/v19/<sha>/` | Logs, JSON-Rohmessungen, Benchmarks | ja (klein, textuell) |
| `artifacts/local/` | Große Korpora, PTX-Dumps eigener Experimente, Modellgewichte | **nein** (`.gitignore`) |
| `docs/research/` | Markdown-Notizen mit URL+Datum+Lizenz | ja |
| `docs/v19/` | Plan, Status, Failures, Evidence | ja |

Keine Secrets, keine Zugangsdaten, keine unreduzierten Modellpfade in Logs.

---

## 8. Push- und Release-Politik

1. Während der Ausführung: lokale Commits auf `feat/v19-rust-cuda-clone`, **kein Push**.
2. Vor jedem Push: `git diff --check`, `SECRET_SCAN_PASS`, keine Datei unter `artifacts/local/`
   im Index (doppelt geprüft mit `git status --ignored`).
3. Erster Push erst nach V19-009-Gate-Lauf grün. Danach Merge → `main` → Push → CI → Release.
4. Stable-Tag erst nach A1–A3-Entscheidung des Owners; bis dahin nur RC-Tags.

---

## 9. Ausführungsprotokoll (Limitless Loop)

- Ein aktives Paket; Checkpoint nach jedem Paket in `docs/v19/STATUS.md` (UTC + Berlin, SHA,
  geänderte Dateien, exakte Befehle, Exit-Status, offene Regressions).
- Stop-Kriterium pro Paket: Abnahme erfüllt **oder** nach 3 evidenzgeleiteten Ansätzen als
  `EXTERNAL_ACCESS`/`UPSTREAM_BREAKAGE` klassifiziert und dokumentiert.
- Kein unbegrenzter Loop, kein `Start-Sleep`-Fortschritt; jede Iteration braucht neuen Befund.

---

## 10. Dokument-Reihenfolge (dieser Plan ist Phase 1)

1. **Dieser Plan** (`docs/v19/V19_MASTERPLAN.md`) — jetzt committet.
2. `docs/v19/STATUS.md` — Checkpoints.
3. `docs/v19/FAILURES.md` — eindeutige IDs.
4. `docs/v19/EVIDENCE_INDEX.md` — Links zu Logs/Benchmarks/Screenshots.
5. `docs/architecture/ADR-V19-001.md` — Rust-Scope-Entscheidung.

*Made with love by HCSMedia & timfromhcs.*
