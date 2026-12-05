# HCSUDA V19 — Status

> Aktives Arbeitspaket, letzter grüner Stand und nächste Schritte. Kann von einer frischen
> Agenten-Invokation ohne Chatverlauf fortgesetzt werden. EIN aktives Arbeitspaket gleichzeitig.
> Plan: `docs/v19/V19_MASTERPLAN.md`.

## Letzter Checkpoint — 2026-12-05 07:50 UTC / 08:50 Europe/Berlin

- **Branch:** `feat/v19-rust-cuda-clone`, HEAD `ee54c4e` (V19-002-Commit).
- **Aktives Arbeitspaket:** V19-003 (`crates/hcsuda-ptx`).
- **Abgeschlossen:** Plan, V19-000, V19-001, V19-002. Backup-Automation `aut_243b8f3ab001rz9gSn0BjLVa4a` aktiv (25-Min-Ping bis 06.12.).

## Ergebnis je Arbeitspaket

| ID | Status | Ergebnis |
|---|---|---|
| Plan | ✅ | Masterplan + ADR-V19-001; Commit `1d0838d`. |
| V19-000 | ✅ | Baseline `ctest` 7/7 PASS; Commit `2157b49`. |
| V19-001 | ✅ | `hcsuda-ir` (Modell, Parser, Interpreter) 13 Tests grün; Commit `2cae085`. |
| V19-002 | ✅ | `hcsuda-trans`: Scanner (24 Regeln, Comment/String-Masking, JSON-Form) + Translator (13 Shapes, alle fail-closed-Guards) als 1:1-Port. 10 Paritätstests grün inkl. vecadd-Fixture→IR→Run-Lauf und allen C++-Ablehnungsnachrichten. clippy/fmt sauber. Commit `ee54c4e`. |
| V19-003…009 | ⬜ | offen (siehe Masterplan §5). |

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
