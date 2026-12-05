# HCSUDA V19 — Status

> Aktives Arbeitspaket, letzter grüner Stand und nächste Schritte. Kann von einer frischen
> Agenten-Invokation ohne Chatverlauf fortgesetzt werden. EIN aktives Arbeitspaket gleichzeitig.
> Plan: `docs/v19/V19_MASTERPLAN.md`.

## Letzter Checkpoint — 2026-12-05 09:10 UTC / 10:10 Europe/Berlin (V19-005)

- **Branch:** `feat/v19-rust-cuda-clone`, HEAD `7a31d71` (V19-005-Commit).
- **Aktives Arbeitspaket:** V19-006 (Integer-Bitwise-Ops im HCSIR, C++ + Rust synchron).
- **Abgeschlossen:** Plan, V19-000…005. Backup-Automation `aut_243b8f3ab001rz9gSn0BjLVa4a` aktiv.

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
