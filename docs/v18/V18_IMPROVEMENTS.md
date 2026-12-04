# HCSUDA V18 — Studio-Bedienbarkeit + Evidenz-Sweep

Stand 4. Dezember 2026. Fortsetzung nach dem Release `v10.1.0`. Fokus: Model-Vault-Bedienung,
Kontext-Kontinuität und eine frische, dokumentierte Verifikation der stabilen Pfade.

## Arbeitspakete

| ID | Prio | Lieferumfang und Abnahme | Betroffen |
|---|---|---|---|
| **V18-001** | P0 | Studio **Model-Vault-Filter**: Suchfeld über der Liste, Trefferanzahl, „keine Treffer"-Zustand, Leeren-Button; funktioniert auf der live geladenen `#models`-Tabelle. Alle Vertragssuiten grün. | `studio/*` |
| **V18-002** | P0 | Studio **Kontext merken**: aktiver Bereich (Tab) und Sprache werden lokal gespeichert und beim Neuladen wiederhergestellt (Standard bleibt „Overview"/EN). | `studio/*` |
| **V18-003** | P1 | Studio **Tabellen-Export**: „Copy JSON" je Geräte-/Budget-Karte (Zwischenablage mit Fallback). | `studio/*` |
| **V18-004** | P1 | **Verifikations-Sweep** für `10.1.0`: lokale Presets (`windows-tests`, `windows-cpu-only`, `windows-validation`, `windows-analyze`, `linux-cpu` soweit verfügbar) ausführen, Benchmarks auffrischen, Ergebnisse in `docs/TEST_MATRIX.md` und Evidenzindex festhalten. | docs/tests |

Reihenfolge 001 → 002 → 003 → 004. Nach jedem Studio-Paket: a11y/routes/keyboard/E2E grün;
danach fokussierter Commit + Push.

## Regeln

- Keine Abschwächung bestehender Assertions; keine erfundenen Claims.
- Evidenz unter `artifacts/v18/` und `docs/screenshots/v18/`.
