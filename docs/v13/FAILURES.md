# HCSUDA V13 — Fehlerregister

Jeder Eintrag: ID, Reproduktion, Ursache, Behebung, Regressionstest/Evidenz, Klassifikation.

## V13-F-001 — Android-Composer zog Startfokus (Behoben)

- **Symptom:** Beim Start der App erschien die Bildschirmtastatur über dem Chat; teils zusätzlich ein
  „Select input method"-Dialog.
- **Reproduktion:** APK installieren, `am start …/.MainActivity`; Tastatur/Dialog vor dem Fix sichtbar.
- **Ursache:** Das erste fokussierbare `EditText` (Composer) erhielt beim Layout automatisch den Fokus.
- **Behebung:** Root-Layout `setFocusableInTouchMode(true)` + `requestFocus()` in `onCreate`.
- **Evidenz:** `artifacts/v13/d85d408/android/emulator-chat.png` (kein IME-Dialog); `SELFTEST_PASS`.
- **Klassifikation:** `SOURCE_REGRESSION` (UI-Verhalten), behoben.

## V13-F-002 — Fokussierte Steuerelemente am unteren Rand abgeschnitten (Behoben)

- **Symptom:** `hcs_ui_keyboard` meldete `1 focused controls are outside the viewport` für
  `#idePrompt` — nur unter `ctest` (Arbeitsverzeichnis = Build-Ordner), nicht bei manuellem Lauf.
- **Reproduktion:** `ctest --test-dir build/v12-windows-tests -R hcs_ui_keyboard` → FAIL; Lauf aus
  dem Repo-Root → PASS. Der Unterschied ist die async geladene IDE-Baum-Größe je Arbeitsverzeichnis.
- **Ursache (verifiziert per Diagnose-Rect):** `#idePrompt` lag bei `top=727`, `bottom=811` bei
  `viewportH=805` — 6 px zu tief. Das Redesign hatte die alte Regel
  `button, input, select, textarea, [tabindex] { scroll-margin-top / -bottom }` **verloren**, sodass
  Fokus-Scrolling das Element nicht mehr vollständig mit Rand in den Viewport holte. Echte
  A11y-Regression („Fokus verdeckt"), nicht nur Testflakiness.
- **Behebung:** Regel im neuen `studio.css` wiederhergestellt
  (`scroll-margin-top: calc(var(--bar-h)+14px); scroll-margin-bottom:48px;`). Keine Abschwächung der
  Assertion.
- **Nebenverbesserung Testorakel:** `check_keyboard.py` pollt den Scroll-Settle begrenzt (≤ 1 s) und
  zeichnet `top/bottom/viewportH/scrollY` sowie den echten Git-Commit dynamisch auf.
- **Evidenz:** `ctest … windows-tests` → **100 % (7/7)**; `keyboard-traversal.json` ohne `offscreen`.
- **Klassifikation:** `SOURCE_REGRESSION` (durch das Redesign eingeführt), behoben mit Regressionstest
  (die bestehende Keyboard-Suite).

## V13-F-003 — Emulator `system_server` ANR beim Modell-Laden (Umgebung)
- **Symptom:** „Process system isn't responding"-Dialog über der App beim ersten Start.
- **Ursache:** Der Emulator ist beim Kopieren/z Laden des 135-MB-INT8-Modells und der ONNX-Init
  überlastet; der ANR betrifft `system` (nicht `com.hcsuda.shwty`).
- **Behebung:** `am broadcast -a android.intent.action.CLOSE_SYSTEM_DIALOGS` schließt den Dialog;
  die App selbst lief durch (`SELFTEST_PASS`, Chat-Antwort).
- **Evidenz:** `artifacts/v13/d85d408/android/emulator-chat.png`.
- **Klassifikation:** `ENVIRONMENT` (Emulator), nicht Produktfehler.

## V13-F-004 — Versions-Assertion im Test veraltet (Behoben, CI)

- **Symptom:** Hosted `CI` schlug auf `main` in `hcs_unit` (`Linux portable CPU-only gate` und
  `Windows x64 (windows-tests)`) fehl; lokal blieb der Lauf grün.
- **Reproduktion:** Frischer Build auf dem Runner → `tests/unit/test_api.cpp:45` erwartete
  `"10.0.0-rc.4"`. Lokal war `hcs_tests.exe` noch der alte Build vor dem Versionssprung.
- **Ursache:** `version_identity` verglich gegen ein hartkodiertes Literal statt gegen die Quelle.
  `TEST_ORACLE_DEFECT`, ausgelöst durch den `10.0.0`-Versionssprung.
- **Behebung:** Vergleich gegen `HCS_VERSION_STRING` (Include `hcsuda/hcsuda_version.h`) — driftfrei.
  Frischer `hcs_unit` lokal grün.
- **Evidenz:** Hosted-CI-Lauf nach dem Fix (siehe `docs/v13/STATUS.md`); die Release-Tag-Zuordnung
  wurde auf den grünen Commit nachgezogen.
- **Klassifikation:** `TEST_ORACLE_DEFECT`, behoben.
