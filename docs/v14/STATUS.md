# HCSUDA V14 — Status

Fortsetzbarer Checkpoint für die UI/UX-Verbesserungen aus `docs/v14/V14_IMPROVEMENTS.md`.
Ein aktives Arbeitspaket gleichzeitig; jede Abnahme mit Evidenz unter `artifacts/v14/`.

Basis: `main` @ `f77f11c` (stabiler Release `v10.0.0` veröffentlicht).

| ID | Status | Ergebnis |
|---|---|---|
| V14-001 | ✅ | Studio-KPI-Kacheln (Runtime/Devices/Budget/Product) live, tabellarische Ziffern + rechtsbündige Zahlenspalten. Suiten grün; Screenshot `docs/screenshots/v14/studio-kpi-1440x900.png`. |
| V14-002 | ✅ | Alle Zustände: Skeleton-Shimmer beim Laden, Fehlerzustand mit „Retry telemetry", leere Tabellen „No data.". Suiten grün. |
| V14-003 | ✅ | Barrierearme Diagramme: `role="img"` + beschreibendes `aria-label` auf Shader-/Telemetrie-/RSI-Canvas, Textequivalent `#rsiLossText`, `aria-busy` am Live-Status während Refresh. Suiten grün. |
| V14-004 | ✅ | Hell-Thema-Kontrast geprüft; Akzent von `#0d9488` (3.74:1) auf `#0f766e` (5.47:1) korrigiert. Matrix: `docs/v14/LIGHT_THEME_CONTRAST.md`. |
| V14-005 | ✅ | SHWTY: Starter-Chips (Explain/Plan), Senden deaktiviert bis Eingabe (mit Alpha), Button wird **Stop** während Generierung (Engine-Cancel). Emulator: `SELFTEST_PASS`, `Hello! How can I help you today?`. |
| V14-006 | ✅ | Auto-Scroll folgt neuen Tokens, stoppt sobald der Nutzer hochscrollt (OnScrollChangeListener). |
| V14-007 | ✅ | Nachrichtenaktionen **Copy** und **Retry** unter jeder Antwort, Zielhöhe 44 dp. |
| V14-008 | ✅ | Ehrlichkeitszeile in Studio („Small local models can produce incorrect answers…") und SHWTY („small local model, so answers can be wrong"). |

## Abschluss, 2026-12-04

Alle V14-Arbeitspakete (001–008) umgesetzt. Studio: KPI-Kacheln, alle Zustände, barrierearme
Diagramme, Hell-Thema-Kontrast. SHWTY: Starter-Prompts, Senden-Status, Stop, Auto-Scroll,
Nachrichtenaktionen, Ehrlichkeitszeile. Studio-Vertragssuiten nach jeder Änderung grün
(a11y 19 / routes 9-9 / keyboard 40 / E2E 12); Android-Emulator `SELFTEST_PASS`.
Evidenz: `docs/screenshots/v14/`, `artifacts/v14/f77f11c/`.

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
