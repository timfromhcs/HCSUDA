# HCSUDA V14 — Status

Fortsetzbarer Checkpoint für die UI/UX-Verbesserungen aus `docs/v14/V14_IMPROVEMENTS.md`.
Ein aktives Arbeitspaket gleichzeitig; jede Abnahme mit Evidenz unter `artifacts/v14/`.

Basis: `main` @ `f77f11c` (stabiler Release `v10.0.0` veröffentlicht).

| ID | Status | Ergebnis |
|---|---|---|
| V14-001 | ✅ | Studio-KPI-Kacheln (Runtime/Devices/Budget/Product) live, tabellarische Ziffern + rechtsbündige Zahlenspalten. Suiten grün; Screenshot `docs/screenshots/v14/studio-kpi-1440x900.png`. |
| V14-002 | ✅ | Alle Zustände: Skeleton-Shimmer beim Laden, Fehlerzustand mit „Retry telemetry", leere Tabellen „No data.". Suiten grün. |
| V14-003 | ✅ | Barrierearme Diagramme: `role="img"` + beschreibendes `aria-label` auf Shader-/Telemetrie-/RSI-Canvas, Textequivalent `#rsiLossText`, `aria-busy` am Live-Status während Refresh. Suiten grün. |
| V14-004 | ☐ | Hell-Thema-Kontrastmatrix |
| V14-005 | ☐ | SHWTY: Starter-Prompts, Senden deaktiviert, Senden→Stop |
| V14-006 | ☐ | SHWTY: Auto-Scroll stoppt bei Hochscrollen |
| V14-007 | ☐ | SHWTY: Nachrichtenaktionen (Kopieren/Erneut) |
| V14-008 | ☐ | Ehrlichkeitszeile in beiden Oberflächen |

## Regeln

- Studio-Vertragssuiten (`check_a11y`, `check_routes`, `check_keyboard`, `check_e2e_workflows`)
  müssen nach **jedem** Arbeitspaket grün bleiben.
- Keine Abschwächung einer bestehenden Assertion.
- Nach jedem Paket: fokussierter Commit + `git push origin main`.

## Log

- 2026-12-04: V14-Plan aus Web-Recherche erstellt; Watchdog aktiv; V14-001 begonnen.
- 2026-12-04: **V14-001 fertig** — KPI-Kacheln + tabellarische Ziffern + rechtsbündige Zahlenspalten;
  a11y 19 / routes 9-9 / keyboard 40 / E2E 12 grün; Screenshot `docs/screenshots/v14/`.
- 2026-12-04: **V14-002 + V14-003 fertig** — Skeleton-Zustände + „Retry telemetry"; `role="img"`/`aria-label`
  auf allen Canvas, `#rsiLossText`-Textequivalent, `aria-busy` während Refresh. Suiten grün.
