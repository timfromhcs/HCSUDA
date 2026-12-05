# HCSUDA V19 — Status

> Aktives Arbeitspaket, letzter grüner Stand und nächste Schritte. Kann von einer frischen
> Agenten-Invokation ohne Chatverlauf fortgesetzt werden. EIN aktives Arbeitspaket gleichzeitig.
> Plan: `docs/v19/V19_MASTERPLAN.md`.

## Letzter Checkpoint — 2026-12-05 07:15 UTC / 08:15 Europe/Berlin

- **Branch:** `feat/v19-rust-cuda-clone`, HEAD `2cae085` (V19-001-Commit).
- **Aktives Arbeitspaket:** V19-002 (`crates/hcsuda-trans`).
- **Abgeschlossen:** Plan, V19-000, V19-001.

## Ergebnis je Arbeitspaket

| ID | Status | Ergebnis |
|---|---|---|
| Plan | ✅ | `docs/v19/V19_MASTERPLAN.md` + ADR-V19-001; Commit `1d0838d`. |
| V19-000 | ✅ | Baseline `ctest` 7/7 PASS; Log `artifacts/v19/616ce05/baseline.log`. Commit `2157b49`. |
| V19-001 | ✅ | `crates/hcsuda-ir`: Datenmodell, `parser.rs` (1:1 C++-Parser-Port), Interpreter (Semantik-Fix: Param-Bindung nach Position wie C++), 13 Tests grün (4 parser + 9 oracle inkl. LCG-Differenzkorpus, Step-Limit, Out-of-Bounds, FMA-Literale), `cargo clippy -D warnings` + `cargo fmt` sauber. Commit `2cae085`. |
| V19-002…009 | ⬜ | offen (siehe Masterplan §5). |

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
