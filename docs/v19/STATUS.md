# HCSUDA V19 — Status

> Aktives Arbeitspaket, letzter grüner Stand und nächste Schritte. Kann von einer frischen
> Agenten-Invokation ohne Chatverlauf fortgesetzt werden. EIN aktives Arbeitspaket gleichzeitig.
> Plan: `docs/v19/V19_MASTERPLAN.md`.

## Letzter Checkpoint — 2026-12-05 11:00 UTC / 12:00 Europe/Berlin (V19-009 abgeschlossen, Release live)

- **Branch:** `main` @ `cc05d9b`, Tag `v10.2.0-rc.3`, **Release veröffentlicht**:
  <https://github.com/timfromhcs/HCSUDA/releases/tag/v10.2.0-rc.3> (prerelease, 5 Assets).
- **CI:** Run `47471672266` **success** auf `cc05d9b` (alle Jobs inkl. neuem rust-toolchain-Job);
  Python Wheels success auf dem Merge-SHA.
- **Aktives Arbeitspaket:** V19 abgeschlossen. Nächster offener Strang: optionale V20-Themen
  (Linux-Shim TLS/PIC-Pass, Lean-4-Verifikation als Forschungsthema, A1–A3 Owner-Gates).

## Release-Artifakte (verifiziert)

| Asset | SHA-256 (erste 16) |
|---|---|
| `HCSUDA-v10.2.0-rc.3-Setup-x64-Vulkan.exe` (9,650,688 B) | `674494bcba13456c` |
| `HCSUDA-v10.2.0-rc.3-Setup-x64-CPU.exe` (2,316,288 B) | `188de58d15f3c750` |
| `hcsuda-10.2.0rc1-py3-none-any.whl` | `cc60d9a8f9fd8127` |
| `sbom.json` | `57c9ac118068bbba` |
| `SHA256SUMS-v10.2.0-rc.3.txt` | enthält alle vier obigen |

`SETUP_EXE_PASS` beide Varianten (desktop_shortcuts=4, user_data_preserved=true),
`WHEEL_SMOKE_PASS version=10.2.0-rc.3`.

## V19-009 Sweep-Ergebnisse (alle 2026-12-05, Referenzmaschine Radeon 680M)

| Gate/Preset | Ergebnis |
|---|---|
| `windows-tests` (RelWithDebInfo) | CTest **7/7**, hcs_tests **252 passed, 0 failed** (255 selected, 3 skips) |
| `windows-validation` (Debug + VK_LAYER) | CTest **7/7** |
| `windows-release` (Release) | CTest **7/7** |
| `windows-cpu-only` (Release, kein Vulkan) | CTest **7/7** |
| `linux-cpu` (GCC/WSL) | CTest **2/2**, hcs_tests **224 passed, 0 failed** (250 selected, 26 skips) |
| Rust Workspace | **48 Tests grün**, clippy `-D warnings` 0, `fmt --check` 0 |
| Rust FFI (echter Lauf) | vecadd_f32 über `hcsuda_shim.dll` auf Vulkan-Gerät 1, **64/64 Werte korrekt** |
| `SECRET_SCAN_PASS` | 505 tracked files |
| `DOC_CONSISTENCY_PASS` | version=10.2.0-rc.3 tag=v10.2.0-rc.3 tests=252 |
| `VERSION_MANIFEST_PASS` | base=label=10.2.0-rc.3, pyproject=10.2.0rc1 |
| `OPENAPI_PASS` | 37 paths, 8 required endpoints |
| `C_ABI_MANIFEST_PASS` | api_version=1, functions=39 |
| `BENCH_TABLE_PASS` | rows=8 |
| Supply chain | `failures: []`, SBOM 5 components, 6 notice files |
| `DOC_GATE_REGRESSION_PASS` | Gate-Fix V19-F-001 verifiziert |

## Fehler dieser Phase

- **V19-F-001** (gelöst): Em-Dash im doc-gate Regex (siehe FAILURES.md).
- **V19-F-002** (gelöst, mit Plattformgrenze): Shim-TLS auf Linux — Shim Windows-only bis V20-PIC-Pass.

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
