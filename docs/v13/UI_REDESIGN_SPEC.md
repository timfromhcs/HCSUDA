# HCSUDA V13 — Oberflächen-Designsystem

Gemeinsames Zielbild für das Desktop-Web-Studio (`src/api/rest/studio/`) und die Android-App
(`android/shwty-mobile/`). Ruhige, informationsdichte, barrierearme „Lab-Cockpit"-Sprache — keine
dekorative Effekthascherei, Status immer auch textlich.

## 1. Farbtokens

Die dunkle Palette ist durch `tests/ui/check_a11y.ps1` fixiert.

| Token | Dunkel | Rolle |
|---|---|---|
| `--bg` | `#060911` | Seitenhintergrund (mit dezenten Radial-Gradients) |
| `--panel` | `#0f1624` | Karten/Sektionen |
| `--panel-2` | `#131d2e` | erhöhte Flächen, Tabellenkopf, Eingaben |
| `--text` | `#eef5ff` | Primärtext |
| `--muted` | `#8fa9c7` | Sekundärtext/Labels |
| `--blue` | `#38bdf8` | Akzent 1 (Überschriften, Links) |
| `--accent` | `#14e6d0` | Akzent 2 (Fokus, Primärbutton) |
| `--ok/warn/err` | `#34d399 / #fbbf24 / #fb7185` | Status |
| `--ink` | `#04121a` | Text auf Akzentflächen |

Hell-Thema (`:root[data-theme="light"]`) invertiert die Flächen (`#eef2f8` / `#ffffff`) und dunkelt
die Akzente ab (`#0d9488`, `#0369a1`), damit Kontrast erhalten bleibt.

## 2. Studio (Desktop/Web)

- **App-Bar:** Marke, Tagline, Sprachwahl (EN/DE/FR), Theme-Umschaltung (`#themeToggle`).
- **Navigation:** vertikale Rail `nav#tabs` (Desktop ≥ 960 px) → horizontal umbrechende Chips
  (mobil). Reihenfolge und `data-tab`-Verträge unverändert.
- **Inhalt:** 9 Bereiche als Karten in `<main>`; `.hidden` schaltet Sichtbarkeit.
- **Komponenten:** Status-Pills mit Punkt, Toggle-Switches, Primär-/Sekundärbuttons, gestylte
  Tabellen (Sticky-Header, Zebra, Hover), Metrik-Kacheln, Canvas-Stage, Skeletons.
- **Barrierearm:** exakte Fokusregel `:focus { outline:2px solid var(--accent); outline-offset:2px; }`,
  benannte Bedienelemente, `prefers-reduced-motion`, Reflow ohne horizontalen Überlauf bei 640 px
  (200 % Zoom) und 390 px.

## 3. Android (SHWTY Mobile)

- **Theme:** `@android:style/Theme.Material.NoActionBar`, Edge-to-Edge mit `systemBars`-Insets.
- **App-Bar:** Avatar-Kachel („HCS"), Titel „SHWTY Mobile", Live-Status („Local model ready · ort=…").
- **Command-Chips:** Calc · Status · RSI · Image · Train · Web · Self-test füllen den Composer.
- **Chat:** linksbündige Bot-Blasen mit Caption, rechtes „You"-Bubble (Tail rechts), Monospace-Blasen
  für Tool-Ausgaben, Bilder als gerundete Karten.
- **Composer:** runder Eingabefeld-Hintergrund + accentfarbener „Send"-Button; Composer startet
  ungefiltert ohne Tastatur.
- **Ehrlichkeit:** `/web` default aus (explizites Opt-in), Bild als „procedural image, not a
  diffusion model" benannt, Training als „experimental".

## 4. Nicht-Ziele

Keine Kopie fremder Oberflächen; keine externen CDNs/Fonts/Assets; keine Frameworks (Android bleibt
dependency-free Java 8; Studio bleibt reines HTML/CSS/JS im Byte-Build). Kein erfundener
Qualitäts- oder Hardwareclaim.
