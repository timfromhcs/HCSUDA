# HCSUDA V14 — UI/UX-Verbesserungen aus aktueller Web-Recherche

Stand 4. Dezember 2026. Ergebnis einer Web-Recherche (Quellen unten, Abruf 2026-12-04) zu
Dashboard- und Chat-UI/UX-Praxis 2026, übertragen auf HCSUDA Studio und SHWTY Mobile. Reine
Verbesserung der **Oberflächen**, keine neuen Produktversprechen. Jeder Punkt ist als eigenes
Arbeitspaket mit messbarer Abnahme formuliert; ein aktives Arbeitspaket gleichzeitig.

## 1. Recherchierte Grundsätze → Lücken in HCSUDA

| Grundsatz (Quelle) | Aktueller Stand | Lücke |
|---|---|---|
| Lead with the number; group by the question, not a wall of cards (uxmagic, better-design) | Overview zeigt Live-Status + Geräte/Budget-Tabellen | KPI-Kacheln fehlen; Zahlen sind in Tabellen versteckt |
| Use **tabular figures**, right-align numeric columns, pick precision by decision (wolfpixel) | Tabellen ohne `font-variant-numeric` | Zahlen springen/misaligned |
| Design **every** state incl. loading/empty/error/recovery (wolfpixel, uxmagic) | Es gibt „Loading…"-Text | Keine Skeletons, keine Retry-Aktion |
| Dark mode is a real second theme; test both (wolfpixel, better-design) | Hell-Thema seit V13 vorhanden | Diagramme/Farben nicht in beiden Themes geprüft |
| Charts need a text equivalent / accessible data view (better-design, UGA) | RSI-Loss- und Telemetrie-Canvas ohne Textalternative | Kein `aria-label`/Tabellen-Fallback |
| Announce meaningful updates once; honor reduced motion (UGA, apps-sdk) | `aria-live=polite` vorhanden | Kein `aria-busy`, Werte‑Updates nicht gezielt angekündigt |
| Empty state = onboarding: greeting + 3–5 tappable starters; send disabled until content; send→stop; stop preserves partial answer; thinking < 1 s; auto-scroll stops if user scrolls up (mobileappdesign, orbix, appetiteui, saasui) | SHWTY: Begrüßung + Command-Chips; Senden immer aktiv; kein Stop; Auto-Scroll immer | Starter-Prompts, disabled/Stop, Scroll-Eigenschaft, Statusanzeige fehlen |
| Tap targets ≥ 44–48 dp; label every icon (appetiteui) | Buttons/Chips ok, aber abhängig vom Font | Nicht systematisch geprüft |
| Be honest about limits (one line “AI can be wrong”) (studiohuncho) | Ehrliche Docs vorhanden | Nicht in der Chat-/Studio-Oberfläche sichtbar |

## 2. Arbeitspakete

| ID | Prio | Lieferumfang und Abnahme | Betroffen |
|---|---|---|---|
| **V14-001** | P0 | Studio **KPI-Kacheln** über der Übersicht (Geräte, Backend, Speicherbudget, verbleibend) mit Label/Wert/Einheit/Freshness; tabellarische Ziffern (`font-variant-numeric:tabular-nums`), numerische Spalten rechtsbündig. Abnahme: Werte live, Kontrast AA in beiden Themes, Screenshot. | `studio/index.html`, `app.js`, `studio.css` |
| **V14-002** | P0 | Design aller **Zustände**: Skeleton-Shimmer beim Laden, leere Zustände mit Handlungsangebot, Fehlerzustand mit **„Erneut versuchen"** und Klartext-Ursache. Abnahme: für jede asynchrone Region ein Screenshot je Zustand. | `studio.*` |
| **V14-003** | P1 | **Barrierearme Diagramme**: RSI-Loss- und Telemetrie-Canvas erhalten `role="img"` + beschreibendes `aria-label`, plus Text-/Tabellen-Zusammenfassung des jüngsten Werts; `aria-busy` während Streaming. Abnahme: a11y-Checks grün, Screenreader-Text vorhanden. | `studio/*` |
| **V14-004** | P1 | **Hell-Thema-Durchsicht**: alle Charts/Pills/Chips auf Kontrast ≥ 3:1 (Grafik) / 4.5:1 (Text) in beiden Themes prüfen und Tokens nachziehen. Abnahme: dokumentierte Kontrastmatrix. | `studio.css` |
| **V14-005** | P1 | **SHWTY-Chat-Politur**: 3–5 tappbare **Starter-Prompts** im Leerzustand; **Senden deaktiviert** bis Eingabe; Button wird **Stop** während der Generierung und bewahrt den Teiltext; „denkt…"-Status < 1 s. Abnahme: Emulator-Screenshots der Zustände. | `android/.../MainActivity.java`, `UiKit.java` |
| **V14-006** | P2 | **Auto-Scroll-Eigenschaft**: mitlaufendes Scrollen stoppt, wenn der Nutzer nach oben scrollt, und folgt erst nach erneutem Ans-Ende wieder. Abnahme: Emulator-Testfall. | `MainActivity.java` |
| **V14-007** | P2 | **Nachrichtenaktionen**: Kopieren und „Erneut antworten" pro Antwort, sichtbar mit ≥ 44 dp Ziel. Abnahme: Emulator-Test. | `MainActivity.java` |
| **V14-008** | P2 | **Ehrlichkeitszeile** in SHWTY- und Studio-Oberfläche: kurzer Hinweis auf lokale, kleine Modelle und Fehlermöglichkeit. Abnahme: sichtbarer Text, i18n-fähig. | beide |

Reihenfolge: 001 → 002 → 005 → 003 → 004 → 006 → 007 → 008. Jede Abnahme wird mit frischer Evidenz
unter `artifacts/v14/<sha>/` und `docs/screenshots/v14/` belegt; die Studio-Vertragssuiten
(a11y/Routen/Keyboard/E2E) bleiben durchgehend grün.

## 3. Nicht-Ziele

Keine Übernahme fremder Marken/Layouts; keine externen Fonts/CDNs; keine neuen Backend-Fähigkeiten;
keine Behauptung von Qualität, die das kleine lokale Modell nicht liefert.

## 4. Quellen (Abruf 2026-12-04)

- Wolf Pixel — *Dashboard Design Best Practices 2026* (Typografie für Zahlen, Dichte, Zustände, WCAG AA, Dark Mode als zweite Oberfläche).
- uxmagic.ai — *Dashboard Design Guide* (Wall-of-Cards vermeiden, nach Entscheidungsfragen gruppieren, Recovery-Pfade).
- better-design.com — *Dashboard user interface design* (Dichte halten, WCAG-2.2-Checkliste, Textäquivalente, mobile Muster).
- UGA DASH & Equinor EDS — barrierefreie Datenvisualisierung, „lead with the takeaway", Textalternative, keine Farbe allein.
- mobileappdesign.io — *Chat UI design: what 591 AI apps ship* (Empty-State-Onboarding, wachsender Composer, Streaming-Zustände, Send→Stop).
- orbix.studio / appetiteui / saasui / studiohuncho / spiderhunts (2026) — Starter-Prompts, Streaming + Stop, Auto-Scroll-Verhalten, Aktionsleiste, 44–48 dp, Labels für Icon-Buttons, Zustände ansagen, Grenzen offen benennen.
