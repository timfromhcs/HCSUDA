# HCSUDA V16 — Status

| ID | Status | Ergebnis |
|---|---|---|
| V16-001 | ✅ | Studio Dichte-Umschaltung kompakt/komfortabel (persistiert lokal, `data-density`); wirkt auf Karten/Tabellen/KPI. Standard komfortabel; Suiten grün. |
| V16-002 | ✅ | „Copy telemetry"-Button: schreibt die letzte Live-Telemetrie (Health/Version/Devices/Budget, ISO-Zeit) als JSON in die Zwischenablage; Fallback zeigt sie darunter an (`#telemetryOut`). |
| V16-003 | ✅ | About zeigt Produktversion, **C ABI** und einen Quell-/Release-Link. |
| V16-004 | ✅ | SHWTY „Clear"-Chip mit Bestätigungsdialog; entfernt Chat, `transcript.jsonl`, `rsi.json`, `last_answer.txt`, `selftest.json`, `generated-image.png` (Modelle bleiben). Code-Review + Build; der Dialog-Klick ist nicht automatisiert getestet. |
| V16-005 | ✅ | SHWTY Prefill/Decode getrennt + Tokens/s (`Generation: prefill 213 ms · decode 825 ms · 10.9 tok/s` im Emulator). |
| V16-006 | ✅ | SHWTY „Share"-Aktion je Antwort (Android `ACTION_SEND`-Chooser, Text/Plain). Build + Emulator-Selbsttest grün; der Chooser selbst ist nicht automatisiert getestet. |

## Abschluss, 2026-12-04

V16-001…006 umgesetzt: Studio-Dichte (kompakt/komfortabel), „Copy telemetry", About-Provenance
(Version/C ABI/Quelle) und SHWTY „Unterhaltung leeren", getrennte Prefill/Decode-Messwerte +
Tokens/s, sowie Antwort teilen. Studio-Suiten durchgehend grün (a11y 19 / keyboard 40 / routes 9-9 /
E2E 12); APK-Build + Emulator-`SELFTEST_PASS` (`prefill 213 ms · decode 825 ms · 10.9 tok/s`).
Evidenz: `docs/screenshots/v16/`, `artifacts/v16/`.

## Log

- 2026-12-04: V16-Plan erstellt; Watchdog aktiv; V16-001 begonnen.
