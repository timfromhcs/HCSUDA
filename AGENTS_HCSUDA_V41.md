# HCSUDA — AGENTS V41: CUDA→Rust/CPU/Vulkan mit ZLUDA im Blick — besser durch Übersetzung+Parität statt Interception, Modell→Vulkan-Inventar, PTX-Korpus vertiefen

> **Owner-Auftrag:** Tiefer zu CUDA-Port nach Rust, CPU und Vulkan-Shaders; AI-Modelle zu
> Vulkan-Shadern konvertieren; was ZLUDA ist und wie HCSUDA es besser macht, aber kompatibel
> im Geist — nur tiefer. Alle Erlaubnisse (Admin via UAC bestätigt), 10 Runden Projekt +
> 10 Runden Web, dann neuer Plan ab hier bis ans Ende inklusive der alten Pläne, autonom abarbeiten.
> **Vorgänger:** V28–V40 (V40: GPU-Bridge-Diagnose, GUI-Matrix, Vercel-Parität, API-Sync).
> Veröffentlicht: **v17.0.1** (signiertes Installer-Asset, s. Phase 0).
> Halts unverändert: **B-007** (kein 9B-Full-Lauf), A2, A3. Admin-Aktionen nur via UAC mit Owner-Klick
> und dokumentiertem Rückweg; keine Treiber-Umbauten durch Agenten.
> *Made with love by HCSMedia & timfromhcs.*

## 0. ZLUDA — was es ist und unsere ehrliche Antwort darauf (Kern des Plans)

**ZLUDA (Recherche W1/W6):** eine Laufzeit-Übersetzungsschicht, die CUDA-Aufrufe in
fremden Anwendungen abfängt (API-Interception/DLL-Redirection) und PTX-Kernel zur
Laufzeit in AMDGPU-Code übersetzt. Stärken: unmodifizierte CUDA-Apps laufen auf AMD.
Schwächen: hohe Komplexität pro PTX-Version, fragile Interception, und NVIDIA hat
Übersetzungslayer für CUDA-Software vertraglich untersagt (EULA) — ZLUDA selbst war
zeitweise vom Netz genommen (W6). **HCSUDA macht es anders — und in den Punkten besser:**
1. **Keine Interception fremder Binaries.** Wir übersetzen *Quelltext/PTX, die wir besitzen
   oder für die wir eine Portierung angehen* (`hcsport --scan/--convert`, `hcsuda-ptx`),
   und kompilieren eigene Kernel aus HCSIR nach Vulkan-SPIR-V (`hcscc`). Kein Prozess-Hooking,
   keine DLL-Tricks, keine EULA-Kollision durch Binary-Redistribution.
2. **Vendor-neutral statt AMD-only.** Ziel ist Vulkan (P400 hier, AMD/Intel/NVIDIA überall)
   plus CPU-Oracle — nicht ein einzelner GPU-Hersteller-Pfad.
3. **Fail-closed statt „best effort“:** Unbekannte Opcodes/Architekturen werden abgelehnt
   (gemessen: Integer-PTX, sm_60) statt falsch übersetzt — ZLUDAs Angriffsfläche wird vermieden.
4. **Parität als Beweis, nicht als Hoffnung:** Jede übersetzte/kompilierte Operation wird
   gegen das CPU-Orakel mit Toleranz geprüft (Rust↔C++-Byteparität der PTX-Lowering,
   Vulkan-vs-CPU `verified:true`). Kompatibel im Geist (CUDA-Code wird ohne Rewrite nutzbar),
   überlegen in Prüfbarkeit und Rechtssicherheit.
Die ausführliche Gegenüberstellung steht in `docs/v41/ZLUDA_COMPARISON.md` (V41-001).

## 1. Recherche — 10 Projekt-Runden (2026-12-14)
- **P1 Kernel-Inventar:** `hcsbench --list-kernels` = **36 Built-in-Kernel**
  (Elementwise, Reduktionen, Scan, Matmul/GEMV, Dequant Q4_0/Q6_K/Q8_0/F16, Histogramm, Plasma).
- **P2 Shader-Basis:** 39 Dateien unter `shaders/hksl/` (`*.comp`), Coverage-Gate 39/39 grün;
  DLM-Kernel separat: `dlm_corrupt/denoise/masked_ce/sgd.comp`.
- **P3 `.cu`-Korpus:** genau **eine** Fixture (`tests/fixtures/cuda/vecadd.cu`);
  `hcsport --scan` meldet 13× `manual_port_required`, 1× `unsupported` (atomicAdd),
  0× `translated` im Scan-Modus — die ehrliche Ausgangslage für V41-003.
- **P4 IR:** `src/ir/hcsir.{h,cpp}` + Fixtures (vecadd, vecminmax, bitops);
  PTX-Importer (C++ `ptx_import.cpp` + Rust `hcsuda-ptx`) deckt add/sub/mul/div.approx/
  min/max/fma/mov ab (13 Tests), Integer bewusst fail-closed.
- **P5 DLM-Vulkan:** `hcsdlm` (Tools) + 4 DLM-Shader; CTest DLM-Lanes grün
  (CPU-only- und Release-Läufe).
- **P6 Rust-Crates:** 5 Crates (ir/ptx/trans/rt/dlm), keine externen Deps,
  FFI-Smoke echt auf Vulkan (Delay-Load-Fix), PTX-Parität C++↔Rust byte-identisch getestet.
- **P7 Inference-Pfade:** llama.cpp-Anbindung nur über externe Prozesse/Adapter
  (`inference_runtime`, HDD-Lazy-Buffer) — kein zweites Transformer-Runtime (Projekt-Regel).
- **P8 GGUF-Umgang:** `hcsgguf` Header-only-Inspektion (runnable:false ehrlich),
  Dequant-Kernel für Q4_0/Q6_K/Q8_0/F16 vorhanden → Modell→Vulkan-Abdeckung ist messbar.
- **P9 Casting:** `hcsport`/PTX-Corpus ist klein (1 `.cu`, 13 PTX-Tests) — die Vertiefung
  in V41-002/003 zielt auf mehr *gemessene* Abdeckung statt auf Behauptungen.
- **P10 Gates:** Shader-Coverage, C-ABI-Manifest, Rust-Parität, Vulkan-Validation
  existieren als CI-Jobs und sind der Regressionsschutz für jede Erweiterung.

## 2. Recherche — 10 Web-Runden (Browse/Chrome, 2026-12-14)
- **W1 ZLUDA-Architektur:** PTX-Translation-System + API-Interception als die zwei Säulen
  (DeepWiki-Seiten zu vosen/ZLUDA).
- **W2 ZLUDA-Historie/Recht:** NVIDIA untersagt Übersetzungslayer in der EULA; ZLUDA war
  zeitweise offline (TechPowerUp/Wccftech-Berichte) — Interception ist die rechtliche Bruchstelle.
- **W3 SYCL/chipStar:** LLVM-basierte CUDA/HIP→SPIR-V/OpenCL-Übersetzung als der
  *compiler*-basierte (nicht interzeptionelle) Gegenentwurf — stützt unseren Ansatz.
- **W4 SPIR-V-Toolchain:** LLVM-SPIR-V-Backend + Clang-HIP zeigen: Source→SPIR-V ist der
  portable Weg; PTX ist NVIDIAs IR inputseitig, Vulkan-SPIR-V ist das offene Zielformat.
- **W5 ggml-Vulkan:** ggmls Vulkan-Backend deckt Matmul/Dequant breit ab (DeepWiki-Übersicht);
  unsere Kernelliste (P1) ist die lokale Entsprechung für die eigenen Pfade.
- **W6 GPTQ/AWQ/GGUF-Vergleich:** Quantisierungsgüte ist formatabhängig; für Vulkan-Pfade
  ist GGUF (Q4_K_M u. a.) der gefahrene Weg (V35-Vergleichsstand bleibt gültig).
- **W7 Rust-GPU:** wgpu/WGSL + Burn/Candle zeigen Reife für Compute-Shader in Rust;
  unsere Rust-Linie bleibt bewusst schlank (FFI + PTX-Frontend statt neuem ML-Framework).
- **W8 Differential Testing:** CPU-Oracle + Fuzz-/Differenztests sind der etablierte
  Standard für Kernel-Parität (cuda-oxide/RESOLVE-Literatur) — deckt sich mit unserem Modell.
- **W9 PTX-ISA:** PTX 9.x ist groß; Subset-Übersetzung mit Fail-Closed ist der verteidigbare Umfang.
- **W10 Pascal-Stand:** CUDA 13 entfernt Offline-Compile < sm_75 — PTX-Übersetzung ist für
  Pascal-Karten der einzige zukunftsfeste Weg (wie in V35/V38 festgestellt).

## 3. Pakete V41-000 … 007
### Phase 0 — V39/V40-Abschluss (kein neues Feature vor grünem Ist)
- **V40-000 (Rest):** Android-APK 17.0.1 im AVD testen (Install, Start, `/shell df`-Smoke,
  Screenshot); Doku-PR für signierte v17.0.1-Hashes (`18814d56…` Installer,
  `fa6691b6…` Wheel) in `STATUS_CURRENT`/`RELEASE_NOTES`/`README` fortschreiben.
  *Verifier:* AVD-Screenshot + `DOC_CONSISTENCY_PASS` + Download-Re-Verifikation (bereits grün).

### Phase 1 — Verstehen & Vergleichen
- **V41-001 ZLUDA-Vergleich.** `docs/v41/ZLUDA_COMPARISON.md`: Architektur-Gegenüberstellung
  (Interception vs. Übersetzung, AMDGPU vs. Vulkan, Binary-Behavior vs. Fail-Closed-Subset,
  EULA-Risiko vs. Source-Portierung), mit Quellen (W1/W2/W3) und der ehrlichen Grenze:
  unmodifizierte Fremd-Binaries laufen bei uns **nicht** — das ist der Preis der Rechtssicherheit.

### Phase 2 — Modell → Vulkan-Shader (Inventar + Lücken)
- **V41-002 Modell→Vulkan-Matrix.** `docs/v41/MODEL_TO_VULKAN.md`: Für jeden GGUF-Tensortyp
  der konvertierten Modelle (F16/Q8_0/Q4_K_M-relevante Dequant+GEMV) den vorhandenen
  HCSUDA-Kernel benennen oder die Lücke explizit listen (z. B. Softmax/RMSNorm/RoPE-Attention
  haben heute **keinen** Built-in-Kernel — nur DLM- und Elementwise-Kernel). Gemessen per
  `hcsbench --list-kernels` (36) + Shader-Coverage (39/39).

### Phase 3 — CUDA-Port vertiefen
- **V41-003 hcsport→hcscc-Kette end-to-end.** `hcsport --convert tests/fixtures/cuda/vecadd.cu`
  ausführen, Ausgabe (HCSIR) mit `hcscc` kompilieren, Ergebnis + Grenzen (atomicAdd bleibt
  unsupported) in `docs/v41/HCSPORT_CHAIN.md` mit echten Logs festhalten.
- **V41-004 PTX-Korpus +1.** Einen weiteren unterstützten Opcode mit Test abdecken, falls
  die IR ihn hergibt (Bestand prüfen: add/sub/mul/div/min/max/fma/mov bereits getestet);
  sonst dokumentieren, warum nicht (IR-Lücke benennen statt forcieren). *Verifier:* `cargo test -p hcsuda-ptx`.

### Phase 4 — Verifikation & FTW (finish the work)
- **V41-005 Paritäts-Frischlauf.** Rust-FFI + PTX + hcsbench-Stichprobe + `hcsdlm`-Smoke
  kompakt in `docs/v41/PARITY_REFRESH.md` (Datum + Kommandos + Ergebnisse).
- **V41-006 Final-Gates + Merge.** Alle Gates (CTest klein+release, Rust, Repo-Skripte,
  WASM, APK falls berührt), PR nach `main`, volle Cloud-CI, Merge, `main`-Abgleich,
  Vercel-Live-Check (Paritäts-Sektion aus V40), deutscher Abschlussbericht.

## 4. Stop-Regeln
Wie gehabt. „Besser als ZLUDA“ wird nur in den belegbaren Dimensionen behauptet
(Prüfbarkeit, Fail-Closed, Vendor-Neutralität, Rechtssicherheit) — nicht bei
Binary-Kompatibilität, wo ZLUDA strukturell voraus ist.

*Made with love by HCSMedia & timfromhcs.*
