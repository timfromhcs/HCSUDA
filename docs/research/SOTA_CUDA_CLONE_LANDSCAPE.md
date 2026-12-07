# SOTA-Referenz-Notizen: CUDA-Klon-Landschaft (Stand 2026-12-05)

> Zweck: dokumentierte Research-Basis für den V19-Rust-Port. Jede Notiz nennt Quelle,
> Abrufdatum, Lizenz und was HCSUDA daraus abgeleitet hat. **Kein fremder Code wurde
> kopiert** — alle Ableitungen sind Clean-Room-Neuimplementierungen gegen die eigene
> HCSIR-Spezifikation (`docs/api/hcsir.md`).

## 1. chipStar — Source-Retargeting als Bestätigung des eigenen Wegs

- **Quelle:** IWOCL 2026 Keynote „OpenCL as a Portability Layer for CUDA/HIP Applications“
  (Paulius Velesko, PGLC), <https://www.iwocl.org/wp-content/uploads/IWOCL-2026-Velesko-ChipStar.pdf>;
  Khronos-Blog 2026-11-10, <https://www.khronos.org/blog/chipstar-brings-cuda-and-hip-applications-to-more-hardware-with-opencl-and-spir-v>
- **Abrufdatum:** 2026-12-05
- **Lizenz:** chipStar MIT/BSD-Familie; Folien/Blog zitierfähig.
- **Kernbefunde:**
  - Vier-Kategorien-Modell des Portability-Designraums: Source→Source (HIPIFY, SYCLomatic),
    Source-Retargeting (chipStar, AdaptiveCpp PCUDA), Binär-Interception (ZLUDA),
    Native-Reimplementierung (SCALE). HCSUDA steht mit HCSIR→SPIR-V in Kategorie 2 —
    „one codebase, one fat binary, an IR no single vendor controls“.
  - 224/319 HIP-API-Eintrittspunkte implementiert (70.2 %); die fehlenden 30 % clustern in
    Memory-Pools/Virtual Memory, Graph-Node-Typen, Texture-Refs, Stream-Capture, IPC.
    **Ableitung:** HCSUDAs „Translated / Supported subset“-Ehrlichkeit ist der richtige
    Rahmen; HCSUDA ist bewusst kleiner (13 Elementwise-Shapes + 26 IR-Opcodes), aber
    vollständig getestet statt 70 % mit UNIMPLEMENTED-Stubs.
  - Silicon-Level-Fehlerklassen: Lock-Step-Warp-Ausführung, `__syncthreads`-Divergenz mit
    Early-Exit, hart codierte Warp-Breite. **Ableitung:** HCSUDA lehnt Barrier im GLSL-
    Lowering ab (uniform control-flow analysis fehlt) statt sie still als Broken-Shader
    auszugeben — dieselbe Fehlerklasse, gleiche fail-closed-Entscheidung.
- **Was wir übernommen haben (kein Code):** die Kategorie-Einordnung als ADR-Begründung
  und die Ehrlichkeits-Sprache für Teilmengen.

## 2. rust-gpu — gemessene Codegen-Grenzen für SPIR-V-Ziele

- **Quelle:** Rust-GPU/rust-gpu Discussion #614 „Benchmark + analysis: rust-gpu vs hand-WGSL“,
  <https://github.com/Rust-GPU/rust-gpu/discussions/614>
- **Abrufdatum:** 2026-12-05
- **Lizenz:** rust-gpu MIT/Apache-2.0; die Diskussion ist Community-Content.
- **Kernbefunde:**
  - Slice-Bounds-Checks kosten bis 2.5× auf heißen Loops (`get_unchecked`: matmul 1.798→0.696 ms);
    WGSL kann sie nicht abschalten, Rust hat einen auditierten Escape-Hatch.
  - Phi-Form-Kosten: rust-gpu emittiert eine flattende Funktion (74 Blöcke, 40 OpPhi) gegen
    nagas 11 kleine strukturierte Funktionen; Path-Tracer-Gap 1.84× — Codegen-Form, nicht Bloat.
  - Äquivalentes SPIR-V ⇒ ähnliche Geschwindigkeit für branchy Integer-Code (Collatz-Parität).
- **Ableitung für HCSUDA:** Unser Rust-Port erzeugt **HCSIR→GLSL** (deterministisches
  Textformat), kein Rust→SPIR-V direkt. Damit umgehen wir bewusst beide messbaren
  Problemzonen (Bounds-Checks im Codegen, Phi-Form) — die GLSL-Ausgabe ist byte-identisch
  zur C++-Referenz und der Vulkan-Compiler-Stack bleibt derselbe. Die Messpunkte begründen
  ADR-V19-001 (Frontend-Port statt Runtime-Neubau) nachträglich empirisch.

## 3. NVIDIA CUDA Rust — Ökosystem-Karte und Stand

- **Quelle:** NVIDIA/cuda-rust README + cuda-oxide Ecosystem-Appendix,
  <https://github.com/NVIDIA/cuda-rust>, <https://nvidia.github.io/cuda-rust/cuda-oxide/appendix/ecosystem.html>;
  NVIDIA-Blog 2026-09-08 „Introducing CUDA Rust“; cuda-oxide 0.5 (Lean-4-Verifikation,
  Windows-MSVC) Berichterstattung 2026-12-01/02 (Phoronix, GadgetsNow).
- **Abrufdatum:** 2026-12-05
- **Lizenz:** Apache-2.0 (Projekt); Blog-Text zitierfähig.
- **Kernbefunde:**
  - Zwei Tracks: `cuda-oxide` (SIMT, rustc-Codegen → PTX, pinned Stable 1.99.1) und
    `cutile-rs` (Tile-Modell, JIT → Tile IR → cubin, Stable ≥ 1.89, in mistral.rs/HF-Grout genutzt).
  - Beide Projekte „early-stage, not production-ready“ (NVIDIA selbst). cuda-oxide 0.5 bietet
    Lean-4-Compile-Time-Verifikation (`#[verify]`) für Bounds/Race-Freedom/Barrier-Uniformity.
  - Nachbarschaftstabelle: Rust-GPU (Rust→SPIR-V, Grafik-Zentrum), rust-cuda (Rust→NVVM),
    CubeCL (DSL→CUDA/ROCm/WGPU), std::offload, cudarc (Driver-Bindings), wgpu (WGSL-Runtime).
- **Ableitung für HCSUDA:** Keines dieser Projekte ist eine Abhängigkeit (alle NVIDIA-PTX-gebunden
  oder alpha). HCSUDAs `hcsuda-rt` ist die lizenzsaubere eigene Alternative auf der stabilen
  eigenen C-ABI; die Fehlerklassen-Verifikation von cuda-oxide (Lean-4) ist als mögliches V20+
  Thema notiert, nicht als Claim.

## 4. ZLUDA — dokumentierte Grenzen von Binär-Interception (negativer Referenzpunkt)

- **Quelle:** vosen/ZLUDA Projekt-Dokumentation (Design-Notes zu PTX→LLVM und warum
  PTX→Vulkan-SPIR-V an generischen Pointern und virtuellen Calls scheitert),
  <https://github.com/vosen/ZLUDA>; Kontext: IWOCL-2026-Keynote-Tabelle (EULA-Problem,
  AMD-Ausstieg 2024).
- **Abrufdatum:** 2026-12-05
- **Lizenz:** ZLUDA war historisch MIT (aktuelle Fork-Lage uneinheitlich) — HCSUDA übernimmt
  **keinen** Code und keine Binärartefakte.
- **Kernbefunde:**
  - PTX ist ein Virtual-Machine-ISA mit generischen Pointern, ungebundenen virtuellen Calls
    und Gerätezustand — kein sauberer Abbild auf Vulkan-SPIR-V Capability-Sets.
  - CUDA-EULA verbietet Interception-Übersetzung von NVIDIA-Binärartefakten; AMD zog sich
    2024 aus der Förderung zurück.
- **Ableitung für HCSUDA:** Bestätigt die permanente Produktgrenze: `hcsport --inspect` bleibt
  lesend (ELF/CUBIN/Fatbin-Metadaten), PTX-Import bleibt ein streng validierter Textsubset
  (jetzt 10 Opcodes: add/sub/mul/div.approx/min/max.f32, fma.rn.f32, mov.f32 +
  V19-003-Integer add.s32/mul.lo.s32/mad.lo.s32), keine CUBIN/SASS-Ausführung — niemals.

## 5. HIPIFY / SYCLomatic — Verifikations-Tradeoffs von Source→Source-Übersetzern

- **Quelle:** ROCm/HIPIFY README <https://github.com/ROCm/HIPIFY>;
  oneapi-src/SYCLomatic README <https://github.com/oneapi-src/SYCLomatic>
- **Abrufdatum:** 2026-12-05
- **Lizenz:** HIPIFY MIT; SYCLomatic Apache-2.0/MIT.
- **Kernbefunde:**
  - hipify-clang (AST, braucht compilierbaren Code + CUDA-Headers) vs. hipify-perl
    (Pattern, kein CUDA-Setup nötig, schwächer) — derselbe Tradeoff, den HCSUDAs Scanner
    (regelbasiert, fail-closed) gegenüber einem möglichen Clang-Frontend macht.
  - SYCLomatic: „Final code editing and verification is a manual process done by the
    developer“ — bestätigt, dass automatische Übersetzung ohne Verifikations-Orakel
    unvollständig ist.
- **Ableitung für HCSUDA:** Die C++-Conformance-Suite (TR-01..TR-08 + V19-006-Tests) und
  ihre Rust-Spiegel sind das Orakel; beide Implementierungen müssen bitidentische
  IR-Dumps und identische Ablehnungsnachrichten liefern (V19-002-Paritätstest).

## Anwendungsregeln für dieses Dokument

1. Neue Zitate immer mit URL + Abrufdatum + Lizenz + „was wir abgeleitet haben“.
2. Keine Code-Übernahme ohne exakte Lizenzprüfung und Attribution (aktuell: nichts übernommen).
3. „Supportet“-Claims nur mit eigenem Test in diesem Repo; externe Ergebnisse sind
   Kontext, nie Ersatz für eigene Hardware-Evidenz.

## 2026-12-08 update: chipStar oracle (V21-006) — pinned and time-boxed

- chipStar v1.3.0 (2026-05-20, MIT, Tampere/Parmance et al.) is the pinned independent-oracle
  candidate: `CHIP-SPV/chipStar` release `v1.3.0` (source tarball with submodules, 25,872,250 B).
- License verified MIT (`LICENSE`, copyright 2020-2024 Tampere University, Parmance, Pagan Lc,
  Georgia Tech, ANL, Intel). Redistributable; notices to add before any bundled use.
- **Prerequisite found:** Clang/LLVM 18, 19, or 20 + matching SPIRV-LLVM-Translator branch
  (`llvm_release_180/190/200`). Reference host has Ubuntu clang 21.1.8 and no `llvm-spirv`.
- **Decision:** do not mix an unsupported LLVM major into the reference machine; the oracle
  fixture build is deferred until a pinned LLVM 20 + `llvm_release_200` translator toolchain is
  provisioned (owner-approved install or a dedicated container). Pinned, unverified — never
  claimed as an active oracle. Evidence: tarball + license inspected 2026-12-08.
