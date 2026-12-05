# HCSUDA V18 — Status

| ID | Status | Ergebnis |
|---|---|---|
| V18-001 | ✅ | Model-Vault-Filter: Suchfeld (`#modelFilter`), Trefferzähler (`#modelCount`), „No data."-Zustand und Clear-Button (`#modelFilterClear`). Screenshot `docs/screenshots/v18/`. |
| V18-002 | ✅ | Aktiver Bereich + Sprache werden in `localStorage` gemerkt und beim Neuladen wiederhergestellt (Standard Overview/EN). |
| V18-003 | ✅ | „Copy JSON" an den Geräte- und Budget-Karten (Zwischenablage mit Fallback-Hinweis). |
| V18-004 | ✅ | Verifikations-Sweep `10.1.0`: `windows-tests` 7/7, `windows-cpu-only` 7/7, `windows-validation` 7/7, `BENCH_TABLE_PASS rows=8`, `CRASH_RECOVERY_PASS`, `check_cancel_timeout.py` PASS (0 Orphans). TEST_MATRIX aktualisiert. |

## Abschluss, 2026-12-05

V18-001…004 umgesetzt: Model-Vault-Filter, Kontext-Wiederherstellung (Bereich/Sprache),
„Copy JSON" für Geräte/Budget und ein lokaler Verifikations-Sweep für `10.1.0`
(`windows-tests`/`windows-cpu-only`/`windows-validation` je 7/7, Benchmarks, Reliability).
Das flakige `check_cancel_timeout.py` wurde ehrlich gehärtet (ein sofort fertiger Job darf
nicht als Fehler gelten). Evidenz: `docs/screenshots/v18/`, `artifacts/v18/`.

## Log

- 2026-12-04: V18-Plan erstellt; Watchdog aktiv; V18-001 begonnen.
