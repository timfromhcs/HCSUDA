# HCSUDA V13 Masterplan — Oberflächen-Modernisierung, Verifikation und ehrliche Auslieferung

Stand 4. Dezember 2026 (Europe/Berlin). Ziel ist ein reproduzierbarer V13-Stand, der die zwei
sichtbaren Produktoberflächen — das Desktop-Web-Studio unter `src/api/rest/studio/` und die
Android-App `android/shwty-mobile/` — auf ein modernes, konsistentes, barrierearmes Niveau hebt,
alle vorhandenen Verträge weiter erfüllt und mit frischer Evidenz (Build, Tests, Benchmarks,
Screenshots) belegt wird. Keine neue Fähigkeit wird behauptet, die nicht durch ein Artefakt gedeckt
ist. Windows 11 x64 mit CPU und AMD-UMA/Vulkan bleibt das erste Qualifikationsprofil; Linux CPU und
Android-Emulator sind Portabilitäts-/UI-Gates; physische Geräte bleiben externe Gates.

Diese Datei ist der neue, aktuelle Plan. Sie ersetzt die Rolle der V12-Masterdatei als *aktive*
Arbeitsanweisung und ordnet alle früheren Pläne als historisch bzw. abgeschlossen ein. Die
V9-Gates G0–G13, die V11-Gates G14–G18 und die V12-Lieferdefinition bleiben als Abnahmeliste
gültig, soweit sie nicht durch neue Evidenz ersetzt werden.

---

## 1. Repository und Diff zu `main` (verifizierter Ausgangspunkt)

| Punkt | Befund | Quelle |
|---|---|---|
| Arbeitsbranch | `main` (kein Feature-Branch ausstehend) | `git status --short --branch` |
| HEAD / Basis | `d85d408aa36564a220fd6813d3eea504c5393a62` (`feat(android): local chat assistant with RSI loop proven in emulator`) | `git rev-parse HEAD` |
| Diff zu `main` | **leer** — der Ausgangsstand ist `main` selbst; `main` ist mit `origin/main` synchron | `git status`, `git diff main --stat` |
| Produktversion | `10.0.0-rc.4` (`HCS_VERSION_STRING`), Python `10.0.0rc4` | `include/hcsuda/hcsuda_version.h`, `python/pyproject.toml` |
| Jüngster RC | `v10.0.0-rc.4` mit Installern, Wheel, APK, SBOM, Prüfsummen | `README.md`, `docs/release/` |
| Referenzhardware | AMD Ryzen 7 7735HS + Radeon 680M (UMA, Vulkan 1.4.315) | `docs/v9/COMPATIBILITY_MATRIX.md`, `docs/v12/` |
| Offene Stable-Gates | A1 Authenticode, A2 saubere Windows-11-VM, A3 physische Intel-/NVIDIA-Hardware | `docs/v9/RELEASE_GATES.md` |

Da der Diff zu `main` leer ist, wird V13 als eigener, fokussierter Arbeitsstrang mit einem
sichtbaren Oberflächen-Delta gebaut und am Ende in `main` zusammengeführt. Der Ausgangs-SHA bleibt
für jede Evidenzdatei festgehalten.

---

## 2. Abgleich aller vorhandenen Pläne (Ist-Stand, ehrlich)

**Aktuell (dieser Plan):** V13 (Oberflächen-Modernisierung + Verifikation) — **Active**.

**Abgeschlossen / weiterhin gültige Qualitätsanforderungen:**

- **V9** (`docs/v9/MASTERPLAN.md`, `RELEASE_GATES.md`, `CLAIMS_LEDGER.md`): ABI, unabhängige
  Benchmarks, Speichergrenzen, REST/MCP, Studio, opt-in Android-LAN. G0–G13 bleiben bindend.
- **V9.5** (`docs/v9.5/MASTERPLAN.md`): opt-in UDP-Discovery und mobile Vision — implementiert,
  emulator-belegt.
- **V10** (`docs/v10/V10_MASTERPLAN.md`): ONNX-Upscaling, mobile Sprache/Vision,
  Zustandswiederherstellung, 6-Preset-Sweep. Die aktuelle Einzelagentenregel ersetzt die
  historische Duo-Aufteilung.
- **V11** (`docs/v11/V11_MASTERPLAN.md`, `ADR-V11-001.md`, `STATUS.md`, `CLAIMS_LEDGER.md`):
  LoopCD-Referenzmathematik, ein Inferenz-Adapter-Registry, RSI-2.0-Integrität, Korpus-Harvest,
  begrenzte Distillation. Oberflächen bleiben `Tier A` (experimentell).
- **V12** (`docs/v12/V12_MASTERPLAN.md`): wahrheitsgemäße REST/Python-Adapterauflösung (Datei ≠
  lauffähig), RSI-Promotion nur bei gemessener Verbesserung, Qwen-Kausalmaske, LoopCD-Offline-Smoke.
  V12-000…V12-003 abgeschlossen; V12-004…V12-007 und die externen Stable-Gates offen.
- **Android-Lokalplan** (`docs/v12/ANDROID_LOCAL_AI_PLAN.md`): Chat/RSI/Tools/Bild/Training im
  Emulator belegt, mit ehrlichen Abweichungen (prozedurales Bild, kein Gewichtsupdate, `web` aus).

**Historisch (nicht mehr als aktive Anweisung):**

- V1–V8 (`docs/PLAN_V3_STABLE.md` … `docs/MASTERPLAN_V8_STABLE.md`, `NEWPLAN.md`,
  `docs/ROADMAP_WAVES.md`, `docs/HANDOFF_PLAN.md`, `docs/LIMITLESS_WORK_PLAN.md`,
  `docs/historical/AGENTS_V1.md`). Versions- und Scaffold-Vorgaben sind überholt.
- **Fachpläne** (`docs/design/FULL_CUDA_BRIDGE_PLAN.md`, `HDD_RAM_QUANT_BUFFER_PLAN.md`,
  `TRAIN_TO_SERVER_ROADMAP.md`, `PLAN_BINARY_MIGRATION.md`, `PLAN_WEB_EXPANSION.md`,
  `PLAN_V5_MULTIMODAL.md`): Forschung/Warteschlange. PTX bleibt experimentell, Binärinspektion
  nur lesend, Browser-Demo ≠ native Runtime.

**Kernaussage des Abgleichs:** Es existiert **kein** umgesetzter, verifizierter Plan mehr, der eine
nicht erfüllte Produktzusage offen hält, die nicht bereits als experimentell/extern blockiert
gekennzeichnet ist. Was fehlt, ist (a) ein konsistentes, modernes Oberflächen-Design und (b) frische
End-to-End-Evidenz für den aktuellen SHA. Genau das ist der Umfang von V13.

---

## 3. Oberflächen-Inventar (verifiziert am Quellcode)

### 3.1 Desktop-Web-Studio (`src/api/rest/studio/`)

| Datei | Umfang | Rolle |
|---|---|---|
| `index.html` | ~20 KB | 9 logische Bereiche in `<main>`, `#tabs`-Navigation, i18n-Platzhalter, `__HCS_VERSION__` |
| `studio.css` | ~7 KB | Dark-Glass-Design, ein Palettensatz, ein Responsive-Breakpoint (640 px) |
| `app.js` | ~38 KB | Telemetrie, Shader, IDE-SSE, Training/RSI, Adapter, Settings, Phone/Self-Test |

Das Studio wird über `ui_page.cpp` **zur Buildzeit** aus HTML+CSS+JS eingebettet
(`cmake/embed_studio_ui.cmake`), Version und Token werden zur Laufzeit ersetzt.

**Harte UI-Verträge (durch Tests fixiert, dürfen nicht brechen):**

- `#tabs .tab-btn` mit `data-tab` in exakter Reihenfolge:
  `all, ide-tab, visuals-tab, studio, train-tab, models, migrate, mcp-tab, settings-tab`.
- `<main>`-Direktkinder mit `data-panel`; aktiver Bereich über `.hidden`, „all“ zeigt alle.
- Genau ein `aria-pressed="true"`, ≥ 6 `aria-live="polite"`, ≥ 8 fokussierbare Elemente mit
  sichtbarem Fokus und im Viewport.
- Exakte CSS-Regel `:focus { outline:2px solid var(--accent); outline-offset:2px; }`.
- Feste IDs: `#status #error #refresh #devices #budget`, `#idePrompt #ideRunBtn #ideJevBtn
  #ideStreamOut #ideJevOut #pinMobile #mobileVisionBadge #ideTree`, `#visMode #visStepBtn #mDev
  #shaderCanvas #telemetryCanvas`, `#fitW #fitH #runFit #editOp #runEdit #fitOut #runQlora
  #qloraOut #ttsVoice #ttsText #ttsSpeak #voiceOut`, `#turboPrompt #turboOptBtn #vlmSortBtn
  #turboPipeOut #autoRsiToggle #rsiStatePill #runRsiBtn #rsiOut #rsiLossCanvas #refreshV11Adapters
  #runLoopcdBtn #loopcdReason #loopcdBadge #v11AdaptersTable #v11RsiStatus`, `#models`,
  `#cudaSrc #runTranslate #submitJob #translateOut`, `#mcpTools`, `#cap #threads #saveSettings
  #resetSettings #refreshPhone #copyPairing #runSelfTest #phoneStatus #selfTestOut #aboutVersion`.
- i18n-Schlüssel müssen gültig bleiben (Test prüft DE „Übersicht“ / FR „Aperçu“).
- `#mcpTools` genau 12 Zeilen; `#v11AdaptersTable` genau 7 Zeilen; `#runLoopcdBtn` disabled.

### 3.2 Android-App (`android/shwty-mobile/`)

- `MainActivity.java` (~237 Zeilen), `LocalEngine.java` (ONNX SmolLM2-135M int8),
  `BpeTokenizer.java`, `LocalTools.java` (calc/rsi/image/train/web/selftest).
- Headless-Build `scripts/build_android_apk.ps1`: aapt2 → javac (Java 8) → d8 → jar → zipalign →
  apksigner (Debug), SDK 35 / build-tools 35.0.1, JDK 17. Keine Gradle-/AndroidX-/Material-
  Abhängigkeit.
- Proof-Dateien im App-Speicher: `last_answer.txt`, `rsi.json`, `selftest.json`, `error.txt`.
- Ist-UI: lineare Textzeilen („You: …“ / „SHWTY: …“), keine Blasen, kein Theme-System.

---

## 4. Zielbild und Designsystem (beide Oberflächen)

Ein gemeinsames Token-System, das dem Studio-A11y-Vertrag entspricht
(`bg #060911`, `panel #0f1624`, `text #eef5ff`, `muted #8fa9c7`, `blue #38bdf8`,
`accent #14e6d0`, `ok #34d399`, `warn #fbbf24`, `err #fb7185`).

- **Hierarchie statt Dekoration:** klare Typo-Skala, konsistente Radien/Elevationen, ruhige
  Flächen; Status immer zusätzlich durch Text/Symbol, nie nur durch Farbe.
- **Studio (Desktop/Mobile-Web):** Sticky-App-Bar mit Marke, Verbindungs-/Backend-Status,
  Sprachwahl, **Hell/Dunkel-Umschaltung**; Navigations-Rail (`#tabs`) auf Desktop, horizontal
  scrollende Chips auf schmalen Viewports; Karten-Layout; Skeleton-/Empty-/Error-Zustände;
  fokussierbare, klar benannte Bedienelemente; Reflow ohne horizontales Überlaufen bei 640 px
  (200 % Zoom) und 390 px.
- **Android:** dunkles, weiches Card-Theme, Chat-**Blasen** mit Zusteller-Ausrichtung, Avatar,
  Status-Chips (`Ready/Generating/Tool/Error`), runder Composer mit Senden-Aktion, moderner
  App-Bar; prozedurale Drawables (kein Material-Dependency), Java 8-kompatibel.

Beide Oberflächen widersprechen weiterhin keiner Produktzusage: kein Gemini-Niveau, kein
Cloud-Zwang, `web`-Tool default aus, experimentelle Bereiche gekennzeichnet.

---

## 5. Arbeitspakete in Abhängigkeitsreihenfolge

| ID | Prio | Lieferumfang und Abnahme | Abhängigkeit |
|---|---|---|---|
| **V13-000** | P0 | Ausgangs-SHA, Diff zu `main`, alle Pläne und Quellen einordnen; dieser Masterplan + `STATUS.md`; Baseline-Build und UI-Kontrakt-Suiten auf dem Snapshot ausführen. | Toolchain, Browser, lokale Assets |
| **V13-001** | P0 | Studio-Designsystem: Token-Satz in `studio.css`, App-Bar mit Theme-Umschaltung, Nav-Rail + Mobile-Chips, Karten/Badges/Foki, Skeletons. **Alle** UI-Verträge (Routen, Keyboard, A11y, E2E) bleiben grün. | V13-000 |
| **V13-002** | P0 | Studio-Markup/JS an das neue System anpassen (keine ID-/i18n-Regression), Hell-Thema, verbesserte Lade-/Fehlerzustände, Screenshot-Galerie. | V13-001 |
| **V13-003** | P1 | Android-UI modernisieren (`MainActivity` + Theme-Helfer, Blasen, Chips, Composer), Verhalten und Proof-Dateien unverändert; Headless-APK-Build + `apksigner verify` + SHA-256 + SBOM. | V13-000 |
| **V13-004** | P1 | Verifikations-Sweep auf dem finalen Snapshot: CPU/Vulkan-Tests, REST-Schema, MCP, 1440/1280/390-Studio, Android-Emulator-Selbsttest; Rohartefakte unter `artifacts/v13/<sha>/`. | V13-001–003 |
| **V13-005** | P1 | Benchmarks erneuern (`hcsbench --json` mit Rohproben) und README-Tabelle daraus regenerieren; Zeit-Semantik korrekt benennen. | V13-004 |
| **V13-006** | P0 | README und Doku auf den finalen SHA heben (Proof-Galerie, Claims, Test-Matrix, Kompatibilität); Merge nach `main`; Evidenzindex. | V13-004–005 |

Ein aktives Arbeitspaket gleichzeitig. Jeder Abschluss hält exakten Befehl, Exitcode, Git-Stand,
Evidenz, Fehlertyp und nächsten Schritt in `docs/v13/STATUS.md` fest.

---

## 6. Akzeptanzkriterien / Gates

- [ ] Genau ein `aria-pressed="true"`, unveränderte Tab-Reihenfolge, ≥ 6 Live-Regionen, exakte
      Fokus-Regel, alle Labels der A11y-Suite vorhanden.
- [ ] Studio-Routen: 9/9 Bereiche, korrekte Panelsichtbarkeit, gültige Screenshots.
- [ ] Keyboard: ≥ 8 benannte, fokussierbare Elemente mit sichtbarem Fokus, alle im Viewport.
- [ ] E2E: alle Workflows inkl. 200 %-Zoom (640 px) und 390 px ohne horizontalen Überlauf.
- [ ] Studio startet in beiden Themes ohne Konsolenfehler; `#error` leer.
- [ ] Android-APK baut headless, `apksigner verify` grün, SHA-256 + SBOM vorhanden; Emulator-
      Selbsttest `SELFTEST_PASS` und Chat-Antwort.
- [ ] `hcsbench`-Rohproben für CPU und Vulkan vorhanden; README-Zahlen daraus regeneriert.
- [ ] CPU/Vulkan-CTest und REST/MCP-Verträge grün auf dem finalen SHA.
- [ ] README/Claims/Kompatibilität stimmen mit Quelle und Evidenz überein; kein ungedeckter Claim.
- [ ] Merge nach `main` und Evidenzindex aktualisiert.

---

## 7. Externe Blocker (unverändert offen)

| Gate | Benötigt | Umgang |
|---|---|---|
| A1 Authenticode-Signatur | gültiges Code-Signing-Zertifikat | Artefakt bleibt „unsigned“; Gate offen |
| A2 saubere Windows-11-VM | disposable VM | Installer-Tests nur lokal/sandboxed; Gate offen |
| A3 physische Intel-/NVIDIA-Hardware | reales Gerät | keine Cross-Vendor-Geschwindigkeitszusage; Gate offen |
| A4 physisches ARM64-Telefon | reales Gerät | nur Emulator-Evidenz; Gate offen |
| A5 echte Diffusions-/Trainingsgewichte mit geprüfter Lizenz | lizenzierte Modelle | prozedurales Demo-Bild / kein Gewichtsupdate; ehrlich benannt |

Kein Blocker wird durch Mock, virtuelles Gerät, Software-ICD oder fremde Logs ersetzt.

---

## 8. Ausführungsprotokoll

Der laufende Stand, jeder Befehl mit Exitcode und die Evidenzpfade stehen in
[`STATUS.md`](STATUS.md). Der Evidenzindex liegt in [`EVIDENCE_INDEX.md`](EVIDENCE_INDEX.md),
das Oberflächen-Designsystem in [`UI_REDESIGN_SPEC.md`](UI_REDESIGN_SPEC.md).

*Made with love by HCSMedia & timfromhcs.*
