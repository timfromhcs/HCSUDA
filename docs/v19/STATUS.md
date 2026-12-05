# HCSUDA V19 — Status

> Aktives Arbeitspaket, letzter grüner Stand und nächste Schritte. Kann von einer frischen
> Agenten-Invokation ohne Chatverlauf fortgesetzt werden. EIN aktives Arbeitspaket gleichzeitig.
> Plan: `docs/v19/V19_MASTERPLAN.md`.

## Letzter Checkpoint — 2026-12-05 10:00 UTC / 11:00 Europe/Berlin (V19-007/008)

- **Branch:** `feat/v19-rust-cuda-clone`, HEAD `1e5399a` (V19-008-Commit).
- **Aktives Arbeitspaket:** V19-009 (Full-Sweep, Gates, Merge, Release).
- **Abgeschlossen:** Plan, V19-000…008. Backup-Automation `aut_243b8f3ab001rz9gSn0BjLVa4a` aktiv.

## Ergebnis je Arbeitspaket

| ID | Status | Ergebnis |
|---|---|---|
| Plan | ✅ | Masterplan + ADR-V19-001; Commit `1d0838d`. |
| V19-000 | ✅ | Baseline `ctest` 7/7 PASS; Commit `2157b49`. |
| V19-001 | ✅ | `hcsuda-ir` 13 Tests; Commit `2cae085`. |
| V19-002 | ✅ | `hcsuda-trans` 10 Paritätstests; Commit `ee54c4e`. |
| V19-003 | ✅ | `hcsuda-ptx` 14 Tests + Integer-Erweiterung; Commit `1b0bcc7`. |
| V19-004 | ✅ | `hcsuda-rt` FFI + `hcsuda_shim` DLL, echter Vulkan-Lauf; Commit `b955a8f`. |
| V19-005 | ✅ | `lower_glsl.rs` byte-identisch + End-to-End; Commits `7a31d71`, `6d6c991`. |
| V19-006 | ✅ | HCSIR bitwise/shift beidseitig; Commits `c98c9cd`, `f1ddb53`, `c6f503e`. |
| V19-007 | ✅ | `docs/research/SOTA_CUDA_CLONE_LANDSCAPE.md`: 5 Quellen (chipStar IWOCL 2026, rust-gpu #614, NVIDIA cuda-rust, ZLUDA, HIPIFY/SYCLomatic) mit URL+Abrufdatum+Lizenz+Ableitung; SECRET_SCAN_PASS (504 files). Commit `de863ad`. |
| V19-008 | ✅ | CI-Job `rust-toolchain` (windows-2022 + ubuntu-latest): build/fmt/clippy -D warnings/test; dtolnay-Action-Pin **verifiziert** gegen GitHub-API (`3900882…`, stable 2026-11-15); kein Cache-Schritt (unverifizierte Pins vermieden). Commit `1e5399a`. |
| V19-009 | ⏳ | Full-Sweep läuft als nächstes. |

## Ergebnis je Arbeitspaket

| ID | Status | Ergebnis |
|---|---|---|
| Plan | ✅ | Masterplan + ADR-V19-001; Commit `1d0838d`. |
| V19-000 | ✅ | Baseline `ctest` 7/7 PASS; Commit `2157b49`. |
| V19-001 | ✅ | `hcsuda-ir` 13 Tests; Commit `2cae085`. |
| V19-002 | ✅ | `hcsuda-trans` 10 Paritätstests; Commit `ee54c4e`. |
| V19-003 | ✅ | `hcsuda-ptx` 14 Tests + Integer-Erweiterung; Commit `1b0bcc7`. |
| V19-004 | ✅ | `hcsuda-rt` FFI + `hcsuda_shim` DLL, echter Vulkan-Lauf; Commit `b955a8f`. |
| V19-005 | ✅ | `lower_glsl.rs` byte-identisch + End-to-End; Commits `7a31d71`, `6d6c991`. |
| V19-006 | ✅ | **HCSIR-Erweiterung `and/or/xor/shl/shr` synchron in C++ und Rust:** Op-Enum+Parser+Interpreter+GLSL-Lowering beidseitig. Semantik: gleicher Integer-Typ für and/or/xor (Ergebnis folgt Operandentyp), Shift-Count-Maske 0..31 wie GLSL, `shr` arithmetisch auf i32/logisch auf u32. 4 neue C++-Tests (`hcs_tests` 252 passed, 0 failed) + 5 neue Rust-Tests (Workspace 48 gesamt). CTest 7/7. `docs/api/hcsir.md` mit getesteten Semantiken aktualisiert. Commits `c98c9cd`, `f1ddb53`. |
| V19-007…009 | ⬜ | offen (siehe Masterplan §5). |

## Ergebnis je Arbeitspaket

| ID | Status | Ergebnis |
|---|---|---|
| Plan | ✅ | Masterplan + ADR-V19-001; Commit `1d0838d`. |
| V19-000 | ✅ | Baseline `ctest` 7/7 PASS; Commit `2157b49`. |
| V19-001 | ✅ | `hcsuda-ir` 13 Tests; Commit `2cae085`. |
| V19-002 | ✅ | `hcsuda-trans` 10 Paritätstests; Commit `ee54c4e`. |
| V19-003 | ✅ | `hcsuda-ptx` 14 Tests + Integer-Erweiterung; Commit `1b0bcc7`. |
| V19-004 | ✅ | **`hcsuda-rt` FFI + neuer `hcsuda_shim` C-Forwarder (Shared Library um `hcsuda_core`).** Architektur-Realität entdeckt: Runtime ist STATIC, also Shim (`src/core/shim/exports.c`, reine 1:1-Forwarder, kein Verhalten). Rust-Bindings: Runtime/Context/Buffer/Flow/Kernel mit Drop-Ownership, Result-Mapping, Two-Call-Enumerate. **Echter End-to-End-Lauf grün:** Rust-Test → Shim-DLL → hcsuda_core → built-in `vecadd_f32` (Push-Constants n/alpha gemäß kernels.md) → Download → 64/64 Werte korrekt. Workspace 38 Tests grün, CTest unverändert 7/7, clippy/fmt sauber. Commit `b955a8f`. |
| V19-005…009 | ⬜ | offen (siehe Masterplan §5). |

## V19-004 Befunde

- `build.rs` findet die Import-Library automatisch; ohne Shim SKIPt der Test ehrlich
  (kein Fake-Pass). DLL muss beim Testlauf im `PATH`/exe-dir liegen — im Ergebnis dokumentiert.
- Shim-DLL 518 KB; entsteht nur wenn `hcsuda_shim`-Target gebaut wird (in allen Presets aktiv).

## V19-001 Befunde (ehrlich)

- Parser-Port deckt die volle HCSIR-v1-Grammatik ab: Header/Version, buffer/param/const/local_size,
  alle 21 Opcodes, Terminator- und Cross-Block-Sichtbarkeitsprüfung, 1-MiB-Limit, finite Literale.
- Diagnostik-Nachricht und Zeilennummern sind identisch zum C++-Format („HCSIR line N: …").
- Param-Bindung: C++ interpretiert `args.params[p]` **nach Deklarationsposition**, nicht nach
  valueId — Rust ist korrigiert; Differenztest deckt das ab.
- Integer-Literale im C++-Pfad geben `IntLit` (Typ I32) und Float-Literale `F32`; `requireType`
  verhindert Mischungen. Identisch gespiegelt.
- **Noch offen (bewusst):** Binary-Serialisierung (serialize/deserialize) ist nicht Teil von
  V19-001 — sie kommt mit V19-004 (FFI) zurück, wenn die Differential-Harness sie braucht.

## Regeln (aus dem Masterplan, verbindlich)

- Ein aktives Paket; Checkpoint nach jedem Paket mit exakten Befehlen und Exit-Status.
- Studio-Vertragssuiten und alle Gates bleiben nach jedem Paket grün.
- Kein Push vor grünem Gate-Lauf; nichts aus `artifacts/local/` im Index.
- Stable-Tag erst nach A1–A3-Entscheidung des Owners; nur RC-Tags vorher.
