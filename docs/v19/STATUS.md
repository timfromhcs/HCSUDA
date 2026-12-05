# HCSUDA V19 — Status

> Aktives Arbeitspaket, letzter grüner Stand und nächste Schritte. Kann von einer frischen
> Agenten-Invokation ohne Chatverlauf fortgesetzt werden. EIN aktives Arbeitspaket gleichzeitig.
> Plan: `docs/v19/V19_MASTERPLAN.md`.

## Letzter Checkpoint — 2026-12-05 08:15 UTC / 09:15 Europe/Berlin

- **Branch:** `feat/v19-rust-cuda-clone`, HEAD `1b0bcc7` (V19-003-Commit).
- **Aktives Arbeitspaket:** V19-004 (`crates/hcsuda-rt` FFI).
- **Abgeschlossen:** Plan, V19-000…003. Backup-Automation `aut_243b8f3ab001rz9gSn0BjLVa4a` aktiv.

## Ergebnis je Arbeitspaket

| ID | Status | Ergebnis |
|---|---|---|
| Plan | ✅ | Masterplan + ADR-V19-001; Commit `1d0838d`. |
| V19-000 | ✅ | Baseline `ctest` 7/7 PASS; Commit `2157b49`. |
| V19-001 | ✅ | `hcsuda-ir` 13 Tests; Commit `2cae085`. |
| V19-002 | ✅ | `hcsuda-trans` 10 Paritätstests; Commit `ee54c4e`. |
| V19-003 | ✅ | `hcsuda-ptx`: 1:1-Port (Direktiven, Versionsgrenzen 3.2/4.3/5.0/6.3/7.8/8.8, Targets sm_70…sm_90, Registerregeln, mov-Bitcopy) **+ Erweiterung add.s32/mul.lo.s32/mad.lo.s32** (Plan-Mehrziel erfüllt). 14 Tests grün (9 C++-Oracle-Parität + 5 neue Integerfälle). Workspace 37 Tests gesamt. clippy/fmt sauber. Commit `1b0bcc7`. |
| V19-004…009 | ⬜ | offen (siehe Masterplan §5). |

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
