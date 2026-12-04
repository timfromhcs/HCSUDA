# HCSUDA V15 — Verbesserungen, Runde 2 (a11y-Tiefe, Kontext, Android-Historie)

Stand 4. Dezember 2026. Fortsetzung der recherchierten UI/UX-Arbeit (Grundsätze aus
`docs/v14/V14_IMPROVEMENTS.md`). Reine Oberflächenverbesserungen; keine neuen Produktversprechen.

## Arbeitspakete

| ID | Prio | Lieferumfang und Abnahme | Betroffen |
|---|---|---|---|
| **V15-001** | P0 | Studio-a11y-Tiefe: „Skip to content"-Link (nur bei Fokus sichtbar), `<main>`-Landmark fokussierbar, Tabellen-Header mit `scope="col"`. Studio-Vertragssuiten bleiben grün. | `studio/index.html`, `app.js`, `studio.css` |
| **V15-002** | P1 | Frische/Kontext: sichtbarer „updated HH:MM:SS"-Zeitstempel je Live-Refresh plus Einheiten-Hinweise. | `studio/*` |
| **V15-003** | P1 | Tastatur-Schnellzugriff: „/" fokussiert die Suche/Prompt, Ziffern 1–9 wechseln Bereiche; sichtbarer Hinweis. | `studio/*` |
| **V15-004** | P1 | SHWTY: Zeitstempel + Gruppierung aufeinanderfolgender Nachrichten; Transkript in `files/transcript.jsonl` persistiert. | `MainActivity.java` |
| **V15-005** | P2 | SHWTY: Leerzustand/Persistenz-Politur (Willkommen + Starter sichtbar, Verlauf beim Start geladen). | `MainActivity.java` |

Reihenfolge 001 → 002 → 003 → 004 → 005. Nach jedem Paket: Studio-Suiten grün, fokussierter
Commit + Push. Android-Pakete: Headless-APK-Build + Emulator-Selbsttest.

## Regeln

- Keine Abschwächung bestehender Assertions; keine erfundenen Claims.
- Evidenz unter `artifacts/v15/<sha>/` und `docs/screenshots/v15/`.
