# HCSUDA V17 — Release `v10.1.0` (Minor: V14–V16 UI/UX)

Stand 4. Dezember 2026. Ziel: die seit `v10.0.0` auf `main` liegenden Oberflächen-Verbesserungen
(V14–V16) als **Minor-Release `v10.1.0`** veröffentlichen — Installer, Wheel, APK, SBOM, Digests,
Tag und GitHub-Release als **Latest, kein Pre-Release**. Owner-Entscheidung: Release jetzt schneiden.

## Enthaltene Änderungen seit `v10.0.0`

- **Studio:** KPI-Kacheln, Skeleton-/Retry-Zustände, barrierearme Diagramme, Hell-Thema-Kontrast,
  Skip-Link/Landmark/`scope="col"`, Frische-Zeitstempel, Tastatur-Schnellzugriff (1–9, „/"),
  Dichte-Umschaltung, „Copy telemetry", About-Provenance.
- **SHWTY Mobile:** Starter-Chips, Senden→Stop, Auto-Scroll mit Nutzer-Vorrang, Copy/Retry/Share,
  Ehrlichkeitszeile, Zeitstempel/Gruppierung, `transcript.jsonl`-Persistenz, Prefill/Decode-Messwerte,
  „Clear conversation".
- **Testorakel:** drifterfeste Versions-Assertion (`HCS_VERSION_STRING`).

## Version

`10.0.0 → 10.1.0` (Header/CMake/Python/pyproject), Android `versionName 10.1.0` / `versionCode 100100`.

## Ablauf

1. Version bumppen, Android-Build-Skript auf v10.1.0. — **erledigt**
2. Installer (Release: Vulkan + CPU), Wheel, APK bauen.
3. Digests, `SHA256SUMS-v10.1.0.txt`, SBOM aktualisieren.
4. Gates: Version-Manifest, Doc-Konsistenz, Bench-Tabelle, Secrets, Supply-Chain, Artifact, Installer.
5. Commit auf `release/v10.1.0`, Merge nach `main`, Tag `v10.1.0`, Push.
6. GitHub-Release `v10.1.0` (`--latest`, kein Pre-Release) mit allen Assets.
7. CI auf dem Release-Commit grün; Release-Notes/README auf v10.1.0.

## Ehrliche Grenzen

A1–A5 (Authenticode, saubere VM, Intel/NVIDIA, physisches Android-Gerät, lizenzierte Gewichte)
bleiben extern blockiert und werden nicht als erfüllt dargestellt.
