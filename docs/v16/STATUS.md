# HCSUDA V16 — Status

| ID | Status | Ergebnis |
|---|---|---|
| V16-001 | ✅ | Studio Dichte-Umschaltung kompakt/komfortabel (persistiert lokal, `data-density`); wirkt auf Karten/Tabellen/KPI. Standard komfortabel; Suiten grün. |
| V16-002 | ✅ | „Copy telemetry"-Button: schreibt die letzte Live-Telemetrie (Health/Version/Devices/Budget, ISO-Zeit) als JSON in die Zwischenablage; Fallback zeigt sie darunter an (`#telemetryOut`). |
| V16-003 | ✅ | About zeigt Produktversion, **C ABI** und einen Quell-/Release-Link. |
| V16-004 | ✅ | SHWTY „Clear"-Chip mit Bestätigungsdialog; entfernt Chat, `transcript.jsonl`, `rsi.json`, `last_answer.txt`, `selftest.json`, `generated-image.png` (Modelle bleiben). Code-Review + Build; der Dialog-Klick ist nicht automatisiert getestet. |
| V16-005 | ✅ | SHWTY Prefill/Decode getrennt + Tokens/s (`Generation: prefill 213 ms · decode 825 ms · 10.9 tok/s` im Emulator). |
| V16-006 | ☐ | SHWTY Antwort teilen |

## Log

- 2026-12-04: V16-Plan erstellt; Watchdog aktiv; V16-001 begonnen.
