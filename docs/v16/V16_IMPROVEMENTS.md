# HCSUDA V16 — Verbesserungen, Runde 3 (Dichte, Verlauf-Steuerung, Messwerte)

Stand 4. Dezember 2026. Fortsetzung der recherchierten UI/UX-Arbeit (Grundsätze aus V14/V15).
Reine Oberflächen-/Bedienverbesserungen; keine neuen Produktversprechen.

## Arbeitspakete

| ID | Prio | Lieferumfang und Abnahme | Betroffen |
|---|---|---|---|
| **V16-001** | P0 | Studio **Dichte-Umschaltung** kompakt/komfortabel (persistiert lokal), wirkt auf Karten/Tabellen/KPI. Standard bleibt komfortabel; alle Vertragssuiten grün. | `studio/*` |
| **V16-002** | P1 | Studio **Telemetrie kopieren**: Button kopiert den aktuellen Cockpit-Status als JSON in die Zwischenablage (Fallback: Einblenden). | `studio/*` |
| **V16-003** | P1 | Studio **Provenance im About**: Produktversion, C ABI, Backend-Hinweis und Git-Commit-Link (sofern verfügbar) sichtbar. | `studio/*` |
| **V16-004** | P1 | SHWTY **Unterhaltung leeren**: sichtbare Aktion entfernt Chat, `transcript.jsonl` und RSI-Proof-Dateien; Bestätigung. | `MainActivity.java` |
| **V16-005** | P1 | SHWTY **Messwerte**: Prefill- und Decode-Zeit getrennt + Tokens/s in der Antwort-Caption; getrennt von Gesamtzeit. | `LocalEngine.java`, `MainActivity.java` |
| **V16-006** | P2 | SHWTY **Antwort teilen** (Share-Intent) für die letzte Antwort. | `MainActivity.java` |

Reihenfolge 001 → 004 → 005 → 002 → 003 → 006. Nach jedem Studio-Paket: a11y/routes/keyboard/E2E
grün; nach jedem Android-Paket: APK-Build + Emulator-Selbsttest. Danach fokussierter Commit + Push.

## Regeln

- Keine Abschwächung bestehender Assertions; keine erfundenen Claims; Schreibvorgänge nur nach
  sichtbarer Bestätigung, wenn sie Nutzerdaten betreffen.
- Evidenz unter `artifacts/v16/` und `docs/screenshots/v16/`.
