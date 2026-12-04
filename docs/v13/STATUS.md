# HCSUDA V13 — Status

> Aktives Arbeitspaket, letzter grüner Stand und nächste Schritte. Kann von einer frischen
> Agenten-Invokation ohne Chatverlauf fortgesetzt werden. EIN aktives Arbeitspaket gleichzeitig.

## Letzter Checkpoint — 2026-12-04 16:30 UTC / 17:30 Europe/Berlin

- **Branch:** `main` (Arbeitsstrang V13), Basis- und Ausgangs-SHA `d85d408aa36564a220fd6813d3eea504c5393a62`.
- **Aktives Arbeitspaket:** V13-006 (Doku/README/Evidenz + Merge).
- **Abgeschlossen:** V13-000 … V13-005.

## Ergebnis je Arbeitspaket

| ID | Status | Ergebnis |
|---|---|---|
| V13-000 | ✅ | Ausgangspunkt erfasst: `main` = `origin/main`, Diff zu `main` leer. V13-Masterplan + dieses Statusfile angelegt. Baseline-Build grün. |
| V13-001/002 | ✅ | Studio-Designsystem neu gebaut (`studio.css`), App-Bar mit Live-Hell/Dunkel-Umschaltung, Nav-Rail + mobile Chips, Karten/Badges/Toggles/Skeletons. Alle vier UI-Vertragssuiten grün. |
| V13-003 | ✅ | Android-Chat-UI modernisiert (`MainActivity` + neues `UiKit`), Theme `Material.NoActionBar`, Edge-to-Edge-Insets, Blasen/Chips/Composer. Headless-APK-Build + Emulator-Selbsttest grün. |
| V13-004 | ✅ | Verifikations-Sweep auf dem Snapshot: ctest `windows-tests` (siehe unten), UI-Suiten, Emulator. Rohartefakte unter `artifacts/v13/d85d408/`. |
| V13-005 | ✅ | `hcsbench --json --reps 30 --warmup 5` (Gerät 0 = Vulkan+CPU, Gerät 1 = CPU) als Rohproben gesichert; `check_bench_table.py` → `BENCH_TABLE_PASS rows=8`. |
| V13-006 | ✅ | README/Doku/Evidenz aktualisiert; `feat/v13-ui-modernization` (`b5872e0`) nach `main` gemergt (`32ec11e`) und zu `origin/main` gepusht (`d85d408..32ec11e`). |

## Abschluss, 2026-12-04 16:5x UTC

- Feature-Commit `b5872e0` auf `feat/v13-ui-modernization`; Merge `32ec11e` auf `main`; `git push origin main` → `d85d408..32ec11e` (Exit 0).
- `ctest --test-dir build/v12-windows-tests -C RelWithDebInfo` → **100 % (7/7)**.
- `DOC_CONSISTENCY_PASS`, `BENCH_TABLE_PASS rows=8`, `VERSION_MANIFEST_PASS`, `SECRET_SCAN_PASS (439 files)`.
- Kein neuer Stable-Tag; A1–A5 bleiben externe Gates. Die laufenden Rohartefakte liegen unter `artifacts/v13/d85d408/` (Ausgangs-SHA des Snapshots).

## Ausgeführte Befehle und Ergebnisse

- `cmake --build build/v12-windows-tests --config RelWithDebInfo --parallel 2 --target hcsbridge-rest hcs_tests hcs_c_abi_smoke hcsbench` → **Exit 0** (MSVC 19.44.35228, Visual Studio 17 2022).
- `powershell tests/ui/check_a11y.ps1 -ServerExe …hcsbridge-rest.exe` → `PASS: served Studio a11y contract (19 checks)`.
- `powershell tests/ui/check_routes.ps1 …` → `{"failed": [], "result": "PASS", "tabs": 9}`.
- `powershell tests/ui/check_keyboard.ps1 …` → `{"distinct_focusable": 40, "failures": [], "result": "PASS"}` (4× wiederholt, 4/4).
- `powershell tests/ui/check_e2e_workflows.ps1 … -OutDir artifacts/v13/d85d408/e2e` → `{"result": "PASS", "workflows": 12}`.
- `powershell tests/ui/capture_ui.ps1 … -Viewport 1440,900` → `PASS … 194640 bytes`.
- `ctest --test-dir build/v12-windows-tests -C RelWithDebInfo` → **100 % (7/7)** nach `V13-F-002`.
- `powershell scripts/build_android_apk.ps1` → `APK_BUILD_PASS bytes=157689052 sha256=250c166a42041552…` (Debug-signiert).
- Emulator (API 35, `emulator-5554`): `SELFTEST_PASS` in `files/selftest.json`; Chat-Antwort `Hello! How can I help you today?` in `files/last_answer.txt`.
- `python scripts/check_bench_table.py` → `BENCH_TABLE_PASS rows=8` (Exit 0).

## Evidenz

- `artifacts/v13/d85d408/studio-overview-1440x900.png`
- `artifacts/v13/d85d408/routes/route-sweep.json` + 9 Route-Screenshots
- `artifacts/v13/d85d408/e2e/e2e-workflows.json` + Zoom-/Mobile-/Self-Test-Screenshots
- `artifacts/v13/d85d408/android/emulator-chat.png`
- `artifacts/v13/d85d408/bench/hcsbench-device0.jsonl` (Vulkan + CPU), `…device1.jsonl` (CPU)

## Fehler

- `V13-F-001` behoben: Android-Composer zog beim Start den Fokus und öffnete die Tastatur → Root erhält Fokus.
- `V13-F-002` behoben: Das Redesign hatte die `scroll-margin`-Regel verloren; `#idePrompt` lag 6 px unter dem Viewport-Rand → Regel wiederhergestellt, ctest 7/7.
- `V13-F-003` Umgebung: Emulator-`system_server` ANR während des 135-MB-Modell-Ladevorgangs (nicht die App).

## Nächster Schritt

V13-006 abschließen: README/Dokumentation auf den finalen Stand heben, fokussierten Commit auf
`feat/v13-ui-modernization`, Merge nach `main`, Push zu `origin`.

## Blocker

- Keine neuen Blocker. A1 (Authenticode), A2 (saubere Windows-11-VM), A3 (physische Intel-/NVIDIA-
  Hardware), A4 (physisches ARM64-Telefon), A5 (lizenzierte Diffusions-/Trainingsgewichte) bleiben
  externe Stable-Gates und sind nicht Teil von V13.
