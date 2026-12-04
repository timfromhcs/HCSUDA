# HCSUDA V15 — Status

| ID | Status | Ergebnis |
|---|---|---|
| V15-001 | ✅ | „Skip to content"-Link (nur bei Fokus sichtbar), `<main id="main-content" tabindex="-1">`-Landmark, `<th scope="col">`. Suiten grün (a11y 19 / keyboard 40 / routes 9-9 / E2E 12). |
| V15-002 | ✅ | „updated HH:MM:SS" am Live-Refresh (`#lastUpdated`, aria-live). |
| V15-003 | ✅ | Tastatur-Schnellzugriff: Ziffern 1–9 wechseln Bereiche, „/" fokussiert das erste Eingabefeld; Hinweis in der Navigation. Suiten grün. |
| V15-004 | ☐ | SHWTY: Zeitstempel/Gruppierung + `transcript.jsonl` |
| V15-005 | ☐ | SHWTY: Leerzustand/Persistenz-Politur |

## Log

- 2026-12-04: `V13-F-004` behoben (drifterfeste Versions-Assertion), `main` 9/9 CI grün; V15-Plan erstellt; V15-001 begonnen.
