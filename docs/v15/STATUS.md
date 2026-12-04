# HCSUDA V15 — Status

| ID | Status | Ergebnis |
|---|---|---|
| V15-001 | ✅ | „Skip to content"-Link (nur bei Fokus sichtbar), `<main id="main-content" tabindex="-1">`-Landmark, `<th scope="col">`. Suiten grün (a11y 19 / keyboard 40 / routes 9-9 / E2E 12). |
| V15-002 | ✅ | „updated HH:MM:SS" am Live-Refresh (`#lastUpdated`, aria-live). |
| V15-003 | ✅ | Tastatur-Schnellzugriff: Ziffern 1–9 wechseln Bereiche, „/" fokussiert das erste Eingabefeld; Hinweis in der Navigation. Suiten grün. |
| V15-004 | ✅ | SHWTY: Zeitstempel + Gruppierung (Caption „SHWTY · HH:MM" nur beim Rollenwechsel); Transkript als `files/transcript.jsonl` (JSONL) angehängt. |
| V15-005 | ✅ | SHWTY: letzte 20 Nachrichten beim Start aus `transcript.jsonl` geladen; Willkommen unterdrückt, wenn Historie existiert. Emulator: Restart-Replay verifiziert. |

## Abschluss, 2026-12-04

V15-001…005 umgesetzt: Studio-a11y-Tiefe (Skip-Link, Landmark, `scope="col"`), Frische-Zeitstempel,
Tastatur-Schnellzugriff; SHWTY-Zeitstempel/Gruppierung, JSONL-Transkript und Start-Replay.
Studio-Suiten durchgehend grün (a11y 19 / keyboard 40 / routes 9-9 / E2E 12); APK-Build +
Emulator-Roundtrip (Senden → `transcript.jsonl` → Neustart-Replay) verifiziert.
Evidenz: `docs/screenshots/v15/`, `artifacts/v14/f77f11c/`.

## Log

- 2026-12-04: `V13-F-004` behoben (drifterfeste Versions-Assertion), `main` 9/9 CI grün; V15-Plan erstellt; V15-001 begonnen.
